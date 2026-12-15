# Weak CPU

**Status:** Open — phases 1 to be verified
**About:** SushiTrack runs correctly and within a small frame budget on one or two cores of an ARM or a low-end x86 CPU.
**Modules:** none

## Problem

SushiTrack is deployed on one or two cores of an ARM board or a low-end x86 CPU, next to a detector
that wants every cycle it can get. Development and the published benchmarks run on a six-core
desktop with AVX2, which hides three kinds of fault.

The build can be unable to run at all: AVX2 compiled in unconditionally is an illegal instruction
on most Atom and Celeron parts. The frame budget can go to work that does nothing: on a crowded
sequence about three quarters of a frame is the primary association, and that stage solves one
dense problem over every track and detection although each track overlaps a handful of boxes. And
state can go wrong without an error: a cached matrix factor that outlives its state, or one
non-finite time step that never leaves a track again. On a device nobody is watching, the last kind
is the expensive one.

## Solution

Work is removed before arithmetic is tuned, and nothing is traded for speed that a benchmark run
would notice: every phase is checked against the MOT17, MOT20 and DanceTrack scores of the code it
replaces.

The assignment problem is split before it is solved. Only pairs whose cost is at or under the match
threshold can ever be matched, and those pairs form a bipartite graph whose connected components
are independent, so each component is solved alone. That is exact only if leaving a track and a
detection unmatched costs exactly the threshold, which is the extension `lap.lapjv` uses for
`cost_limit` and ByteTrack relies on. The solver follows that rule.

Per-pair and per-track code then loses its overhead: box accessors inline, a cost loop reads each
track's numbers once per row, and the constant-velocity Kalman steps are written for the block
structure of their matrices instead of as dense 8x8 products.

The x86 default is the architecture baseline. A build for a known CPU turns AVX2 on by name, because
the wrong default fails as a crash in the field and the wrong option fails as a slower build.

## Literature review

Jonker and Volgenant, "A shortest augmenting path algorithm for dense and sparse linear assignment
problems", Computing 38 (1987), is the solver and stays. Kazmar's `lap` package defines the
`extend_cost` / `cost_limit` construction, with dummy cells at half the limit, that ByteTrack
(Zhang et al., ECCV 2022) calls; that definition is taken. OC-SORT (Cao et al., CVPR 2023) defines
the observation-centric momentum and re-update terms, which are kept as they are.

Greedy matching and the auction algorithm were set aside: the first changes which tracks match, the
second is approximate at the step sizes that make it fast. Threads were set aside because the
target has one core. A fixed-point filter was set aside because no target here lacks an FPU.

## Design

The seams do not move. `AssignmentSolver`, `CostCalculator`, `StatePredictor` and the C API keep
their signatures, so every change is behind an interface a caller already holds.

- The split into components is a private unit of `source/association/`, used by `LAPJVSolver`. The
  solver still owns the solve; the unit owns only which rows and columns belong together.
- `KalmanFilter` holds no cache and no lock. A gate query factors its own 4x4 innovation
  covariance; a batched query factors it once for the batch.
- A time step that is not a finite, positive number is replaced by the nominal frame interval at
  the entry of `Tracker::update`, the one place a caller's `dt` enters.
- The x86 instruction set is one cache variable of the build policy. ARM builds take no flag from
  it.
- Latency is a property of a run on a machine, so it is measured by a command (`st bench`) that
  pins the process, repeats the run and prints the spread. A number on a documentation page comes
  from that command and links its raw output.

`Tracklet` keeps its state mutex: `get_mean` and `get_covariance` document a thread-safe copy, and
dropping that promise is a change of public contract.

## Phases

| Id | Phase | State |
| --- | --- | --- |
| 1 | An x86 build runs on any x86-64 CPU; AVX2 is an option of the build | built |
| 2 | Assignment prices an unmatched pair at the threshold and solves each connected group of pairs alone | verified |
| 3 | Per-pair and per-track arithmetic is inlined and closed-form: boxes, cost loops, Kalman predict and update | verified |
| 4 | Silent state faults are closed: the gating cache, a non-finite dt, an empty feature history, the output order | verified |
| 5 | Latency is measured on a chosen number of cores by st bench, and the published tables come from it | verified |

## Open questions

- How the figures scale onto a real Cortex-A board. Nothing here has run on ARM hardware; a single
  pinned desktop core shows the relative gain only. A run of `st bench` on the target settles it.
- Whether `AssignmentSolver::solve` should return matches as pairs in one flat vector. The present
  `std::vector<std::vector<int>>` allocates once per match per frame, and changing it breaks a
  public interface.
