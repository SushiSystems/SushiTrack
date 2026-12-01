# Continuous integration

| ID | Pri | State | Title | Done when | Blocked by | Source | Origin | Opened |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| B-24 | P2 | blocked | Run the MOT benchmarks in the nightly workflow | `nightly.yml` runs `st eval` on a runner that holds the sequences and records the figures | external: no runner holds the MOT17, MOT20 and DanceTrack sequences, which are not in git |  |  | 2026-10-21 |
| B-30 | P2 | open | Clear the known findings of the shared checkers | tools/known_findings.toml holds no entry and sushicore.tools.check_all is clean without it |  |  |  | 2026-11-05 |
| B-48 | P3 | open | A Debug tree fails to configure on Linux: the distribution GTest names no Debug import | a limitation chosen on purpose; the detail file gives the reason |  | `cmake/SushiTrackTests.cmake` |  | 2026-10-30 |
| B-49 | P2 | blocked | st setup installs no SushiLog or SushiProfiler CLI, so st build says 'cannot run sl' | the fix from the dependency is taken | external: the fix from the dependency | `.github/workflows/ci.yml` | dependency | 2026-10-30 |
