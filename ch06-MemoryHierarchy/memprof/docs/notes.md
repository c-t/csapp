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
