# pcqueue Development Notes

## Phase 0

The project is scoped as a bounded, blocking FIFO for multiple producers and
consumers. The synchronization design uses a mutex and condition variables;
the payload representation and stop-item encoding remain open for Phase 1.

### Decisions and constraints

- Correctness takes priority over throughput measurements.
- Tests will assert exact item accounting, not scheduler-dependent output
  order.
- Workers must be joined before queue synchronization objects are destroyed.
- The initial tool is lock-based; lock-free algorithms belong to `lfqueue`.

## Phase 1

Implemented the queue core with integer items, a dynamically allocated
circular buffer, a mutex, and `not_empty`/`not_full` condition variables.
Waiters recheck queue predicates after wakeups, and initialization unwinds
previously initialized resources on failure.

### Validation

- `make clean all test` passes with strict C11 warnings and `-pthread`.
- Tests cover zero-capacity rejection, FIFO order, wraparound,
  oversized-capacity rejection, single-slot capacity, size queries, invalid
  arguments, and concurrent ordered delivery between one producer and one
  consumer.

## Phase 2

Added a four-producer/four-consumer workload over a capacity-seven queue.
Each producer publishes a unique, disjoint range of IDs, and each consumer
removes a fixed quota. A mutex-protected `seen` array verifies exact
once-only delivery after all workers join; the queue is also checked empty.
This keeps lifecycle handling bounded without introducing close semantics
before Phase 3.

### Validation

- The full test target passes with strict C11 warnings.
- The MPMC case delivers all 10,000 IDs exactly once and leaves the queue
  empty.

### Next phase

Implement orderly shutdown and explicit error handling for worker lifecycle.
