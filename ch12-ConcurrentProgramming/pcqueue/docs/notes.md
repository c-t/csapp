# pcqueue Development Notes

## Phase 0

The project is scoped as a bounded, blocking FIFO for multiple producers and
consumers. The synchronization design uses a mutex and condition variables;
the initial investigation left the payload and shutdown protocol open for
later phases.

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
Each producer publishes a unique, disjoint range of IDs. A mutex-protected
`seen` array verifies exact once-only delivery after all workers join; the
queue is also checked empty.

### Validation

- The full test target passes with strict C11 warnings.
- The MPMC case delivers all 10,000 IDs exactly once and leaves the queue
  empty.

## Phase 3

Added `pcqueue_close`: it prevents new pushes, broadcasts to blocked
producers and consumers, and lets consumers drain queued items before
returning `ECANCELED` on an empty closed queue. The MPMC workload joins
producers before closing and consumers afterward; worker errors are preserved
in their contexts and checked after joining. A worker operation failure
closes the queue to wake peers. Added tests for idempotent close, draining,
and operations after close.

### Validation

- `make clean all test` passes with strict C11 warnings.
- The shutdown and MPMC tests pass under ThreadSanitizer.

## Phase 4

Added a runnable `build/pcqueue` demonstration with two producers, two
consumers, and a capacity-three queue. It reports workload stages, explains
the close-and-drain step, and summarizes requested, enqueued, consumed,
unique, and remaining item counts. `make` now builds the demo and static
library; `make run` launches the demo, while `make test` remains the
automated correctness suite.

### Validation

- `make clean all test` passes with strict C11 warnings.
- The demo reports all eight requested items enqueued and consumed exactly
  once, with an empty queue at completion.

## Phase 5

Added coordinated concurrency tests for empty-pop and full-push blocking,
normal wakeup after the queue predicate changes, and close waking blocked
producers and consumers. The tests use a worker-start handshake followed by a
bounded timed condition wait, rather than relying on sleep-only timing.

### Validation

- `make clean all test` passes with strict C11 warnings.
- The full test suite passes under ThreadSanitizer and AddressSanitizer/UBSan.

## Phase 6

Released pcqueue v1.0 with `demo`, `help`, and `version` CLI modes; running
without a command continues to launch the demo. Added `make release` to build
the static library and executable, run tests, check CLI modes and invalid
commands, then print version/help/demo output.

### Validation

- `make clean && make release` passes with strict C11 warnings.
- The version mode prints `pcqueue v1.0`; help, demo, and invalid-command
  checks behave as documented.

### Next phase

pcqueue v1.0 is complete.
