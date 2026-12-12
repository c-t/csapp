# MemProf Design

## Objective

Track allocation and release events and summarize heap usage, allocation sites,
peak usage, snapshots, and unreleased allocations.

## Architecture

```text
Allocation Events
        |
        v
Allocation Record Tracker
        |
        +--> Active Allocation Table
        |
        +--> Heap Statistics
        |
        +--> Allocation-Site Aggregation
        |
        +--> Snapshot Engine
        |
        +--> Leak and Summary Reports
```

## Planned Components

### Allocation Tracker

Responsibilities:

- Record allocations
- Match releases to addresses
- Mark records active or released
- Detect duplicate or invalid release events

### Allocation Records

Each record stores:

- Address
- Requested size
- Logical allocation site
- Sequence number
- Active state
- Release sequence

### Heap Statistics

Responsibilities:

- Count active allocations
- Count current active bytes
- Track peak active bytes
- Track total requested bytes
- Track total released allocations and bytes

### Allocation-Site Analysis

Responsibilities:

- Aggregate allocation count by site
- Aggregate active and released bytes
- Identify the largest active allocation site

### Leak Detection

Responsibilities:

- Find all allocations active at end of run
- Aggregate unreleased bytes
- Report allocation address and size

### Snapshots

Responsibilities:

- Capture active count and bytes
- Record peak usage
- Preserve stable sequence numbers
- Compare heap growth between snapshots

### Reporting

Responsibilities:

- Print allocation summaries
- Print top allocation sites
- Print snapshots
- Print leak diagnostics

## Planned Phases

Phase 1 - Allocation Tracking

Phase 2 - Allocation Records

Phase 3 - Heap Statistics

Phase 4 - Allocation-Site Analysis

Phase 5 - Leak Detection

Phase 6 - Snapshots and Peak Usage

Phase 7 - Reporting

Phase 8 - MemProf v1.0

## Phase 1 Implementation

`memprof_tracker_t` owns a dynamically growing list of currently tracked
addresses. `memprof_track_allocation` adds a new address, and
`memprof_track_release` removes a previously tracked address.

The tracker rejects null addresses, duplicate active addresses, and releases
for addresses it does not currently track. Tracking status is returned to the
caller instead of silently ignoring invalid events.

The tracker stores no allocation sizes or call-site metadata yet; those belong
to Phase 2. Callers remain responsible for performing the actual allocation
and deallocation. They must remove an address from the tracker before freeing
it, so no stale pointer remains in the active-address list.

## Phase 2 Implementation

The tracker now retains one record for each allocation event. A record stores a
numeric address snapshot, requested size, an owned copy of the allocation-site
label, a one-based sequence number, and whether the allocation is still active.
Release events mark the matching active record as released without discarding
its history. Reusing an address after release appends a new record.

Record access returns a copy of the record. Its site string is owned by the
tracker and remains valid until `memprof_tracker_destroy`. Active allocation
address queries match active records only. Phase 3 maintains the active count
incrementally in the heap statistics.

## Phase 3 Implementation

`memprof_heap_stats_t` maintains allocation and release counts, requested and
released byte totals, current active count and bytes, and peak active bytes.
Successful allocation and release events update the record and statistics
together. `memprof_get_heap_stats` returns a snapshot by value.

Allocation updates reject counter or byte-total overflow before appending a
record. Release updates validate the active-byte invariants before changing the
record state. Failed updates leave records and statistics unchanged.

## Phase 4 Implementation

The tracker keeps a first-seen-ordered table of allocation-site summaries.
Allocations and releases update the matching site's allocation count, active
count, requested bytes, active bytes, and released bytes alongside global heap
statistics. Each site summary borrows its label from the first allocation
record at that site; the tracker owns the label until destruction.

`memprof_get_site_stats` returns an indexed summary, and
`memprof_get_largest_active_site` returns the active site with the most bytes.
Ties retain first-seen order. A site with active zero-byte allocations is still
eligible; if no site has active allocations, the largest-site query returns
false.

## Phase 5 Implementation

`memprof_get_leak_summary` snapshots the active allocation count and bytes.
`memprof_get_leak_record` enumerates active records in allocation-sequence
order, allowing callers to inspect each outstanding address, size, and site.
The tracker treats these as potential leaks; ownership intent is outside the
event data it receives. The demo reports the snapshot before explicitly
cleaning up its sample allocations.

## Phase 6 Implementation

`memprof_take_snapshot` appends a copy of the current heap statistics. Each
snapshot also records allocation and requested-byte deltas since the previous
snapshot, the lifetime peak, and the interval peak. The first interval begins at
tracker initialization; after taking a snapshot, the next interval starts at
the current active-byte count. Indexed access preserves snapshot history.

## Phase 7 Implementation

`memprof_write_report` writes a consolidated report to a caller-owned `FILE *`.
It includes allocation records, global heap statistics, per-site summaries,
potential leaks, and snapshot history. Output failures and inconsistent tracker
data are returned as explicit statuses; the function does not silently omit a
failed section.

## Phase 8 - MemProf v1.0

The v1.0 CLI supports `demo`, `help`, and `version`; invoking it without a mode
preserves the original demo behavior. The release target builds the app, runs
tests, validates help/version commands, and executes the demo.
