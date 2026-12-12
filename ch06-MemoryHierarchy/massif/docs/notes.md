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
