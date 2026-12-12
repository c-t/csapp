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

Responsibilities:

- Create and join worker threads
- Assign each worker a distinct counter
- Coordinate benchmark start and completion
- Propagate worker setup and execution errors

### Packed Counter Workload

Responsibilities:

- Allocate counters close together
- Update only the calling worker's counter
- Provide the false-sharing experiment case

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
