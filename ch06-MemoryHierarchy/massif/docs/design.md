# Massif Design

## Objective

Track explicit allocation and release events to maintain current and peak
requested heap usage. Later phases will preserve snapshots, attribute usage to
contexts, and report a timeline.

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
