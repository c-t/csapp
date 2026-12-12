# MemProf Development Notes

## Phase 0

Project initialized.

### Objectives

- Understand allocation lifecycle tracking
- Define allocation-record structure
- Identify heap-statistics requirements
- Establish leak-detection boundaries
- Plan snapshot and reporting behavior

### Questions

- How should addresses be represented for matching releases?
- What allocation-site format should public examples use?
- How should peak usage be updated?
- Which active allocations should be reported as potential leaks?
- How should snapshots preserve stable ordering?

### Data Model

At minimum, each allocation record needs:

- Address
- Size
- Allocation site
- Sequence number
- Active state

### Design Boundaries

Phase 0 does not provide:

- Real `malloc` and `free` interception
- Live process memory instrumentation
- Stack unwinding
- Symbol resolution
- Allocator fragmentation accounting

Later phases will use explicit profiling events suitable for deterministic tests.

### Future Ideas

- CSV export
- JSON reports
- Automatic wrapper macros
- Runtime dynamic-library interception
- Call-stack attribution
- Lifetime histograms
- Heap-usage timelines

## Phase 1 Completion Notes

### Accomplishments

- Added a dynamically growing active-address tracker.
- Added allocation and release event APIs.
- Added queries for active addresses and active allocation count.
- Added explicit statuses for invalid, duplicate, and untracked events.
- Added a demo that tracks real allocations and releases.
- Added assert-based lifecycle tests and `make test` / `make release` targets.

### Validation

Run:

```bash
make test
make release
```

### Design Boundary

The tracker records addresses only. Allocation sizes, sites, and historical
record retention are deferred to Phase 2 and later phases.

## Phase 2 Completion Notes

### Accomplishments

- Replaced the active-address list with retained allocation records.
- Added requested size, copied site label, sequence, and active state.
- Preserved released records and allowed later reuse of the same address.
- Added record-count and indexed record-access APIs.
- Updated the demo to show allocation metadata and record lifecycle.
- Extended tests for copied labels, address reuse, retained history, and growth.

### Validation

Run:

```bash
make test
make release
```

### Ownership

The tracker owns copied site strings. Returned record copies refer to those
strings, which remain valid until the tracker is destroyed. Callers must still
mark an allocation released before freeing its address.

## Phase 3 Completion Notes

### Accomplishments

- Added heap statistics for allocation/release counts and byte totals.
- Added active allocation count and active bytes.
- Added peak active-byte tracking.
- Added a statistics snapshot API and demo output.
- Rejected counter and byte-total overflow without partially recording events.
- Added tests for normal statistics transitions and overflow behavior.

### Validation

Run:

```bash
make test
make release
```

## Phase 4 Completion Notes

### Accomplishments

- Added first-seen-ordered allocation-site summaries.
- Aggregated per-site allocation counts and requested, active, and released bytes.
- Added indexed site-statistics access and largest-active-site lookup.
- Updated the demo to display per-site statistics.
- Added tests for site aggregation, ranking, label copying, and site-table growth.

### Validation

Run:

```bash
make test
make release
```

## Phase 5 Completion Notes

### Accomplishments

- Added outstanding-allocation count and byte summaries.
- Added indexed enumeration of active allocations in sequence order.
- Included address, size, site, and sequence in leak entries.
- Updated the demo to report potential leaks before its cleanup pass.
- Added tests for released, active, and zero-byte outstanding allocations.

### Validation

Run:

```bash
make test
make release
```

## Phase 6 Completion Notes

### Accomplishments

- Added persistent, indexed heap snapshots.
- Captured current and cumulative heap statistics per snapshot.
- Recorded allocation and requested-byte deltas between snapshots.
- Tracked both lifetime peak bytes and per-interval peak bytes.
- Updated the demo to show growth and cleanup across snapshots.
- Added tests for snapshot ordering, deltas, interval peaks, dynamic growth, and
  invalid inputs.

### Validation

Run:

```bash
make test
make release
```

## Phase 7 Completion Notes

### Accomplishments

- Added a reusable report writer targeting a caller-provided `FILE *`.
- Consolidated allocation records, heap metrics, site analysis, potential leaks,
  and snapshots into one report.
- Moved report formatting out of the demo and into `src/report.c`.
- Added explicit handling for output errors and inconsistent tracker state.
- Added report-content tests using a temporary stream.

### Validation

Run:

```bash
make test
make release
```

## Phase 8 Completion Notes

### Accomplishments

- Declared MemProf version `1.0`.
- Added `demo`, `help`, and `version` CLI modes while preserving the no-argument
  demo behavior.
- Updated `make release` to run tests, check version/help output, and execute
  the demo.
- Completed the v1.0 documentation and phase checklist.

### Validation

Run:

```bash
make test
make release
./build/memprof demo
```

### v1.0 Scope

MemProf analyzes explicit allocation and release events. It does not intercept
arbitrary process allocations, capture call stacks, or resolve source symbols.
