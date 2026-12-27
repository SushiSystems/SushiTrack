# Design map

Every live topic has exactly one document in this folder.

## Topics

<!-- topics:begin -->
| Topic | State | About |
| --- | --- | --- |
| [BUILD_THROUGHPUT](BUILD_THROUGHPUT/README.md) | Shipped | SushiBuild policy adoption, shared Eigen precompiled header and unity test batching |
| [CLI](CLI/README.md) | Shipped | st answers to the verbs, help panels and flags that every Sushi CLI shares. |
| [INFERENCE](INFERENCE/README.md) | Open | SushiAI runs stock detection and ReID inside SushiTrack while narrow C++, C-plugin, Python and MOT-file ports stay open for external detectors, trackers and custom benchmarks. |
| [MIGRATION](MIGRATION/README.md) | Shipped | The repository came from a project that carried another name, another licence and a layout of its own. |
| [PROFILING](PROFILING/README.md) | Open | SushiTrack records its frame, stages, counters and track events through SushiProfiler, and the benchmark reads its latency from the record. |
| [WEAK_CPU](WEAK_CPU/README.md) | Open | SushiTrack runs correctly and within a small frame budget on one or two cores of an ARM or a low-end x86 CPU. |
<!-- topics:end -->

The design of the Typer command layer shipped and is archived as
the cli typer migration document in the version history.
