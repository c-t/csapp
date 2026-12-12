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

Responsibilities:

- Align and pad counter slots to the documented line-size assumption
- Keep update type and worker behavior equivalent to the packed case
- Provide the reduced-false-sharing comparison case

### Timing and Benchmark Engine

Responsibilities:

- Measure elapsed time with a monotonic clock
- Warm up workloads
- Run repeated trials
- Report a robust measurement statistic

### Correctness Validation

Responsibilities:

- Check every worker's final counter
- Detect incomplete workload execution
- Keep correctness failures separate from performance results

### Comparative Analysis

Responsibilities:

- Compare packed and padded timings
- Calculate throughput and relative speedup
- Compare results across thread counts
- Avoid assuming a particular result in advance

### Reporting

Responsibilities:

- Summarize configuration and measurements
- Present per-layout and per-thread results
- Explain the cache-line placement experiment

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
