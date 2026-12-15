# Tracker

| ID | Pri | State | Title | Done when | Blocked by | Source | Origin | Opened |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| B-10 | P2 | unmeasured | Suppress duplicates within the tracked pool | a benchmark run shows `remove_duplicate_tracklets` over the tracked pool drops the same-object duplicate identities of dense scenes without losing HOTA |  |  |  | 2026-10-19 |
| B-11 | P2 | unmeasured | Gate the IMM on the mixture innovation covariance | a benchmark run compares the gate on the mode-weighted covariance with the gate on the collapsed 8-D estimate |  |  |  | 2026-10-19 |
| B-12 | P2 | unmeasured | Run the coordinated-turn update only under a manoeuvre | a benchmark run shows the IMM cost per frame falls with tracking output unchanged |  |  |  | 2026-10-19 |
| B-51 | P2 | open | mot_engine skips the frames that hold no detections | mot_engine calls update once for every frame of the sequence, with an empty list where det.txt has no rows |  | `applications/benchmarks/mot_engine/mot_runner.cpp` |  | 2026-12-16 |
| B-52 | P2 | open | The IMM scales the CA x-acceleration noise by the aspect ratio in xyah mode | with enable_xyah the CA mode's x and y acceleration noise both scale with the box height, pinned by a test |  | `source/filtering/imm_filter.cpp` |  | 2026-12-16 |
