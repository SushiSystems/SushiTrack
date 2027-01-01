# test_build.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""What `st build` hands cmake, pinned through sushicore's recording runner."""

from __future__ import annotations

from types import SimpleNamespace

import pytest
from sushicore import build_admission
from sushicore.build_tree import K_DEFAULT_BUILD_TYPE
from sushicore.cmake_driver import CleanTreeError
from sushicore.cmake_modules import with_cmake_modules
from sushicore.errors import ConfigError

from sushitrack_cli.config import Config
from sushitrack_cli.services import build as build_svc

pytestmark = pytest.mark.medium

K_THREADS = 12
K_CCACHE = "/tools/ccache"


class NoPackages:
    """Stands in for a package set that holds no library."""

    def names(self):
        """Return no name."""
        return []

    def definitions(self):
        """Return no definition."""
        return []

    def run_dirs(self, platform):
        """Return no folder."""
        return []


def _cfg(generator="", windows=True, sushi=(), vcpkg=""):
    """Build a Config with st's tool settings, a pin that is no package, and no compiler."""
    tool = SimpleNamespace(cmake_exe="", ctest_exe="", generator=generator, ccache_exe="",
                           is_windows=windows, platform="x", vs_vcvars="",
                           expand=lambda v: v,
                           sushi_definitions=lambda root, packaged=None: list(sushi),
                           sushi_packages=lambda *args, **kwargs: NoPackages(),
                           resolved_vcpkg=lambda root: vcpkg, vcpkg_triplet="x64-windows",
                           resolved_compiler=lambda root: "")
    cfg = Config()
    cfg.tool = tool
    return cfg


def _paths(tmp_path, build_type="debug"):
    """Return the paths a build with clang reads, with the plain tree of *build_type*."""
    root = tmp_path / "build"
    return SimpleNamespace(root=tmp_path, compiler="clang", build_root=root,
                           build=root / f"clang-{build_type}", package=tmp_path / "package")


def _launcher_stamp(tmp_path):
    """Return the feature and launcher entries the default tree's stamp holds, sorted, as -D options."""
    return sorted(["-DSUSHITRACK_BUILD_INFERENCE=OFF",
                   *(f"-D{entry}" for entry in build_admission.launcher_defines(
                       _paths(tmp_path).build))])


@pytest.fixture
def runner(monkeypatch, session):
    """Return the session over a fixed machine and no compiler cache."""
    monkeypatch.setattr(build_admission, "compiler_cache", lambda configured="": "")
    monkeypatch.setattr(build_admission, "hardware_threads", lambda: K_THREADS)
    monkeypatch.setattr("sushitrack_cli.config.hardware_threads", lambda: K_THREADS)
    return session


def _configured_tree(tmp_path, stamp, sentinel=None, home=None):
    """Lay out the default Debug tree with a cache, a stamp and an optional sentinel file."""
    paths = _paths(tmp_path)
    paths.build.mkdir(parents=True)
    if sentinel:
        (paths.build / sentinel).write_text("", encoding="utf-8")
    (paths.build / "CMakeCache.txt").write_text(
        f"CMAKE_HOME_DIRECTORY:INTERNAL={home or tmp_path}\nCMAKE_BUILD_TYPE:STRING=Debug\n",
        encoding="utf-8")
    (paths.build / build_svc.STAMP_NAME).write_text(stamp, encoding="utf-8")
    return paths


def test_a_pinned_sushi_library_reaches_the_configure(tmp_path, runner):
    """Hands a pinned Sushi library that is no package to CMake as -D<NAME>_DIR."""
    paths = _paths(tmp_path)
    cfg = _cfg(sushi=["-DSUSHILOG_DIR=/stack/sushilog"])
    assert build_svc.build(cfg, paths, tests=False, workspace=runner.workspace) == 0
    assert "-DSUSHILOG_DIR=/stack/sushilog" in runner.commands[0]
    stamp = (paths.build / build_svc.STAMP_NAME).read_text(encoding="utf-8")
    assert "-DSUSHILOG_DIR=/stack/sushilog" in stamp


def test_a_plain_build_looks_for_googletest_where_setup_installs_it(tmp_path, runner):
    """Names the vcpkg tree to CMake, or a GoogleTest found through PATH is taken in its place."""
    build_svc.build(_cfg(vcpkg="/stack/vcpkg"), _paths(tmp_path), workspace=runner.workspace)
    assert "-DCMAKE_PREFIX_PATH=/stack/vcpkg/installed/x64-windows" in runner.commands[0]


K_SANITIZERS = [(build_svc.Sanitizer.address, "asan"), (build_svc.Sanitizer.thread, "tsan")]


@pytest.mark.parametrize("sanitizer", [row[0] for row in K_SANITIZERS])
def test_a_sanitizer_reaches_the_configure_and_the_stamp(tmp_path, runner, sanitizer):
    """Hands the sanitizer to CMake as SUSHITRACK_SANITIZE and records it in the stamp."""
    assert build_svc.build(_cfg(), _paths(tmp_path), tests=False, sanitizer=sanitizer,
        workspace=runner.workspace) == 0
    define = f"-DSUSHITRACK_SANITIZE={sanitizer.value}"
    tree = tmp_path / "build" / f"clang-debug-{dict(K_SANITIZERS)[sanitizer]}"
    assert define in runner.commands[0]
    assert define in (tree / build_svc.STAMP_NAME).read_text(encoding="utf-8")


@pytest.mark.parametrize("sanitizer, name", K_SANITIZERS)
def test_a_sanitizer_builds_in_its_own_tree_and_leaves_the_plain_tree(
        tmp_path, runner, sanitizer, name):
    """Configures build/clang-debug-<name> and creates nothing in the plain tree."""
    paths = _paths(tmp_path)
    assert build_svc.build(_cfg(), paths, tests=False, sanitizer=sanitizer,
        workspace=runner.workspace) == 0
    tree = tmp_path / "build" / f"clang-debug-{name}"
    assert runner.commands[0][runner.commands[0].index("-B") + 1] == str(tree)
    assert not paths.build.exists()


def test_the_default_build_type_is_debug(tmp_path, runner):
    """Configures and compiles Debug when neither the command nor the config names a type."""
    assert Config().build_type == K_DEFAULT_BUILD_TYPE == "Debug"
    assert build_svc.build(_cfg(), _paths(tmp_path), tests=False, workspace=runner.workspace) == 0
    assert "-DCMAKE_BUILD_TYPE=Debug" in runner.commands[0]
    assert runner.commands[1][runner.commands[1].index("--config") + 1] == "Debug"


@pytest.mark.parametrize("build_type", build_svc.BUILD_TYPES)
def test_each_build_type_has_a_tree_of_its_own(tmp_path, runner, build_type):
    """Names the tree build/clang-<type> under the repository root."""
    assert build_svc.build(_cfg(), _paths(tmp_path), build_type=build_type, tests=False,
        workspace=runner.workspace) == 0
    tree = tmp_path / "build" / f"clang-{build_type.lower()}"
    assert runner.commands[0][runner.commands[0].index("-B") + 1] == str(tree)
    assert runner.commands[1][2] == str(tree)


def test_a_tree_configured_under_its_former_name_is_used_on(tmp_path):
    """Keeps the objects of a tree an earlier release made instead of making it again."""
    former = tmp_path / "build" / "default-debug"
    former.mkdir(parents=True)
    (former / "CMakeCache.txt").write_text(
        "CMAKE_HOME_DIRECTORY:INTERNAL=x\nCMAKE_CXX_COMPILER:FILEPATH=/bin/clang++\n",
        encoding="utf-8")
    assert build_svc.tree_for(_paths(tmp_path), "Debug") == former


def test_another_build_type_is_refused_in_an_existing_tree(tmp_path, runner):
    """Raises before any cmake call when the tree was configured as another type."""
    paths = _configured_tree(tmp_path, "OFF|Ninja", sentinel="build.ninja")
    cache = paths.build / "CMakeCache.txt"
    cache.write_text(cache.read_text(encoding="utf-8").replace("Debug", "Release"),
                     encoding="utf-8")
    with pytest.raises(ConfigError, match="Release tree"):
        build_svc.build(_cfg(), paths, tests=False, workspace=runner.workspace)
    assert runner.commands == []


def test_a_define_cannot_set_the_build_type(tmp_path, runner):
    """Refuses -D CMAKE_BUILD_TYPE, since the type picks the tree."""
    with pytest.raises(ConfigError, match="CMAKE_BUILD_TYPE"):
        build_svc.build(_cfg(), _paths(tmp_path), defines=["-DCMAKE_BUILD_TYPE=Release"],
                        tests=False, workspace=runner.workspace)
    assert runner.commands == []


def test_a_stopped_gate_refuses_the_build(tmp_path, runner):
    """Raises before any cmake call while the tree's stop file exists."""
    paths = _paths(tmp_path)
    stop = build_admission.stop_file(paths.build)
    stop.parent.mkdir(parents=True)
    stop.write_text("", encoding="utf-8")
    with pytest.raises(build_admission.BuildStoppedError):
        build_svc.build(_cfg(), paths, tests=False, workspace=runner.workspace)
    assert runner.commands == []


def test_the_launcher_runs_host_compiles_through_the_configured_cache(
        tmp_path, runner, monkeypatch):
    """Names the compiler cache in the launcher when one is found."""
    monkeypatch.setattr(build_admission, "compiler_cache", lambda configured="": K_CCACHE)
    assert build_svc.build(_cfg(), _paths(tmp_path), tests=False, workspace=runner.workspace) == 0
    launcher = [arg for arg in runner.commands[0] if arg.startswith("-DCMAKE_CXX_COMPILER_LAUNCHER=")]
    assert len(launcher) == 1 and f"--cache;{K_CCACHE}" in launcher[0]


@pytest.mark.parametrize("jobs, parallel", [(None, str(K_THREADS)), (3, "3")])
def test_the_compile_takes_the_jobs_or_else_the_hardware_threads(tmp_path, runner, jobs, parallel):
    """Passes --jobs to --parallel, and the hardware thread count when no --jobs is given."""
    assert build_svc.build(_cfg(), _paths(tmp_path), jobs=jobs, tests=False,
        workspace=runner.workspace) == 0
    compile_ = runner.commands[1]
    assert compile_[compile_.index("--parallel") + 1] == parallel


def test_a_report_is_printed_and_written(tmp_path, runner, monkeypatch):
    """Measures the compile from the mark of the log made before it and writes the report."""
    seen = {}
    monkeypatch.setattr(build_svc, "mark_ninja_log", lambda tree: "before")

    class Report:
        def lines(self):
            return ["report line"]

        def write(self, tree):
            seen["written"] = tree
            return tree / "build_report.json"

    def of_build(tree, mark, state):
        seen["mark"] = mark
        return Report()

    monkeypatch.setattr(build_svc.build_report, "of_build", of_build)
    paths = _paths(tmp_path)
    assert build_svc.build(_cfg(), paths, tests=False, report=True, workspace=runner.workspace) == 0
    assert seen == {"mark": "before", "written": paths.build}
    assert runner.said("report line")
    assert runner.said(f"Report: {paths.build / 'build_report.json'}")


def test_a_fresh_tree_is_configured_then_built(tmp_path, runner):
    """Emits the configure and build argv st's policy asks for, with SushiCore's CMake modules."""
    paths = _paths(tmp_path)
    assert build_svc.build(_cfg(), paths, build_type="Debug", jobs=3,
        workspace=runner.workspace) == 0
    configure, compile_ = runner.commands
    launchers = [f"-D{entry}" for entry in build_admission.launcher_defines(paths.build)]
    assert configure == with_cmake_modules(["cmake", "-S", str(tmp_path), "-B", str(paths.build),
                                            "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Debug",
                                            "-DSUSHITRACK_BUILD_TESTS=ON",
                                            "-DSUSHITRACK_BUILD_INFERENCE=OFF", *launchers])
    assert compile_ == ["cmake", "--build", str(paths.build), "--config", "Debug",
                        "--parallel", "3"]


def test_a_matching_stamp_skips_configure(tmp_path, runner):
    """Builds without reconfiguring when the stamp matches."""
    paths = _configured_tree(tmp_path, "|".join(["OFF", "Ninja", *_launcher_stamp(tmp_path)]),
                             sentinel="build.ninja")
    assert build_svc.build(_cfg(), paths, tests=False, workspace=runner.workspace) == 0
    assert [c[1] for c in runner.commands] == ["--build"]


def test_a_visual_studio_tree_is_not_reconfigured_for_a_missing_makefile(tmp_path, runner):
    """Needs no sentinel file for a multi-config generator."""
    gen = "Visual Studio 17 2022"
    paths = _configured_tree(tmp_path, "|".join(["OFF", gen, *_launcher_stamp(tmp_path)]))
    assert build_svc.build(_cfg(generator=gen), paths, tests=False, workspace=runner.workspace) == 0
    assert len(runner.commands) == 1


def test_an_empty_generator_needs_no_makefile(tmp_path, runner):
    """Reuses a tree built by CMake's default generator whatever file it left."""
    paths = _configured_tree(tmp_path, "|".join(["OFF", "", *_launcher_stamp(tmp_path)]),
                             sentinel="build.ninja")
    assert build_svc.build(_cfg(windows=False), paths, tests=False, workspace=runner.workspace) == 0
    assert [c[1] for c in runner.commands] == ["--build"]


def test_a_stamp_mismatch_reconfigures(tmp_path, runner):
    """Reconfigures when the stamp names other settings."""
    paths = _configured_tree(tmp_path, "ON|Ninja", sentinel="build.ninja")
    assert build_svc.build(_cfg(), paths, tests=False, workspace=runner.workspace) == 0
    assert [c[1] for c in runner.commands] == ["-S", "--build"]
    stamp = (paths.build / build_svc.STAMP_NAME).read_text(encoding="utf-8")
    assert stamp.startswith("OFF|Ninja|")


@pytest.mark.parametrize("generator, sentinel",
                         [("", "Makefile"), ("Visual Studio 17 2022", None)])
def test_a_tree_of_another_source_folder_is_refused_and_kept(tmp_path, runner, generator,
                                                             sentinel):
    """Stops a build at a tree whose cache names another source directory; the tree stays."""
    paths = _configured_tree(tmp_path, f"OFF|{generator}", sentinel=sentinel,
                             home=tmp_path / "elsewhere")
    (paths.build / "object.o").write_text("", encoding="utf-8")

    with pytest.raises(ConfigError) as refused:
        build_svc.build(_cfg(generator=generator, windows=False), paths, tests=False,
                        workspace=runner.workspace)

    assert "`st clean`" in str(refused.value)
    assert runner.commands == []
    assert (paths.build / "object.o").is_file()


def test_a_stamp_mismatch_keeps_the_files_of_the_tree(tmp_path, runner):
    """Configures in place: a build never removes the tree it configures again."""
    paths = _configured_tree(tmp_path, "ON|Ninja", sentinel="build.ninja")
    (paths.build / "object.o").write_text("", encoding="utf-8")

    assert build_svc.build(_cfg(), paths, tests=False, workspace=runner.workspace) == 0

    assert (paths.build / "object.o").is_file()


def test_the_clean_target_removes_a_tree_and_says_so(tmp_path, session):
    """The remover of the shared clean command deletes the folder and reports it."""
    paths = _paths(tmp_path)
    paths.build.mkdir(parents=True)
    target = build_svc.clean_target(paths, workspace=session.workspace)

    target.driver.clean_tree(paths.build)

    assert not paths.build.exists()
    assert session.said(f"{paths.build} removed.")


def test_the_clean_target_raises_when_a_tree_survives_the_removal(tmp_path, monkeypatch, session):
    """The remover raises, naming the directory, when a file keeps the folder alive."""
    monkeypatch.setattr(build_svc.shutil, "rmtree", lambda target, ignore_errors=False: None)
    paths = _paths(tmp_path)
    paths.build_root.mkdir()
    target = build_svc.clean_target(paths, workspace=session.workspace)

    with pytest.raises(CleanTreeError, match="Could not remove"):
        target.driver.clean_tree(paths.build_root)


def test_a_clean_of_every_tree_also_names_the_package_directory(tmp_path, session):
    """The package directory is removed with the trees, so the shared clean is told about it."""
    paths = _paths(tmp_path)
    target = build_svc.clean_target(paths, workspace=session.workspace)

    assert build_svc.package_folders(target) == [paths.package]


def test_an_inference_build_configures_in_its_own_tree(tmp_path, runner, monkeypatch):
    """Configures build/clang-debug-inference with the option on and creates nothing in the plain tree."""
    monkeypatch.setattr(build_svc.third_party_arguments, "opencv_arguments",
                        lambda tool, defines: [])
    paths = _paths(tmp_path)
    build_svc.build(_cfg(), paths, tests=False, inference=True, workspace=runner.workspace)
    tree = tmp_path / "build" / "clang-debug-inference"
    assert runner.commands[0][runner.commands[0].index("-B") + 1] == str(tree)
    assert "-DSUSHITRACK_BUILD_INFERENCE=ON" in runner.commands[0]
    assert not paths.build.exists()


def test_a_plain_tree_cached_with_inference_is_refused(tmp_path, runner):
    """Stops before cmake runs and names the command that removes the tree."""
    paths = _paths(tmp_path)
    paths.build.mkdir(parents=True)
    (paths.build / "CMakeCache.txt").write_text("SUSHITRACK_BUILD_INFERENCE:BOOL=ON\n",
                                                encoding="utf-8")
    with pytest.raises(ConfigError, match="st clean --type debug --yes"):
        build_svc.build(_cfg(), paths, tests=False, workspace=runner.workspace)
    assert runner.commands == []


def test_the_inference_option_is_not_set_through_a_define(tmp_path, runner):
    """A -D of the feature's variable is refused: the flag picks the tree."""
    with pytest.raises(ConfigError, match="--inference"):
        build_svc.build(_cfg(), _paths(tmp_path), tests=False,
                        defines=["-DSUSHITRACK_BUILD_INFERENCE=ON"], workspace=runner.workspace)
