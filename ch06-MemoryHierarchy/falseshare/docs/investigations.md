# FalseShare Phase 0 Investigation

## Phase 8: v1.0 Release Findings

- The no-argument invocation continues to run the full demonstration.
- Explicit `demo`, `help`, and `version` modes provide a small predictable CLI.
- Invalid commands return failure and print usage guidance to standard error.
- The release target exercises CLI modes, tests, and the complete report demo.

## Phase 7: Reporting Findings

- The report includes enough configuration to interpret the per-worker results:
  iterations, worker counts, warm-ups, trial count, and the cache-line
  assumption.
- It reports medians and analysis metrics without declaring a universal
  performance winner.
- A `FILE *` interface lets the caller choose standard output or a file while
  allowing write and flush failures to be surfaced.
- The explanation distinguishes padded speedup from scaling efficiency and
  notes that thread and allocation overhead is part of each timed run.

## Phase 6: Comparative Analysis Findings

- Throughput uses the total updates across all workers divided by median
  elapsed time; it is therefore comparable across configurations with
  different worker counts.
- Padded speedup is defined as packed median time divided by padded median
  time, making values above 1 indicate a faster padded measurement.
- Scaling efficiency uses the matching layout's single-worker throughput as
  its baseline and is intentionally not capped at 100%.
- Zero-duration measurements cannot produce meaningful ratios and are returned
  as analysis errors rather than silently substituted values.
- Derived metrics are descriptive only; system load, scheduling, cache
  topology, and thread lifecycle overhead can affect them.

## Phase 5: Scaling and Repeated-Trial Findings

- Per-worker-count medians reduce sensitivity to isolated noisy samples; they
  do not eliminate scheduler, topology, or system-load effects.
- Alternating the first layout in each measured pair reduces a fixed
  packed-first ordering bias.
- Each timed run checks all worker counts against the requested iteration
  count before the sample is accepted.
- Timing continues to include allocation, thread creation, join, and cleanup
  costs; both layouts use the same path and parameters.
- Demo defaults of 1, 2, and 4 workers with five trials are illustrative, not
  hardware-tuned recommendations.

## Phase 4: Timing Findings

- POSIX `CLOCK_MONOTONIC` measures elapsed wall-clock nanoseconds without
  depending on changes to calendar time.
- Each layout receives one untimed warm-up, followed by one measured run.
- The engine validates all per-worker counts before reporting the measurements.
- Timed calls include counter allocation, thread creation, joining, and
  cleanup; these costs are part of the current workload API.
- A single packed-then-padded sample is only illustrative. Phase 5 will add
  repeated trials and thread-count scaling before comparing performance.

## Phase 3: Padded Counter Findings

- Each padded counter is aligned to the documented 64-byte cache-line
  assumption and occupies at least one such slot.
- C11 `aligned_alloc` is used because ordinary `malloc` does not guarantee
  extended 64-byte alignment.
- Packed and padded cases use the same atomic type, memory order, worker
  count, and iteration count; only counter placement differs.
- The selected 64-byte alignment is a compile-time experiment assumption, not
  detected from hardware.

## Phase 2: Packed Counter Findings

- A contiguous array of atomic 64-bit counters gives each worker a distinct
  adjacent update target without introducing a data race.
- Relaxed atomic increments preserve per-counter correctness without imposing
  synchronization between independent counters.
- The workload returns final counts only after all worker threads join, so
  callers can verify work independently of elapsed-time measurements.
- Contiguous placement is the packed experiment layout, but whether counters
  share a cache line depends on platform layout and hardware.

## Phase 1: Worker Infrastructure Findings

- POSIX threads provide the required portable worker model for this experiment.
- A condition-variable start gate lets the runner start all callbacks together
  only after successful creation of the requested worker set.
- If creation fails partway through, the gate can release existing workers in
  abort mode and the runner joins them without entering the experiment.
- Each callback receives a unique index and may return a nonzero status; the
  runner reports the first observed callback or pthread failure.
- The generic runner does not assign counters, enforce iteration counts, or
  measure time; those concerns belong to subsequent phases.

## Problem Statement

Multithreaded programs can suffer poor scaling even when threads update
different variables and do not logically share data. If those variables occupy
the same cache-coherence line, writes by one core can invalidate copies held by
other cores.

This behavior is called **false sharing**: the program's data ownership is
independent, but the hardware maintains coherence at cache-line granularity.

## Cache-Coherence Background

Caches transfer and track data in cache lines rather than individual
independent variables. A common line size is 64 bytes, though systems differ.
When a core writes to a line, the coherence protocol may require exclusive
ownership and invalidate other cached copies.

Two threads updating distinct counters in one line can therefore cause the line
to move between cores repeatedly. Counters on separate lines avoid that
particular ownership conflict.

## False Sharing vs. True Sharing

### False Sharing

- Threads update different variables.
- The variables happen to occupy the same cache line.
- The program has no logical dependency between those variables.
- Coherence traffic is caused by physical placement.

### True Sharing

- Threads read or write the same variable or data structure.
- Synchronization and ownership are required by the program itself.
- Padding does not remove the logical communication.

FalseShare will isolate false sharing by giving every worker a distinct counter.

## Planned Workload

### Packed Counters

Store independent per-thread counters close together so multiple write targets
fit on a cache line. Each worker repeatedly updates only its assigned counter.

### Padded Counters

Give each worker a cache-line-aligned, cache-line-sized counter slot. The
worker's counter value, type, and iteration count remain the same as in the
packed case.

The comparison should change layout only. A 64-byte line is a reasonable
educational default, but it is not universal; the implementation should make
the assumption visible and avoid presenting it as hardware detection.

## Correctness

Each worker writes a distinct counter. Atomic increments are a straightforward
way to ensure each iteration performs a memory update and remains data-race
free, even if the compiler cannot otherwise observe the writes. The same atomic
type and memory order must be used for both layouts.

After joining all workers, validate each counter against its expected increment
count. Correctness checks are required independently of timing results.

## Measurement Considerations

Results can vary with:

- Number of available physical and logical cores
- Thread scheduling and CPU migration
- Cache topology and coherence implementation
- Atomic-operation cost
- Compiler and optimization settings
- Background system load
- Workload size and timer resolution

The benchmark should warm up workloads, run multiple trials, and report a
robust statistic such as the median. It should not assert that false sharing
always produces a fixed slowdown or that padding always wins on every machine.

Hardware counters and tools such as `perf c2c` may help explain results, but
they should not be required for the basic experiment.

## Project Goals

FalseShare should answer:

- What is false sharing, and how is it different from true sharing?
- Do independent packed counters scale differently from padded counters?
- How does the result vary with thread count?
- Are all worker updates accounted for correctly?
- How stable are the measurements across repeated trials?

## Phase 0 Findings

- False sharing is caused by independent writable values sharing a coherence
  line, not by sharing the same C variable.
- The packed and padded workloads must use equivalent update operations and
  differ only in memory layout.
- Per-thread counters avoid true-sharing contention.
- Measurements are system-dependent and require correctness checks and repeated
  trials.
- A common 64-byte line is an explicit experiment assumption, not a universal
  hardware fact.
