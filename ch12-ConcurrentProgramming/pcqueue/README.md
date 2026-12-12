# pcqueue

pcqueue will demonstrate the bounded-buffer producer-consumer problem using
POSIX threads. Producers publish work items to a finite FIFO queue; consumers
remove and process them. The implementation is planned as a learning tool,
not a general-purpose queue library.

## Progress

- [x] Phase 0 - Investigation and design boundaries
- [x] Phase 1 - Bounded queue core
- [x] Phase 2 - Concurrent producer-consumer workload
- [x] Phase 3 - Shutdown and error handling
- [x] Phase 4 - Reporting and demonstration
- [x] Phase 5 - Concurrency tests
- [ ] Phase 6 - pcqueue v1.0

## Phase 0 - Investigation

The central correctness requirements are bounded capacity, FIFO order, and
safe coordination when a producer reaches a full queue or a consumer reaches
an empty queue. The investigation compares synchronization choices and
defines the API, lifecycle, test strategy, and limitations before code is
introduced.

See [the investigation](docs/investigations.md), [design](docs/design.md), and
[phase notes](docs/notes.md).

## Phase 1 - Bounded queue core

The queue is a fixed-capacity circular FIFO of integer items. It uses
`not_full` and `not_empty` condition variables to block producers and
consumers at the capacity boundaries, with a mutex protecting indices, slots,
and occupancy. Waits recheck their predicates while holding the mutex.
`pcqueue_size` returns a synchronized size snapshot. Public operations return
zero on success or a POSIX error number.

The Phase 1 tests cover initialization validation, FIFO order, wraparound,
single-slot capacity, queue-size reporting, invalid API arguments, and
single-producer/single-consumer delivery over a capacity-one queue.

## Phase 2 - Concurrent workload

The test workload runs four producers and four consumers against a
capacity-seven queue. Each producer publishes a disjoint range of item IDs.
Consumers record item IDs under a separate mutex. After all workers join, the
test verifies that every ID appeared exactly once and that the queue is
empty. Phase 3 adds close-driven consumer termination.

## Phase 3 - Shutdown and error handling

`pcqueue_close` prevents new pushes, wakes blocked producers and consumers,
and allows consumers to drain items already queued. Pushes after close and
pops after the closed queue becomes empty return `ECANCELED`. Close is
idempotent. The MPMC workload now joins all producers, closes the queue, and
lets consumers exit when it is closed and drained. Worker errors are recorded
and checked after joins; an operation failure closes the queue to release
other blocked workers.

Callers must still stop and join every thread using the queue before
`pcqueue_destroy`; destroy does not implicitly close or join workers.

## Phase 4 - Runnable demonstration

The `pcqueue` executable runs two producers and two consumers with a
capacity-three queue. It prints each item as it is enqueued and processed,
announces queue closure, and summarizes requested, enqueued, consumed, unique,
and remaining items. Thread scheduling can change event order; the final
accounting is checked before reporting success.

Run `./build/pcqueue` after building, or use `make run`.

## Phase 5 - Concurrency tests

The test suite now checks that a pop on an empty queue and a push on a full
queue remain blocked until the opposite operation makes progress. It also
checks that closing the queue wakes blocked consumers and producers with the
documented result. Worker-start handshakes and bounded condition-variable
waits are used instead of sleep-only timing checks. The multi-producer and
multi-consumer test continues to verify exact once-only delivery.

## Planned scope

- A fixed-capacity circular FIFO
- Multiple producers and consumers
- Blocking push and pop operations
- Explicit shutdown and cleanup after worker threads stop
- Deterministic work-item accounting and tests for loss or duplication

The initial design is lock-based and intended to expose the synchronization
invariants. It will not be lock-free; that topic is reserved for the later
`lfqueue` project.

## Build and test

From this directory:

```bash
make
./build/pcqueue
```

`make` builds both `build/libpcqueue.a` and the runnable `build/pcqueue`.
The automated checks are separate:

```bash
make test
```

`make test` runs the sequential, single-producer/single-consumer,
multi-producer/multi-consumer, blocking, and shutdown checks.
Use `make clean` to remove generated files.
