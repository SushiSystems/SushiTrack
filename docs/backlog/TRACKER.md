# Tracker

| ID | Pri | State | Title | Done when | Blocked by | Source | Origin | Opened |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| B-10 | P2 | unmeasured | Suppress duplicates within the tracked pool | a benchmark run shows `remove_duplicate_tracklets` over the tracked pool drops the same-object duplicate identities of dense scenes without losing HOTA |  |  |  | 2026-10-19 |
| B-11 | P2 | unmeasured | Gate the IMM on the mixture innovation covariance | a benchmark run compares the gate on the mode-weighted covariance with the gate on the collapsed 8-D estimate |  |  |  | 2026-10-19 |
| B-12 | P2 | unmeasured | Run the coordinated-turn update only under a manoeuvre | a benchmark run shows the IMM cost per frame falls with tracking output unchanged |  |  |  | 2026-10-19 |
| B-57 | P2 | open | Weight the evaluator's all-sequences mean by frames, or say it is a plain mean | the aggregate weights each sequence by its frame count, or its docstring and the pages say plain mean, pinned by a test |  | `applications/benchmarks/mot_engine/evaluator/report_generator.py` |  | 2026-12-17 |
| B-58 | P2 | open | Fix st eval saying TrackEval is missing while st doctor reports it ok | st doctor fails when the st environment cannot import TrackEval, and st eval names the module that is missing, pinned by a test |  | `cli/sushitrack_cli` |  | 2026-12-17 |
