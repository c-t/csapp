# pcqueue Phase 0 Investigation

## Problem

The producer-consumer problem coordinates threads that generate and process
work through a finite buffer. A producer must wait when the buffer is full,
and a consumer must wait when it is empty. Incorrect synchronization can
cause lost items, duplicate processing, data races, deadlocks, or access to
destroyed synchronization objects.

## Learning goals

- Express a bounded FIFO as a circular buffer
- Coordinate multiple producers and consumers
- Understand mutual exclusion separately from availability/counting
- Handle blocking, wakeups, interruption, shutdown, and cleanup
- Test concurrent correctness without assuming a deterministic thread order

## Synchronization choices

### Counting semaphores and a mutex

Maintain an `empty_slots` semaphore initialized to capacity, an
`available_items` semaphore initialized to zero, and a mutex protecting the
ring-buffer indices and slots. A producer reserves an empty slot before
inserting and then posts an available item; a consumer reserves an available
item before removing and then posts an empty slot. This follows the classic
bounded-buffer pattern and makes the capacity and item-count invariants
visible.

The implementation must handle interrupted semaphore waits and partial
initialization. Synchronization objects must not be destroyed while workers
may still be using them.

### Mutex and condition variables

Condition variables express the `not_empty` and `not_full` predicates while a
mutex protects the queue state. Waiters check predicates in loops while
holding the mutex. Closing sets a closed state and broadcasts to wake blocked
producers and consumers; this requires explicit predicate and wakeup logic.

## Recommended baseline

Use the mutex-and-condition-variable model for the queue core. It lets
producers and consumers wait directly on queue predicates and avoids
maintaining separate semaphore permit counts alongside occupancy. Keep queue
operations blocking. Join all producers before closing; consumers then drain
queued items and exit once the closed queue is empty.

Phase 1 uses integer items. This keeps copying and ownership simple while the
queue invariants are being established. A generic pointer payload could be
more reusable, but it would add ownership and lifetime rules that are not
central to the first synchronization exercise.

## Correctness invariants

- Capacity is nonzero and queue occupancy always remains between zero and
  capacity.
- Head and tail advance modulo capacity only while protected by the queue
  mutex.
- A producer publishes a slot only after writing its item.
- A consumer releases a slot only after reading its item.
- Every successfully enqueued work item is consumed exactly once.
- Queue synchronization is destroyed only after all worker threads have
  joined.
- Initialization and operation failures are reported; failed operations must
  not silently corrupt occupancy or indices.

## Test strategy

- Exercise sequential FIFO order and circular wraparound.
- Exercise full and empty blocking with thread coordination rather than
  timing-only sleeps.
- Run several producers and consumers with unique item IDs; verify every
  expected ID is observed exactly once and all worker threads terminate.
- Avoid asserting a global order between concurrent producers; only each
  individual queue operation and the final item accounting are deterministic.
- Run the correctness suite under a race detector when the host toolchain
  supports it; sanitizer availability is a validation aid, not a runtime
  dependency.

## Boundaries

- POSIX threads on the repository's Linux development target
- A bounded, lock-based queue; no lock-free algorithm
- No fairness or real-time scheduling guarantee
- No benchmark claims until the workload and measurement method are defined
- The later `threadpool` and `lfqueue` tools remain separate projects

## Roadmap

1. **Phase 0 - Investigation**: record the model, synchronization choices,
   invariants, scope, and tests.
2. **Phase 1 - Queue core**: implement the bounded circular queue and its
   synchronized blocking operations. Complete.
3. **Phase 2 - Workload**: run multiple producers and consumers over unique
   work item IDs. Complete with four producers, four consumers, and exact
   once-only accounting.
4. **Phase 3 - Lifecycle**: implement orderly worker termination, error
   handling, and safe synchronization cleanup. Complete with queue close,
   drain, and worker error reporting.
5. **Phase 4 - Demonstration**: report requested, enqueued, and consumed work
   without claiming deterministic scheduling order. Complete with the
   runnable `pcqueue` demo.
6. **Phase 5 - Tests**: cover queue boundaries, blocking, wraparound, and
   concurrent item accounting. Complete with full/empty blocking and close
   wakeup tests.
7. **Phase 6 - pcqueue v1.0**: integrate documentation, tests, CLI, and release
   checks. Complete with the version/help/demo CLI and `make release`.

## Phase 0 findings

- The queue must be bounded so producer backpressure is observable.
- Mutual exclusion protects ring-buffer state; availability synchronization
  controls whether producers or consumers may proceed.
- Shutdown and object lifetime are part of correctness, not optional cleanup.
- Concurrency tests should verify exact item accounting without depending on
  thread scheduling order.

## Phase 1 findings

- The core stores integer items in a fixed-capacity circular buffer.
- Condition variables coordinate full and empty predicates; a mutex protects
  the buffer, its indices, and occupancy.
- Zero and unrepresentable capacities are rejected before resources are
  allocated.
- Condition-variable waits recheck their predicates after every wakeup;
  synchronization errors are surfaced as POSIX error numbers.
- The Phase 1 tests cover FIFO order, wraparound, a capacity-one queue,
  synchronized size queries, invalid arguments, and ordered delivery between
  one producer and one consumer.
- The Phase 2 workload verifies unique item delivery across four producers
  and four consumers.
- The Phase 3 close protocol rejects new pushes, drains existing items, and
  wakes consumers so they can terminate; callers still join workers before
  destroying the queue.
- The Phase 4 executable presents a small 2-producer/2-consumer run and
  reports exact item accounting without implying a fixed event order.
- Phase 5 verifies blocked operations resume after the matching state change
  and that close wakes blocked producers and consumers.
- Phase 6 publishes version `1.0`, retains the no-argument demo, and checks
  CLI modes, tests, and output through the release target.
