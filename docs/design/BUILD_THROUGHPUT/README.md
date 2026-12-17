# Build throughput

**Status:** Open — phases 1-4 to be verified
**About:** SushiBuild policy adoption, shared Eigen precompiled header and unity test batching
**Modules:** `cmake`

## Problem

SushiTrack is a pure-host C++17 tracking library (117 headers, 57 library `.cpp`, 122 test `.cpp`)
built heavily on Eigen templates. Existing `.ninja_log` recordings (summing latest recorded
durations per edge rather than one clean wall run) show 12.6 CPU-min in `build/default-debug`
(93 library compiles = 338.7 s, max 16.8 s in `imm_filter.cpp`; 110 test compiles = 412.8 s) and
11.3 CPU-min in `build/default-release` (223 compiles). Four build-system issues cause nearly all
of that compile cost:

1. **Double compilation of every library source file.** `source/CMakeLists.txt` compiles the full
   `SUSHITRACK_SOURCES` list twice: once into `sushitrack` (`SHARED`, with `SUSHITRACK_EXPORTS`)
   and once into `sushitrack_static` (`OBJECT EXCLUDE_FROM_ALL`, with `SUSHITRACK_STATIC`, linked
   by every test and application). Every Eigen-heavy translation unit (`imm_filter.cpp`, Kalman
   filters, LAPJV) therefore parses and instantiates Eigen twice per clean build.
2. **Zero precompiled headers over Eigen.** Eigen's dense linear algebra headers are parsed from
   scratch in ~200 translation units across library sources and tests.
3. **Zero unity batching on 122 test files.** All test files compile separately (6.9 CPU-min in
   Debug), reparsing GoogleTest and Eigen per file.
4. **Duplicated CMake policy and per-target DLL copies.** `CMakeLists.txt` requires CMake 3.22 and
   duplicates ABI pinning, `-gline-tables-only`, sanitizer setup and `sushitrack_find_sushicore_modules()`
   instead of `include(SushiBuild)`. `cmake/SushiTrackBuildPolicy.cmake` also sets global
   `add_compile_options` and leaves `CMAKE_LINKER_TYPE` unset, while `cmake/SushiTrackTests.cmake`
   attaches per-target `POST_BUILD` commands to overwrite vcpkg's Debug `gtest.dll` copy.

## Solution

Adopt `include(SushiBuild)` from `sushicore`, precompile Eigen and standard headers once in a
shared donor PCH, batch test targets with unity builds, and eliminate double compilation between
`sushitrack` and `sushitrack_static`.

- Upgrade `CMakeLists.txt` to CMake 3.29 and call `include(SushiBuild)` (`sushi_vcpkg_disable_applocal()`,
  `sushi_toolchain_bootstrap()`, `sushi_build_policy()`, `sushi_pin_abi()`, `sushi_sanitizers()`,
  `sushi_vcpkg_deploy_runtime()`), keeping only SushiTrack's `SUSHITRACK_X86_ISA` and
  floating-point policy in `cmake/SushiTrackBuildPolicy.cmake` (with the empty-config default set
  to `Debug`). Non-vcpkg Windows builds keep the direct GTest DLL copy fallback while vcpkg builds
  stage runtime DLLs once via `sushi_vcpkg_deploy_runtime()`.
- Precompile the standard headers plus `<Eigen/Core>` and `<Eigen/Dense>` on `sushitrack_internal`,
  `sushitrack` and `sushitrack_static` (skipping `sushitrack_profiler_parts.cpp`, which carries
  per-source version/commit macros), and add `<gtest/gtest.h>` on `sushitrack_tests` and
  `sushitrack_application_tests` (each target builds its own PCH so `SUSHITRACK_STATIC` vs DLL
  compile definitions always match Clang's PCH rules).
- Enable unity batching (batch size 8) on `sushitrack_tests` and `sushitrack_application_tests`
  through `sushi_unity_tests()`, passing explicit `UNITY_SKIP` lists for files with overlapping
  anonymous-namespace helper names or file-scoped macro overrides (`test_compiled_out.cpp`,
  `test_sushitrack_export.cpp`).
- Extract the 22 pure-internal library sources (including all Eigen Kalman/IMM filters and
  association cost calculators) into one PIC `OBJECT` library (`sushitrack_internal`) linked
  directly into both `sushitrack` and `sushitrack_tests`, leaving only the 11 export-boundary
  units in `sushitrack_static` and preserving static filter registration.

## Literature review

- **CMake `target_precompile_headers` (`REUSE_FROM`) and `UNITY_BUILD`**
  ([cmake.org](https://cmake.org/cmake/help/latest/command/target_precompile_headers.html)).
  Eigen is a header-only template library whose fixed-size matrix headers (`<Eigen/Dense>`) are
  stable across edits; precompiling them once and reusing the PCH across library and test targets
  eliminates repeated template parsing.

## Design

### SOLID boundaries

- **Single Responsibility (`source/CMakeLists.txt`).** Separate compiling internal algorithmic
  sources (filters, association, cost calculators, motion models) into a single `OBJECT` target
  from packaging `sushitrack` (`SHARED`) and `sushitrack_static` (used by white-box internal tests).
  Only the thin public export units (`SUSHITRACK_API` / C API) compile twice when both targets are
  built.
- **Dependency Inversion (`cmake/`).** Delegate `LLD` linking, `compile_commands.json`,
  `-gline-tables-only`, CRT/STL ABI pinning, sanitizers, PCH reuse, unity test batching and vcpkg
  runtime staging to `include(SushiBuild)` in `sushicore`. Remove the global `add_compile_options`
  fallback default to `Release` in `cmake/SushiTrackBuildPolicy.cmake` where it conflicts with
  `build-throughput` boundary 2 (Debug default).
- **Header stability for PCH.** Only third-party `<Eigen/Core>`, `<Eigen/Dense>`, standard headers
  and `<gtest/gtest.h>` enter the donor PCHs; zero SushiTrack headers enter the PCH so editing any
  tracker header never triggers a full rebuild.

### Alternatives set aside

- **Explicitly instantiating all Eigen matrix dimensions in `.cpp` files.** Rejected because
  SushiTrack uses small fixed-size matrices (`Matrix4f`, `Matrix<float, 6, 6>`, etc.) whose inline
  code generation benefits performance; a shared Eigen PCH cuts parse cost without touching runtime
  inlining.

## Phases

| Id | Phase | State |
| --- | --- | --- |
| 1 | Adopt include(SushiBuild) on CMake 3.29 and remove duplicated ABI pinning and debug-info setup | building |
| 2 | Precompile Eigen and standard headers in one shared donor PCH reused across library and test targets | building |
| 3 | Enable unity batching for test targets | building |
| 4 | Eliminate double compilation between sushitrack and sushitrack_static | building |

## Open questions

- **Linking public tests against `sushitrack` DLL.** Confirm whether black-box test suites should
  link `sushitrack` directly while white-box internal tests link the shared internal object library,
  eliminating `sushitrack_static` entirely.
