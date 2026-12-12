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
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uintptr_t address;
    size_t size;
    const char *site;
    size_t sequence;
    bool active;
} allocation_record_t;
```

The tracker uses the address while the allocation is active and retains its
numeric snapshot after release. The size supports active-byte totals. The site
identifies the source location or logical allocation label. The sequence
provides a stable ordering.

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

This keeps lifecycle behavior deterministic and testable. At the end of Phase
1, sizes, allocation sites, and historical records were still future work.

## Phase 2 Findings

Retaining released records enables history and address-reuse analysis without
keeping stale C pointers in the tracker:

- Store the address as a `uintptr_t` snapshot.
- Copy each allocation-site label into tracker-owned storage.
- Mark the active record released before the caller frees the allocation.
- Append a new sequence-numbered record when an address is reused.

In Phase 2, the active count was derived from record state. Phase 3 maintains
that count incrementally; records are retained until tracker destruction.

## Phase 3 Findings

Maintaining aggregate statistics at the event boundary makes reads constant
time and keeps the demo independent from a reporting pass. The tracked totals
include:

- Allocation and release event counts
- Requested and released byte totals
- Current allocation count and active bytes
- Peak active bytes

Counter and byte additions are checked before mutating tracker state. A rejected
overflow leaves the allocation history and all statistics unchanged.

## Phase 4 Findings

Allocation-site summaries make aggregate heap totals actionable by grouping
requests under their logical source labels. The tracker preserves site order by
first appearance and reports, per site:

- Allocation count and currently active allocation count
- Total requested bytes
- Currently active bytes
- Released bytes

The largest-active-site query ranks by current active bytes and resolves ties
using first-seen order. Site labels are matched exactly and case-sensitively.

## Phase 5 Findings

An allocation still marked active at the end of a profiling interval is
outstanding, but it is not necessarily a leak: the program may intentionally
retain it. MemProf therefore reports potential leaks from available event data:

- Outstanding allocation count and total bytes
- Each active allocation's address, size, site, and sequence
- Active allocations in original allocation order

The demo captures this summary before cleanup, while callers can release
allocations and query again to confirm the outstanding count returns to zero.

## Phase 6 Findings

Snapshots provide a deterministic timeline without sampling process RSS. Each
snapshot stores:

- Current and cumulative heap statistics
- Lifetime peak active bytes
- Peak active bytes observed since the previous snapshot
- Allocation-count and requested-byte deltas since the previous snapshot

The first snapshot measures totals from tracker initialization. The interval
peak begins at current active bytes after every snapshot, so decreases followed
by growth are captured without resetting the lifetime peak.

## Phase 7 Findings

A single report combines the retained allocation history with current
statistics, site summaries, outstanding allocations, and snapshot timeline.
Writing to a caller-provided stream keeps formatting reusable by the CLI and
future consumers. Invalid inputs, inconsistent tracker state, and stream errors
are surfaced through explicit return statuses.

## Phase 8 Findings

MemProf v1.0 provides a complete educational workflow across allocation
tracking, records, statistics, site analysis, potential leak detection,
snapshots, and consolidated reporting. The command-line interface provides
`demo`, `help`, and `version`; no arguments preserve the demo as the default.

The `make release` target builds the application, runs tests, checks version
and help modes, and executes the demo. This version uses explicit allocation
events rather than automatic process-wide `malloc`/`free` interception.
