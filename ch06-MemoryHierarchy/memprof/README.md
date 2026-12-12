# MemProf

MemProf is an educational memory-allocation profiler for Chapter 6 of CS:APP.
It explores how programs allocate, retain, and release heap memory, and helps
identify high-use regions and unfreed allocations.

## Goals

- Understand heap allocation lifecycles
- Track active allocations and freed allocations
- Measure current and peak heap usage
- Attribute memory usage to allocation sites
- Detect unreleased memory
- Produce allocation summaries and reports

## Learning Objectives

- Heap allocation behavior
- Memory ownership
- Allocation-site analysis
- Peak memory usage
- Leak detection
- Memory-profiler design

## Progress

- [x] Phase 0 - Investigation
- [ ] Phase 1 - Allocation Tracking
- [ ] Phase 2 - Allocation Records
- [ ] Phase 3 - Heap Statistics
- [ ] Phase 4 - Allocation-Site Analysis
- [ ] Phase 5 - Leak Detection
- [ ] Phase 6 - Snapshots and Peak Usage
- [ ] Phase 7 - Reporting
- [ ] Phase 8 - MemProf v1.0

## Planned Scope

MemProf will provide a small, dependency-free C profiler that demonstrates
the core data and reporting concepts used by memory-allocation tools.

```text
Allocation
    |
    v
Allocation Record
    |
    +--> Active Heap Statistics
    |
    +--> Allocation-Site Counts
    |
    +--> Lifetime Tracking
    |
    +--> Leak Report
```

## Build

```bash
make
```

## Run

```bash
./build/memprof
```

## References

- CS:APP Chapter 6
- C allocation and ownership models
- Valgrind: Massif and Memcheck concepts
- heaptrack
- AddressSanitizer allocation diagnostics
