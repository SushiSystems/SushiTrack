# Continuous integration

| ID | Pri | State | Title | Done when | Blocked by | Source | Origin | Opened |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| B-30 | P2 | open | Clear the known findings of the shared checkers | tools/known_findings.toml holds no entry and sushicore.tools.check_all is clean without it |  |  |  | 2026-11-05 |
| B-49 | P1 | blocked | st setup installs no SushiLog or SushiProfiler CLI, so st build says 'cannot run sl' | the fix from the dependency is taken | external: the fix from the dependency | `.github/workflows/ci.yml` | dependency | 2026-10-30 |
| B-59 | P0 | open | The Windows CI job times out in every C++ test shard, so the gate is red | The Windows job runs the small and medium tests and passes in a CI run |  | `.github/workflows/ci.yml` |  | 2026-12-23 |
