# Interfaces

**Describes:** `source/c_api/sushitrack_c.cpp`

The runtime is organised around interfaces that the tracker depends on. Concrete implementations are wired up by the C-API entry point (`sushitrack_create_ex` in `source/c_api/sushitrack_c.cpp`) based on the `sushitrack_params_t` flags. The core orchestrator `Tracker` (see `include/SushiTrack/tracking/tracker.hpp`) consumes only the abstractions.

| Interface | Purpose | Concrete implementations |
|---|---|---|
| `StatePredictor` | State propagation/update | `KalmanFilter`, `NSAKalmanFilter`, `IMMFilter` |
| `GateValidator` | Mahalanobis gating | `KalmanFilter`, `NSAKalmanFilter`, `IMMFilter`, `NullGateValidator`, `InMemoryGateValidator` |
| `GatedStatePredictor` | Unified predictor + validator | `KalmanFilter`, `NSAKalmanFilter`, `IMMFilter` |
| `KalmanFactory` | Per-tracklet predictor factory | `GenericKalmanFactory` (registry-driven) |
| `CostCalculator` | Pairwise association cost | `IoUCostCalculator`, `DIoUCostCalculator`, `GIoUCostCalculator`, `SIoUCostCalculator`, `HeightIoUCostCalculator`, `LastObservationCostCalculator`, `CosineCostCalculator`, `ReIDFirstCostCalculator`, `PureReIDCostCalculator`, `FusedCostCalculator`, `GatedIoUCostCalculator`, `FuseScoreDecorator`, `ObservationMomentumDecorator` |
| `AssignmentSolver` | Bipartite assignment | `LAPJVSolver` (Jonker–Volgenant, one solve per group of matchable pairs) |
| `TimingPolicy` | dt normalisation, expiry | `FrameTimingPolicy`, `WallClockTimingPolicy` |

`KalmanFilterRegistry` is a plug-in registry. The library's Kalman variants register themselves in the process-wide instance through `KalmanFilterRegistrar<T>` and become selectable by `kalman_type`; a caller may own another instance and pass it to `GenericKalmanFactory` or `SushiTrack::create_tracker`.

Track lifecycle is governed by `TrackState` (`New`, `Tracked`, `Lost`, `Removed`, `Tentative`). When the IMM estimator is selected (`kalman_type=2`), each track also reports a motion regime (`Stationary`, `Cruising`, `Maneuvering`, or `Coasting`) derived from the IMM mode probabilities, plus a continuous `maneuver_probability` on the output track.
