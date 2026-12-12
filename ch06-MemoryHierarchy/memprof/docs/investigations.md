# MemProf Phase 0 Investigation

## Problem Statement

Heap memory can remain allocated longer than necessary or remain unfreed until
process exit. Aggregate process metrics such as resident-set size do not explain
which allocations or code paths cause heap growth.

MemProf investigates allocation behavior by recording each allocation,
matching it with a corresponding release, and aggregating the observed data.

## Memory Allocation Lifecycle

A basic allocation lifecycle is:

```text
malloc(size)
    |
    v
Allocate memory
    |
    v
Use memory
    |
    v
free(address)
    |
    v
Return memory to heap
```

For this project, an allocation is:

- **Current** when the address has been allocated and not yet freed
- **Released** when a matching free operation is observed
- **Leaked** when it remains active at the end of the profiling run

## Heap Metrics

MemProf should distinguish the following metrics:

- Total allocation calls
- Total released allocation calls
- Total bytes requested
- Total bytes currently active
- Peak active bytes
- Count of active allocations
- Count of allocations at leak time

Requested bytes differ from system-level RSS:

- They describe application-owned allocation requests.
- They do not include heap metadata or allocator fragmentation.
- They provide deterministic learning examples independent of allocator internals.

## Allocation Records

Each allocation can be represented by:

```c
typedef struct {
    void *address;
    size_t size;
    const char *site;
    long sequence;
    int active;
} allocation_record_t;
```

The address identifies the allocation for matching with `free`. The size
supports active-byte totals. The site identifies the source location or logical
allocation label. The sequence provides a stable ordering.

## Allocation-Site Analysis

Raw allocations can be aggregated by site:

```text
Site A  -> 40 allocations, 4000 bytes
Site B  -> 10 allocations, 8000 bytes
```

This answers how often a code path allocates and how much memory it retains.
A smaller allocation count with a larger byte count may indicate few large
objects, while a large count may indicate repeated temporary allocations.

## Leak Detection

Leak detection requires:

1. Recording allocations when they occur.
2. Marking records inactive when addresses are released.
3. Detecting active records at the end of the run.
4. Reporting the address, size, and allocation site.

MemProf should not claim that every active allocation is a leak. The run summary
may identify active allocations that were not released before the snapshot or
process end.

## Snapshots

A snapshot captures state at a point in time:

- Active allocation count
- Active bytes
- Peak active bytes
- Allocations added since the previous snapshot
- Bytes added since the previous snapshot

Snapshots show heap growth and support a simplified version of timeline analysis
without implementing live process instrumentation.

## Existing Tools

### Valgrind Memcheck

Detects invalid memory access and identifies memory leaks with allocation
backtraces.

### Valgrind Massif

Samples heap and stack growth over time and produces detailed memory profiles.

### heaptrack

Records allocation counts, sizes, lifetime information, and allocation sites.

### AddressSanitizer

Uses runtime instrumentation to detect memory errors and allocation misuse.

MemProf will implement a focused subset suitable for an educational C project.

## Project Goals

MemProf should answer:

- Which allocations are still active?
- How many bytes are currently allocated?
- What is the peak heap usage?
- Which allocation sites retain the most memory?
- Which allocations remain unreleased?
- How does heap usage change over time?

## Phase 1 Findings

Allocation lifecycle tracking can be implemented independently of allocator
interception by accepting explicit allocation and release events from callers.
The tracker stores only active addresses at this stage:

- Successful allocation events add an address.
- Release events remove a previously tracked address before it is freed.
- Duplicate active addresses and untracked releases are reported as errors.
- Reusing an address after its earlier allocation was released is valid.

This keeps lifecycle behavior deterministic and testable. Sizes, allocation
sites, and historical records remain future work.
