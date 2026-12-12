# FalseShare Design

## Objective

Demonstrate the performance effect of false sharing by comparing packed
per-thread counters with cache-line-padded per-thread counters.

## Architecture

```text
Configuration
     |
     v
Thread Workload
     |
     +--> Packed Counter Layout
     |
     +--> Padded Counter Layout
     |
     v
Timing and Repeated Trials
     |
     v
Correctness Validation
     |
     v
Comparative Analysis
     |
     v
Report
```

## Planned Components

### Thread Workload Infrastructure

Implemented in Phase 1 as a reusable worker runner. It:

- Creates and joins a caller-selected number of POSIX threads.
- Passes each callback a stable worker index and shared context.
- Uses a mutex/condition-variable start gate so callbacks begin only after all
  workers have been created successfully.
- Aborts the gate and joins created threads when thread creation fails.
- Propagates callback failures and pthread errors to the caller.

Counter assignment and workload-specific coordination remain the
responsibility of later phases.

### Packed Counter Workload

Implemented in Phase 2 as a workload built on the Phase 1 worker runner:

- Allocates a contiguous array of atomic 64-bit counters.
- Assigns each worker only its indexed counter and runs the same requested
  number of relaxed atomic increments.
- Joins all workers before loading final counts into the caller's output
  array.
- Permits zero iterations while requiring a positive worker count and valid
  output storage.

The contiguous array establishes packed placement; cache-line behavior is
platform-dependent and will be assessed against the padded workload in Phase 3.

### Padded Counter Workload

Implemented in Phase 3 with the same worker behavior and atomic counter type
as the packed workload:

- Gives each counter a 64-byte alignment and at least 64 bytes of storage.
- Allocates the array with C11 `aligned_alloc`, using the padded type's
  alignment and an allocation size that is a multiple of that alignment.
- Runs the same number of relaxed atomic increments per worker and returns
  final counts after joining.

The 64-byte value is an experiment assumption, not hardware detection. The
demo verifies equivalent counts without making a performance claim.

### Timing and Benchmark Engine

Implemented in Phase 4 for one worker-count and iteration configuration:

- Executes one untimed warm-up per layout.
- Measures one complete packed and padded workload invocation using
  `CLOCK_MONOTONIC`.
- Validates every worker's final count and returns elapsed nanoseconds.
- Reports clock and validation failures distinctly.

The duration includes allocation and thread lifecycle costs. Thread scaling and
repeated trials are handled in Phase 5; Phase 4 results are not statistical
summaries.

### Thread Scaling and Repeated Trials

Implemented in Phase 5 through a scaling API that accepts worker-count
configurations, an iteration count, and a trial count:

- Performs one untimed warm-up per layout for each worker-count configuration.
- Alternates packed-first and padded-first ordering across measured trials.
- Validates every timed run, then reports the median elapsed nanoseconds for
  each layout and configuration.
- Defines an even-sized sample median as the integer average of its two middle
  sorted samples.

The demo exercises worker counts 1, 2, and 4 with five trials. Result summaries
remain independent per worker count; comparative analysis is deferred to Phase
6.

### Comparative Analysis

Implemented in Phase 6 over the Phase 5 medians:

- Computes packed and padded total-update throughput for each worker count.
- Computes padded speedup as packed median time divided by padded median time.
- Computes per-layout scaling efficiency relative to the single-worker
  throughput; the analysis requires a one-worker result as its baseline.
- Rejects zero-duration medians rather than producing undefined ratios.
- Preserves measured results without capping superlinear efficiencies or
  assuming that padding wins.

### Correctness Validation

Responsibilities:

- Check every worker's final counter
- Detect incomplete workload execution
- Keep correctness failures separate from performance results

### Reporting

Implemented in Phase 7 as a `FILE *` report writer used by the demo:

- Summarizes iterations, worker counts, warm-up/trial settings, and the cache
  line assumption.
- Presents per-layout medians, throughput, padded speedup, and scaling
  efficiency for each worker count.
- Explains metric interpretation and measurement caveats.
- Returns output and flush errors instead of silently reporting success.

### FalseShare v1.0

Phase 8 packages the analysis and report into a small CLI with `demo`, `help`,
and `version` modes. Invoking the executable with no mode preserves the demo
behavior. The release target exercises each mode and verifies invalid commands
fail.

## Planned Phases

Phase 1 - Thread Workload Infrastructure

Phase 2 - Packed Counter Workload

Phase 3 - Padded Counter Workload

Phase 4 - Timing and Benchmark Engine

Phase 5 - Thread Scaling and Repeated Trials

Phase 6 - Comparative Analysis

Phase 7 - Reporting

Phase 8 - FalseShare v1.0

## Design Boundaries

- FalseShare measures a controlled synthetic workload, not arbitrary
  applications.
- The configured cache-line size is an experiment parameter or documented
  default, not necessarily detected hardware information.
- Performance results are observations and are not correctness assertions.
- Hardware-counter integration is optional.
