# FalseShare

FalseShare is an educational benchmark for demonstrating false sharing in
multithreaded programs. It compares independent counters placed close together
with counters padded onto separate cache lines.

## Overview

False sharing occurs when threads update different variables that occupy the
same cache-coherence line. The variables are logically independent, but the
coherence protocol transfers ownership of the shared line between cores.

## Goals

- Understand cache-coherence granularity
- Distinguish false sharing from true data sharing
- Compare packed and cache-line-padded counters
- Measure the impact of thread count and workload size
- Explain variability in concurrent benchmarks

## Learning Objectives

- Cache-line behavior
- Cache-coherence ownership and invalidation
- Multithreaded workload design
- Atomic operations and data-race correctness
- Benchmark repeatability and interpretation

## Progress

- [x] Phase 0 - Investigation
- [x] Phase 1 - Thread Workload Infrastructure
- [x] Phase 2 - Packed Counter Workload
- [x] Phase 3 - Padded Counter Workload
- [x] Phase 4 - Timing and Benchmark Engine
- [x] Phase 5 - Thread Scaling and Repeated Trials
- [x] Phase 6 - Comparative Analysis
- [x] Phase 7 - Reporting
- [x] Phase 8 - FalseShare v1.0

## Planned Experiment

```text
Packed Counters                 Padded Counters
Thread 0 -> counter 0           Thread 0 -> cache line 0
Thread 1 -> counter 1           Thread 1 -> cache line 1
Thread 2 -> counter 2           Thread 2 -> cache line 2
       Shared line                    Separate lines
```

Both workloads will use the same number of threads, increments, and counter
type. Only counter placement should differ. The benchmark will report
measurements, not assume padded counters are always faster on every system.

## Phase 1: Thread Workload Infrastructure

The worker runner creates a requested number of POSIX threads, releases their
callbacks together after successful thread creation, and joins every worker
before returning. A failed thread creation aborts the start gate so workers
already created do not run the workload. Callback failures and thread-system
errors are returned with the relevant worker index and error code when
available.

Run the infrastructure checks and demo with:

```bash
make test
make
./build/falseshare
```

## Phase 2: Packed Counter Workload

The packed workload allocates a contiguous array of atomic 64-bit counters,
assigns one counter to each worker, and performs the requested relaxed atomic
increments. It returns each final count after all workers join, allowing the
caller to validate work independently of timing. A zero-iteration run is
supported; worker count must be positive and the output array must hold one
count per worker.

The counters are contiguous to form the packed-layout case. The exact cache-line
effect depends on the platform and will be compared with the padded layout in a
later phase.

## Phase 3: Padded Counter Workload

The padded workload keeps the same atomic 64-bit counter type, worker count,
and increments per worker as the packed case. Each counter occupies an
independently 64-byte-aligned slot, allocated with C11 `aligned_alloc`, to
separate worker update targets under the experiment's documented 64-byte
cache-line assumption. This is an explicit layout assumption, not runtime
hardware detection. The Phase 3 demo displayed both final counts; timing is
introduced in Phase 4.

## Phase 4: Timing and Benchmark Engine

The single-configuration benchmark API runs one untimed warm-up for each
layout, then times one full packed and padded workload invocation with POSIX
`CLOCK_MONOTONIC`. It validates that every worker completed the requested
increments before returning elapsed times in nanoseconds. Timings include
counter allocation, thread creation, work, joins, and cleanup. A single
measurement is illustrative and does not establish that either layout is
consistently faster.

## Phase 5: Thread Scaling and Repeated Trials

The scaling API accepts a list of positive worker counts, a positive iteration
count, and a positive trial count. It warms each layout once for each worker
count, validates every measured run, and alternates which layout runs first
across trials. Results contain the median elapsed nanoseconds for each layout
and worker count; for an even trial count, the median is the integer average of
the two middle samples. The demo uses worker counts 1, 2, and 4 with five
trials. Its measurements include allocation and thread lifecycle costs and are
not guaranteed to favor either layout.

## Phase 6: Comparative Analysis

The analysis consumes Phase 5 median measurements and requires a one-worker
baseline. For each configuration it reports packed and padded throughput
(total worker increments per second), padded speedup (`packed median / padded
median`, so values above 1 favor padding), and each layout's scaling efficiency
relative to its one-worker throughput. Efficiency is not capped, so observed
superlinear values remain visible. Zero-duration medians are rejected because
the derived ratios would be undefined. These metrics describe the measured
machine and run; they are not claims that padding always improves performance.

## Phase 7: Reporting

The report writer presents the run configuration, worker-count rows, median
times, throughput, padded speedup, and per-layout scaling efficiency. It
defines how to interpret the speedup, identifies the 64-byte cache-line value
as an assumption, and notes that allocation and thread lifecycle costs are
included in timing. Reports are written to a caller-provided `FILE *`; the demo
writes to standard output. Write and flush errors are returned explicitly.

## Phase 8: FalseShare v1.0

FalseShare v1.0 integrates the workload, scaling benchmark, analysis, and
reporting into a runnable command-line tool. It reports version `1.0`; running
with no mode or with `demo` runs the full scaling benchmark and comparative
report. `help` documents the modes, and `version` prints the release version.

## Build

```bash
make
```

## Run

```bash
./build/falseshare
./build/falseshare demo
./build/falseshare help
./build/falseshare version
```

`make release` builds the tool, runs all tests, checks the CLI modes and invalid
command handling, then exercises the default report.

## References

- CS:APP Chapter 6
- Cache-coherence protocols
- Linux `perf c2c` false-sharing analysis
- POSIX threads
