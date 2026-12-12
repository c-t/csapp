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
