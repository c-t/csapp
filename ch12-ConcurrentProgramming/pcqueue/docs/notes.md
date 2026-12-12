# pcqueue Development Notes

## Phase 0

The project is scoped as a bounded, blocking FIFO for multiple producers and
consumers. The proposed baseline follows the semaphore-and-mutex bounded
buffer pattern; the payload representation and stop-item encoding remain
open for Phase 1.

### Decisions and constraints

- Correctness takes priority over throughput measurements.
- Tests will assert exact item accounting, not scheduler-dependent output
  order.
- Workers must be joined before queue synchronization objects are destroyed.
- The initial tool is lock-based; lock-free algorithms belong to `lfqueue`.

### Next phase

Implement and test the queue core, including capacity validation, FIFO
wraparound, blocking operations, partial-initialization cleanup, and
interrupted semaphore waits.
