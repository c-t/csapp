# Massif Phase 0 Investigation

## Problem Statement

Heap usage changes as a program allocates and releases memory. A final total
cannot show when the heap grew, whether a peak was temporary, or which
allocation contexts contributed most to the live bytes.

Massif investigates heap usage as a profile over a run. It records snapshots
of live usage and makes the growth and peak visible.

## Measurement Model

For each successful tracked allocation, the profiler records the requested
byte size and its logical context. A matching release removes those bytes from
the live total. At a snapshot, the profiler records the current total and
per-context live-byte summary.

The implementation will distinguish:

- **Current heap bytes**: requested bytes from tracked allocations that have
  not been released
- **Peak heap bytes**: the maximum current heap-byte total observed
- **Snapshot usage**: current and context-attributed usage at a captured point
- **Allocation events**: successful tracked allocations and matching releases

These are API-level requested-byte measurements. They are not equivalent to
resident-set size and do not include allocator headers, fragmentation,
untracked allocations, or stacks.

## Relationship to Other Tools

Valgrind Massif produces heap profiles over time, including snapshots and
details around high-usage points. This project will teach the central
snapshot-and-peak ideas without claiming compatibility with Massif output or
automatic instrumentation.

MemProf already retains allocation records, aggregates allocation sites, and
reports potential unreleased allocations. Massif will instead prioritize
time-varying live usage, snapshot history, peak usage, and an at-a-glance
timeline. The tools may share the explicit-event approach, but their primary
results are different.

## Design Boundaries

- Callers explicitly report allocations and releases through the profiler API.
- Allocation contexts are caller-provided labels; stack unwinding is out of
  scope.
- Snapshot capture is explicit and deterministic; background sampling is out
  of scope.
- Requested bytes are the sole heap metric; RSS and allocator overhead are
  out of scope.
- The project has no Valgrind runtime or third-party library dependency.
- Invalid releases, counter overflow, allocation failures, and output errors
  must be surfaced rather than silently ignored.

## Roadmap from Phase 0

1. **Allocation Event Tracking** - maintain live allocation state and current
   requested bytes, validating duplicate and unknown events.
2. **Snapshots and Peak Usage** - capture usage over time and retain both
   lifetime and interval peak information.
3. **Context Attribution** - aggregate live usage by context at each snapshot.
4. **Timeline and Report** - render snapshot data and peak details through a
   caller-provided output stream.
5. **Workloads and CLI** - add deterministic example profiles and a small
   command-line interface.
6. **Massif v1.0** - integrate the completed workflow, documentation, tests,
   and release checks.

## Correctness and Interpretation

Every successful allocation event must increase live bytes exactly once, and
every valid release must subtract the matching size exactly once. Rejected
events must leave profiler state unchanged. Snapshot totals and context totals
must agree with current live state, while peak usage must never decrease.

Profiles describe only the events supplied by the workload. Results are
educational accounting, not a substitute for measuring a real process with
Valgrind Massif or an operating-system memory monitor.

## Phase 0 Findings

- A timeline of live heap bytes and a peak summary are the central outputs.
- Snapshots must preserve a consistent view of total and context-level usage.
- Explicit events make the result testable but do not observe arbitrary
  allocations made outside the API.
- Requested bytes must be clearly distinguished from RSS and allocator
  overhead.
- The tool should complement MemProf rather than duplicate its allocation
  history and potential-leak report.

## Phase 1 Findings

- The active allocation table stores only addresses that have not yet been
  released, avoiding stale pointers after callers free their allocations.
- Current bytes and active count update only after a complete event succeeds.
- Peak bytes are updated on allocation and remain unchanged on release.
- Duplicate allocations and unknown releases are explicit errors; an address
  can be reused after its earlier event is released.
- Dynamic table growth and byte totals are checked for overflow.

## Phase 2 Findings

- Snapshots preserve current count and bytes together with lifetime and
  interval peaks.
- An interval begins at the preceding snapshot's current heap level, so a
  decrease after capture does not erase the interval's starting usage.
- Capturing a snapshot appends history and resets only the interval peak;
  lifetime peak and heap statistics remain unchanged.
- Snapshot queries return copies, keeping stored history independent of caller
  modifications.

## Phase 3 Findings

- Context labels are copied and grouped by exact, case-sensitive equality.
- Active allocation counts and requested bytes are maintained per context
  alongside global heap statistics.
- Snapshots include only contexts with live allocations, preserving
  first-seen context order.
- Context summary history is immutable after capture, and its label pointers
  remain valid until tracker destruction.

## Phase 4 Findings

- A timeline bar is scaled against the lifetime peak, so snapshot usage remains
  comparable even when the peak occurred between snapshots.
- Snapshot reports include interval and lifetime peaks alongside context
  breakdowns; zero-context and no-snapshot cases are explicit.
- Labels are escaped in output, and report writes and flushes return errors to
  the caller rather than claiming success after an I/O failure.

## Phase 5 Findings

- A fixed sequence of real heap allocations and releases makes the profile
  reproducible while exercising growth, shrinkage, context attribution, and
  return to zero live usage.
- The default and explicit `demo` CLI modes run the same profile; help is
  available without initializing the tracker.
- Workload allocation and tracker errors are returned explicitly, and active
  blocks are released during error cleanup whenever tracker state permits.

## Phase 6 Findings

- The v1.0 CLI supports `demo`, `help`, and `version`; no arguments continue to
  run the demo.
- The `release` target builds the library and executable, runs tracker and
  workload tests, and exercises all CLI modes.
- Version information is exposed through `MASSIF_VERSION` and printed as
  `Massif v1.0`.
- The release preserves the measurement boundary: it profiles explicit API
  events and does not claim process-wide allocation interception.
