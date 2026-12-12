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
- [x] Phase 1 - Allocation Tracking
- [x] Phase 2 - Allocation Records
- [x] Phase 3 - Heap Statistics
- [x] Phase 4 - Allocation-Site Analysis
- [x] Phase 5 - Leak Detection
- [x] Phase 6 - Snapshots and Peak Usage
- [x] Phase 7 - Reporting
- [x] Phase 8 - MemProf v1.0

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

## Phase 1 - Allocation Tracking

Implemented a dynamic tracker for allocation and release events:

- Register a non-NULL address after a successful allocation
- Remove an address before freeing its allocation
- Query whether an address is currently tracked
- Query the number of active tracked allocations
- Return explicit statuses for duplicate, unknown, and invalid events

The tracker observes allocation events; it does not replace `malloc`/`free` or
intercept allocations automatically. Register addresses after successful
allocation and remove them before calling `free`. The demo uses real allocations
and reports event counts. Phase 2 adds allocation sizes and sites to the records.

## Phase 2 - Allocation Records

Each allocation now creates a persistent record containing:

- Numeric address snapshot
- Requested byte size
- Copied allocation-site label
- Monotonically increasing sequence number
- Active or released state

Releasing an allocation marks its record released instead of removing its
history. Reused addresses create new records. The tracker exposes indexed record
access and maintains the existing active-allocation queries. Site strings remain
valid until the tracker is destroyed.

## Phase 3 - Heap Statistics

The tracker maintains and exposes:

- Total allocations and releases
- Total bytes requested and released
- Current active allocation count and bytes
- Peak active bytes

Statistics update only when an event is successfully recorded. Allocation
counter and byte-total overflow is reported without adding a partial record.
The demo prints both the allocation history and aggregate heap statistics.

## Phase 4 - Allocation-Site Analysis

Per-site summaries report allocation count, active allocation count, bytes
requested, bytes currently active, and bytes released. Site summaries preserve
first-seen order, and the tracker can identify the site with the most active
bytes. Site labels use exact, case-sensitive string matching.

## Phase 5 - Leak Detection

The tracker can summarize and enumerate allocations still active at a profiling
snapshot. The summary includes outstanding allocation count and bytes; each
entry includes its address, size, site, and sequence. These are potential leaks:
the tracker observes explicit allocation/release events but cannot determine
whether an outstanding allocation is intentionally retained.

## Phase 6 - Snapshots and Peak Usage

Snapshots preserve heap state over time, including active allocations and
bytes, cumulative statistics, lifetime peak usage, and peak bytes observed
within the snapshot interval. Each snapshot also records allocation count and
requested bytes added since the prior snapshot. The first snapshot measures
from tracker initialization. Snapshots can be queried by sequence.

## Phase 7 - Reporting

`memprof_write_report` writes one consolidated report to a caller-provided
`FILE *`, including allocation history, heap statistics, site analysis,
potential leaks, and snapshots. It returns explicit status codes for invalid
inputs, inconsistent tracker data, and output errors.

## Phase 8 - MemProf v1.0

MemProf v1.0 integrates all implemented phases with a small command-line
interface and an end-to-end release target. It reports version `1.0`; running
with no mode or with `demo` runs the allocation demonstration.

## Run

```bash
./build/memprof
./build/memprof demo
./build/memprof help
./build/memprof version
```

## Test

```bash
make test
make release
```

The tracker tests cover allocation/release lifecycle, record metadata, copied
site labels, site aggregation and ranking, repeated addresses, retained history,
leak summaries and entries, snapshot deltas and interval peaks, capacity growth,
snapshot history growth, report sections, duplicate and unknown events, and
invalid arguments.

`make release` builds MemProf, runs the test suite, checks version and help
output, and runs the default demo.

## References

- CS:APP Chapter 6
- C allocation and ownership models
- Valgrind: Massif and Memcheck concepts
- heaptrack
- AddressSanitizer allocation diagnostics
