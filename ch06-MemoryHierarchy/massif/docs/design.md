# Massif Design

## Objective

Track explicit allocation and release events to maintain current and peak
requested heap usage, preserve snapshots, attribute usage to contexts, and
report a timeline through a deterministic CLI workload.

## Architecture

```text
Allocation Events
        |
        v
 Active Allocation Table
        |
        +--> Current Allocation Count
        |
        +--> Current Requested Bytes
        |
        +--> Peak Requested Bytes
        |
        +--> Snapshot History
                  |
                  +--> Context Summaries
                  |
                  +--> Timeline Report
```

## Phase 1 - Allocation Event Tracking

`massif_tracker_t` owns a dynamically growing array of active address/size
pairs. `massif_track_allocation` records an address after successful
allocation, while `massif_track_release` removes the record before the caller
frees that address.

The tracker rejects null addresses, duplicate active addresses, and releases
for addresses that are not active. It checks byte-count overflow before
changing state. Each successful allocation updates active count and current
bytes; peak bytes increase only when current usage exceeds the previous peak.

The tracker does not retain released allocation history or allocation-context
labels. Those are outside Phase 1 and the latter is introduced in Phase 3.
Callers must initialize the tracker before use and must not modify its fields
directly.

## Phase 2 - Snapshots and Peak Usage

Each snapshot stores a sequence number, active allocation count, current
requested bytes, lifetime peak bytes, and interval peak bytes. The tracker
retains snapshots in insertion order and returns copies by index.

The first interval begins at tracker initialization. When a snapshot is taken,
the interval peak is captured and then reset to current usage. Thus the
interval peak includes the heap level at the start of the interval, even if
usage only decreases afterward. Snapshot capacity and sequence arithmetic are
checked before state is committed.

## Phase 3 - Context Attribution

Each active allocation stores an index into a tracker-owned table of unique,
copied context labels. Matching labels are compared case-sensitively. The
table aggregates active allocation counts and requested bytes, and those
aggregates are updated together with global statistics on successful events.

Snapshot context summaries are appended to tracker-owned history. Each
snapshot records an offset and count into this history and includes only
contexts with active allocations, in first-seen order. Context labels remain
valid for the tracker lifetime, so older snapshots remain readable after
allocations are released or the context table grows.

## Phase 4 - Timeline and Report

`massif_write_report` writes a caller-readable summary of current usage,
lifetime peak, and each snapshot's current, interval-peak, lifetime-peak, and
context-attributed usage. The ASCII timeline scales each current-usage bar to
the overall lifetime peak. Context labels are escaped for report output, and a
run with no snapshots is represented explicitly.

Report generation validates snapshot totals against context summaries before
writing. Invalid tracker state and stream write/flush failures are returned as
explicit statuses; the function does not close the caller's stream.

## Phase 5 - Workloads and CLI

The deterministic demo uses real heap allocations in three named contexts and
captures six snapshots as the blocks are allocated and released. It finishes
with no active allocation and demonstrates a 5120-byte peak. The CLI runs this
profile by default or through the `demo` command; `help` and `version` print
the usage and release version. The workload requires an initialized tracker
with no active allocations or snapshots.

## Phase 6 - Massif v1.0

The v1.0 release integrates the public tracker API, report generation, demo
workload, CLI, documentation, tests, and Makefile release target. `MASSIF_VERSION`
is the single version constant used by the CLI. `make release` builds the
library and executable, runs the test suite, and exercises version, help, and
demo modes.

The release remains an explicit-event profiler: only allocations reported
through its API are included, and byte counts represent requested allocation
sizes rather than RSS or allocator overhead.
