# FalseShare Development Notes

## Phase 8

Released the integrated FalseShare v1.0 CLI with `demo`, `help`, and `version`
modes; no arguments still run the benchmark report. Expanded `make release` to
exercise the modes, reject an invalid command, run tests, and execute the
default demo.

Validation:

- `make clean && make release` builds with strict C11 warnings, runs all six
  test executables, checks CLI behavior, and writes the report.

## Phase 7

Implemented a reusable `FILE *` report writer and routed the demo output
through it. Reports include configuration, measurements, analysis definitions,
and system-dependent caveats. Added tests for report contents and invalid
inputs.

Validation:

- `make clean && make release` builds with strict C11 warnings, runs all six
  test executables, and writes the demo report to standard output.

## Phase 6

Added analysis for per-layout update throughput, padded-vs-packed speedup, and
scaling efficiency relative to the single-worker baseline. The demo now
displays these metrics alongside the medians. Added deterministic tests for the
calculation formulas and invalid/zero-time inputs.

Validation:

- `make clean && make release` builds with strict C11 warnings, runs all five
  test executables, and exercises the analysis demo.

## Phase 5

Added repeated-trial scaling across caller-provided worker-count configurations.
The engine alternates layout order, validates timed counter results, and returns
per-layout medians. Updated the demo to use 1, 2, and 4 workers over five trials.
Added tests for multi-configuration output, repeated trials, and invalid or
overflowing inputs.

Validation:

- `make clean && make release` builds with strict C11 warnings, runs all four
  test executables, and exercises the scaling demo.

## Phase 4

Added a monotonic-clock benchmark that warms each layout once, measures one run
per layout, and validates every final worker count. Updated the demo to report
the elapsed times and added tests for result population and invalid arguments.

Validation:

- `make clean && make release` builds with strict C11 warnings, runs all four
  test executables, and exercises the benchmark demo.

## Phase 3

Implemented aligned, padded atomic counters using C11 `aligned_alloc`. The
demo now runs both layouts with identical worker and iteration settings.
Added tests for final counts, zero iterations, invalid arguments, and
allocation-size overflow.

Validation:

- `make clean && make release` builds with strict C11 warnings, runs all three
  test executables, and exercises both demo workloads.

## Phase 2

Implemented the packed counter workload using contiguous atomic 64-bit
counters and the Phase 1 worker runner. Added tests for expected per-worker
counts, zero iterations, and invalid arguments. Updated the demo to show the
packed workload's final counts.

Validation:

- `make clean && make release` builds with strict C11 warnings, runs both test
  executables, and exercises the demo.

## Phase 1

Implemented the POSIX-thread worker runner with indexed callbacks, a shared
start gate, join handling, and error propagation. Added tests for successful
worker completion, callback failure reporting, and invalid arguments.

Validation:

- `make clean && make release` builds with strict C11 warnings, runs the
  workload tests, and exercises the demo.

## Phase 0

Project initialized.

### Objectives

- Investigate cache-line false sharing
- Distinguish false sharing from true sharing
- Define equivalent packed and padded workloads
- Identify correctness and measurement requirements
- Establish a phased implementation roadmap

### Questions

- Which cache-line size should be used by default, and how should it be exposed?
- How many worker threads and iterations should the demo use?
- Which synchronization primitive best coordinates benchmark starts?
- How many repeated trials and which summary statistic should be reported?
- How should systems with limited cores be handled?

### Design Boundaries

Phase 0 does not implement:

- Worker threads
- Counter layouts
- Timing or benchmark execution
- Hardware-counter collection

### Future Ideas

- Runtime cache-line-size selection
- CPU affinity experiments
- `perf c2c` integration
- NUMA placement comparisons
- Additional write-heavy data structures
