# Build system

**Describes:** `CMakeLists.txt`, `cmake`, `source/CMakeLists.txt`

How the CMake tree is laid out and why its targets are shaped the way they are. The options and
the commands are in [Building](../getting_started/BUILD.md).

## Layout

| File | Holds |
| --- | --- |
| `CMakeLists.txt` | `project()`, `include(SushiBuild)`, the options and the calls that add each folder; it holds no `if` or loop |
| `cmake/SushiTrackSushiCore.cmake` | `sushitrack_find_sushicore_modules`, which locates `sushicore`'s shared CMake modules before `project()` |
| `cmake/SushiTrackBuildPolicy.cmake` | The language standard, output folders, symbol visibility and compiler flags |
| `cmake/SushiTrackSanitizers.cmake` | `SUSHITRACK_SANITIZE` and `sushitrack_apply_sanitizers`, delegating to `SushiCore`'s `sushi_sanitizers()` |
| `cmake/SushiTrackEigen.cmake` | The `Eigen3::Eigen` target over the `third_party/eigen` submodule |
| `cmake/SushiTrackApplications.cmake` | `sushitrack_add_applications`, which adds `applications/` when `SUSHITRACK_BUILD_APPLICATIONS` is on |
| `source/CMakeLists.txt` | The shared library `sushitrack`, its pure-internal object set `sushitrack_internal`, and its export-boundary object twin `sushitrack_static` |
| `tests/CMakeLists.txt` | The test programs |

Every executable and the library land in `bin` of their tree (`build/<compiler>-debug/bin`), so a test program finds `sushitrack.dll`
beside it on Windows without a path change.

## Symbol visibility

Symbols are hidden by default on every platform. Only declarations that carry `SUSHITRACK_API`
(`include/SushiTrack/c_api/sushitrack_export.hpp`) leave the shared library. Windows does not use
`CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS`: every function of the C API carries the macro, so
`__declspec(dllexport)` does what `visibility("default")` does on GCC and Clang, and a symbol
that lacks the macro stays hidden on both.

`Tracker` also carries `SUSHITRACK_API`, for the in-tree targets that link its C++ symbols. That
makes MSVC raise C4251 for its standard library members. The build silences C4251: every target
of the tree shares one compiler and one runtime, which is the condition the warning exists to
question, and the C API never exposes `Tracker` to an outside consumer.

## Compiler flags

Every build type uses `/O2 /Ot /fp:fast` on MSVC and `-O3 -ffast-math -funroll-loops` on GCC and
Clang. The instruction set of an x86 build is the cache variable `SUSHITRACK_X86_ISA`:

| Value | Flags | Runs on |
|---|---|---|
| `baseline` (default) | none | Every x86-64 CPU, including Atom, Celeron and Pentium parts without AVX |
| `avx2` | `-mavx2 -mfma`, or `/arch:AVX2` on MSVC | Intel Haswell and AMD Excavator or later; an older CPU stops on an illegal instruction |
| `native` | `-march=native`, GCC and Clang only | The CPU that compiled it, and CPUs that have all its extensions |

A processor that is not x86 takes none of these flags: AArch64 has NEON in its baseline.

## Sanitizers

`st build --sanitize address` sets `SUSHITRACK_SANITIZE=address`, which compiles and links with
`-fsanitize=address,undefined`; `thread` uses `-fsanitize=thread`. The two cannot share a build,
and MSVC is refused at configure time. `sushitrack_apply_sanitizers` adds the flags to the
project's own targets only: the library, its object twin, the test programs, `tracker_bridge`
and `mot_engine`. A global flag would also instrument SushiLog and the vendored ByteTrack and
OC-SORT, code this repository does not test. `bytetrack` and `libocsort` are built with
position-independent code because both are linked into the shared `tracker_bridge`.

## The object twin

The tests reach classes the shared library keeps hidden, such as `Rect`, `LAPJVSolver` and the cost
calculators. Exporting them would widen the public surface, so `source/CMakeLists.txt` splits the
library into two object sets:

- `sushitrack_internal` compiles the 22 pure-internal translation units (filters, association cost
  calculators, `lapjv`, `object`, `rect`) once with position-independent code, since none of them
  touch `SUSHITRACK_API`, `SUSHITRACK_EXPORTS` or `SUSHITRACK_STATIC`. Both `sushitrack` and
  `sushitrack_tests` link those object files directly.
- `sushitrack_static` compiles only the 11 export-boundary translation units a second time with
  `SUSHITRACK_STATIC`, turning `SUSHITRACK_API` into nothing. The define is public, so a consumer's
  own translation units do not see `__declspec(dllimport)` for a library that has no DLL.

Both `sushitrack_internal` and `sushitrack_static` are `OBJECT` libraries, not `STATIC` archives.
`IMMFilter` and `NSAKalmanFilter` register themselves in `KalmanFilterRegistry` from a static
initialiser, and nothing else in a program calls into their translation units. A linker pulls
archive members only on demand, so MSVC dropped `imm_filter.obj` from a `STATIC` twin, the
registration never ran, and a tracker with `kalman_type` 2 crashed on a null predictor. Linking
`OBJECT` libraries directly hands every object file to the link line, as the shared library does.
