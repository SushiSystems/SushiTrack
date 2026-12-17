# build.py
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Configure, build and clean the project."""

import enum
import shutil
from collections.abc import Callable
from dataclasses import dataclass
from pathlib import Path

from sushicore import build_admission, build_report
from sushicore.command_surface import BuildRequest
from sushicore.build_tree import refuse_another_build_type
from sushicore.cmake_driver import CleanTreeError
from sushicore.provision.sushi_packages import PackageError
from sushicore.tree_reuse import refuse_unreusable_tree

from .. import library_packages
from ..config import K_DEFAULT_TREE, K_INFERENCE_FEATURES, K_TREE_VARIANTS, PROFILE
from ..errors import UnknownBuildTypeError
from ..workspace import Workspace, current_workspace
from . import deploy as deploy_svc
from .inference_tool import inference_tool

BUILD_TYPES = ("Release", "Debug", "RelWithDebInfo", "MinSizeRel")


class BuildType(str, enum.Enum):
    """The `--type` choices for `st build`, lower-cased for the CLI surface."""

    release = "release"
    debug = "debug"
    relwithdebinfo = "relwithdebinfo"
    minsizerel = "minsizerel"


class Sanitizer(str, enum.Enum):
    """The `--sanitize` choices; each is a SUSHITRACK_SANITIZE value."""

    address = "address"
    thread = "thread"


#: The tree name of each sanitizer build; the plain tree is named K_DEFAULT_TREE.
K_SANITIZER_TREES = {Sanitizer.address: "asan", Sanitizer.thread: "tsan"}


def tree_name(sanitizer: Sanitizer | None) -> str:
    """Returns the name of the tree *sanitizer* builds in, the plain tree's for none."""
    return K_SANITIZER_TREES[sanitizer] if sanitizer is not None else K_DEFAULT_TREE


def tree_for(paths, build_type: str, sanitizer: Sanitizer | None = None,
             inference: bool = False) -> Path:
    """Returns the tree of *build_type*, *sanitizer* and *inference*, `build/<name>-<type>`."""
    return K_TREE_VARIANTS.directory(paths.root, tree_name(sanitizer), build_type,
                                     K_INFERENCE_FEATURES if inference else ())


def _clean_command(build_type: str, sanitizer: Sanitizer | None, inference: bool) -> str:
    """Returns the command that removes the tree of the three selectors."""
    command = f"{PROFILE.program} clean --type {build_type.lower()}"
    if sanitizer is not None:
        command += f" --sanitize {sanitizer.value}"
    if inference:
        command += " --inference"
    return command + " --yes"


def sanitizer_defines(sanitizer: Sanitizer | None) -> list[str]:
    """Returns the -D option that turns *sanitizer* on, or nothing."""
    return [f"-DSUSHITRACK_SANITIZE={sanitizer.value}"] if sanitizer is not None else []

LIBRARY_TARGET = "sushitrack"
# TEST_TARGETS names every target the test build produces.
TEST_TARGETS = ("sushitrack_tests", "sushitrack_application_tests")
#: The applications every build makes: the inference bridge and the MOT benchmark.
APPLICATION_TARGETS = ("tracker_bridge", "mot_engine")
#: The optional stock inference executable built when --inference is passed.
INFERENCE_TARGET = "sushitrack_infer"
# The CMake options those targets are gated behind.
TEST_OPTIONS = ("SUSHITRACK_BUILD_TESTS",)

# The stamp file records the configuration the build tree was configured with.
STAMP_NAME = ".sushitrack_config"


def normalize_build_type(value):
    """Accept a lowercase build type from the command line, return CMake's casing."""
    for known in BUILD_TYPES:
        if value.lower() == known.lower():
            return known
    raise UnknownBuildTypeError(f"Unknown build type '{value}'. "
                                f"Choose one of: {', '.join(BUILD_TYPES)}.")


#: Generators whose configured tree leaves a build file behind.
_SENTINEL_GENERATORS = ("Ninja", "Unix Makefiles")

def generator(cfg) -> str:
    """Return the configured generator, else Ninja on Windows and CMake's default elsewhere."""
    configured = cfg.tool.expand(cfg.tool.generator)
    if configured:
        return configured
    return "Ninja" if cfg.tool.is_windows else ""


def _stamp_key(tests, generator_name, defines):
    """Join the settings that force a reconfigure when they change.

    The build type is not among them: it picks the tree, so a tree never changes it.
    """
    return "|".join(["ON" if tests else "OFF", generator_name, *sorted(defines)])


def _needs_configure(space: Workspace, build_dir: Path, generator_name: str,
                     stamp_key: str) -> bool:
    """Return whether the tree must be configured, in place, before it is compiled."""
    if generator_name in _SENTINEL_GENERATORS:
        if space.driver.needs_configure(build_dir, generator_name):
            return True
    elif not build_dir.is_dir():
        return True
    if not (build_dir / "CMakeCache.txt").is_file():
        return True
    stamp = build_dir / STAMP_NAME
    if not stamp.is_file():
        return True
    return stamp.read_text(encoding="utf-8").strip() != stamp_key


def _configure_args(space, cfg, paths, build_dir, build_type, tests, generator_name, defines):
    """Return the configure argv st's build policy asks for."""
    args = [space.driver.cmake(cfg.tool), "-S", str(paths.root), "-B", str(build_dir)]
    if generator_name:
        args += ["-G", generator_name]
    args += [f"-DCMAKE_BUILD_TYPE={build_type}"]
    args += [f"-D{option}={'ON' if tests else 'OFF'}" for option in TEST_OPTIONS]
    return args + list(defines)


def build(cfg, paths, build_type=None, jobs=None, tests=True,
          defines=(), sanitizer=None, report=False, inference=False, workspace=None):
    """Configure when needed, then build st's targets in the tree of the build type.

    Args:
        sanitizer: Builds with this sanitizer, in the tree of its own.
        report: Measures the build and writes `build_report.json` into the tree.
        inference: Builds `sushitrack_infer` against SushiAI::vision_c and OpenCV.
        workspace: What the build prints and runs through; none uses the real ones.

    Returns:
        The exit code of the failing step, else 0.
    """
    space = workspace or current_workspace()
    console = space.console
    driver = space.driver
    console.header("Build")
    build_type = build_type or normalize_build_type(cfg.build_type)
    build_dir = tree_for(paths, build_type, sanitizer, inference)
    generator_name = generator(cfg)
    features = K_INFERENCE_FEATURES if inference else ()
    entries = [item.removeprefix("-D") for item in defines]
    K_TREE_VARIANTS.refuse_defines(entries)
    defines = (*sanitizer_defines(sanitizer),
               *(f"-D{entry}" for entry in K_TREE_VARIANTS.defines(features)), *defines)
    refuse_another_build_type(build_dir, build_type, entries)
    K_TREE_VARIANTS.refuse_another_variant(
        build_dir, features, _clean_command(build_type, sanitizer, inference))
    build_admission.refuse_a_stopped_gate(build_dir)
    refuse_unreusable_tree(driver, build_dir, generator=generator_name, root=paths.root,
                           program=PROFILE.program)

    console.info(f"Tree: {build_dir}")
    console.info(f"Type: {build_type}  |  tests: {'ON' if tests else 'OFF'}"
                 + (f"  |  generator: {generator_name}" if generator_name else "")
                 + (f"  |  sanitizer: {sanitizer.value}" if sanitizer else ""))

    # The libraries are built packages made with this tree's compiler; CMake compiles none.
    compiler = cfg.tool.resolved_compiler(paths.root)
    try:
        tool = inference_tool(cfg.tool) if inference else cfg.tool
        packages = library_packages.resolve(
            tool, paths.root, build_type, compiler, console.info, console.warn)
    except PackageError as error:
        console.error(str(error))
        return 1
    extra_infer_defines: list[str] = []
    if inference:
        extra_infer_defines = library_packages.inference_configure_extras(
            cfg.tool, paths.root, defines)

    defines = (*defines, *extra_infer_defines, *library_packages.compiler_arguments(compiler),
               *library_packages.configure_arguments(tool, paths.root, packages),
               *(f"-D{entry}" for entry in build_admission.launcher_defines(
                   build_dir, build_admission.compiler_cache(cfg.tool.ccache_exe))))
    stamp_key = _stamp_key(tests, generator_name, defines)

    configure = _needs_configure(space, build_dir, generator_name, stamp_key)
    run_dirs = list(packages.run_dirs(cfg.tool.platform))
    library_packages.record_run_dirs(build_dir, run_dirs)
    env = space.build_env(cfg.tool, build_dir)

    if configure:
        console.info("Configuring...")
        args = _configure_args(space, cfg, paths, build_dir, build_type, tests, generator_name,
                               defines)
        code = driver.configure(args, paths.root, env)
        if code != 0:
            console.error("CMake configuration failed.")
            return code
        (build_dir / STAMP_NAME).write_text(stamp_key, encoding="utf-8")
    else:
        console.info("Build tree already configured for this configuration; "
                     "skipping cmake configure.")

    targets = [LIBRARY_TARGET, *APPLICATION_TARGETS] + (
        [INFERENCE_TARGET] if inference else []
    ) + (list(TEST_TARGETS) if tests else [])
    console.info("Building...")
    offset = build_report.ninja_log_offset(build_dir)
    code = driver.compile(cfg.tool, build_dir, paths.root, env, config=build_type,
                          targets=targets, jobs=jobs or cfg.jobs())
    if report:
        measured = build_report.of_build(build_dir, offset, build_admission.state_dir(build_dir))
        for line in measured.lines():
            console.info(line)
        console.info(f"Report: {measured.write(build_dir)}")
    if code != 0:
        console.error("Build failed.")
        return code
    console.success(f"Build completed ({', '.join(targets)}).")
    return 0


class _TreeRemover:
    """Removes a folder for the shared `clean` command and says so."""

    def __init__(self, console) -> None:
        self._console = console

    def clean_tree(self, target: Path) -> None:
        """Removes *target*.

        Raises:
            CleanTreeError: Something of it remains, such as a file another program holds open.
        """
        self._console.info(f"Removing {target}")
        shutil.rmtree(target, ignore_errors=True)
        if target.exists():
            raise CleanTreeError(
                f"Could not remove {target}; close whatever holds a file in it and retry.")
        self._console.success(f"{target} removed.")


@dataclass(frozen=True)
class CleanTarget:
    """What the shared `clean` command acts on: the checkout, where it prints, and the paths."""

    root: Path
    console: object
    driver: _TreeRemover
    paths: object


def clean_target(paths, workspace=None) -> CleanTarget:
    """Returns the checkout *paths* names, with the console of *workspace* or the real one."""
    console = (workspace or current_workspace()).console
    return CleanTarget(Path(paths.root), console, _TreeRemover(console), paths)


def package_folders(target: CleanTarget) -> list[Path]:
    """Returns the assembled package directory, which a clean of every tree removes as well."""
    return [Path(target.paths.package)]


class TreeBuild:
    """Serves `st build`: turns a shared build request into a build of one of st's trees.

    Args:
        context: Returns the (config, paths) pair for the build type it is given.
    """

    __slots__ = ("_context",)

    def __init__(self, context: Callable[..., tuple]) -> None:
        self._context = context

    def build(self, request: BuildRequest) -> int:
        """Builds the tree of *request*, assembles the package the old flag asks for, and
        returns the exit code of the first step that failed."""
        cfg, paths = self._context(build_type=request.build_type)
        code = build(
            cfg, paths, jobs=request.jobs, tests=request.tests,
            defines=[f"-D{entry}" for entry in request.defines],
            sanitizer=Sanitizer(request.sanitizers[0]) if request.sanitizers else None,
            report=request.report, inference=bool(request.extra.get("inference", False)),
            workspace=request.obj)
        kind = request.extra.get("deploy")
        if code != 0 or kind is None:
            return code
        return deploy_svc.deploy(paths, kind.value, workspace=request.obj)
