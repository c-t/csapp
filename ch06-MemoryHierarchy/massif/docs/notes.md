# Massif Development Notes

## Phase 1

Implemented explicit allocation event tracking with an active address/size
table and current/peak requested-byte statistics. Releases remove entries
before callers free the corresponding memory. Rejected events leave the
tracker unchanged.

### Validation

- `make test` builds with strict C11 warnings and checks allocation/release
  lifecycle, duplicate and unknown events, address reuse, zero-byte events,
  table growth, overflow, and invalid arguments.

## Phase 2

Added retained snapshots with sequence numbers, current usage, lifetime peak,
and interval peak. Taking a snapshot starts the following interval at the
current heap level; this preserves an accurate interval maximum when usage
declines after capture.

### Validation

- Tests cover empty and populated snapshots, unchanged historical snapshots,
  interval reset, lifetime peak retention, invalid queries, and snapshot
  history growth.

## Phase 3

Allocation events accept copied context labels. Live counts and bytes are
aggregated per label, and snapshots retain summaries for only currently active
contexts in first-seen order.

### Validation

- Tests cover aggregation of multiple allocations under one label, distinct
  labels, copied label ownership, omission of inactive contexts, stable
  historical summaries, and context/snapshot storage growth.

## Phase 4

Added a caller-stream report with current/lifetime totals, a scaled ASCII
timeline, snapshot peak details, and context summaries. Context labels are
escaped in output; missing snapshots and I/O failures are handled explicitly.

### Validation

- Tests check empty and populated reports, context-label escaping, null
  arguments, and write failures when `/dev/full` is available.

## Phase 5

Added a repeatable profile built from three real heap allocations, six
snapshots, and explicit release events. The CLI runs the profile by default or
with `demo`, and provides a `help` mode.

### Validation

- Tests assert the complete snapshot/context profile, final zero live usage,
  the 5120-byte peak, CLI help/demo execution, and invalid-command rejection.

## Phase 6

Released Massif v1.0 with a public `MASSIF_VERSION` constant, a `version` CLI
mode, and a `release` Makefile target. The CLI retains the no-argument demo
behavior and supports the explicit `demo` and `help` modes.

### Validation

- `make release` builds the static library and CLI, runs tracker and workload
  tests, checks CLI modes, and prints version/help/demo output.
- A clean release run reports `Massif v1.0`; the deterministic demo retains its
  six snapshots, 5120-byte peak, and zero active bytes at completion.
