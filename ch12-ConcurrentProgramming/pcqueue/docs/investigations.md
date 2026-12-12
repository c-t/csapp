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

Condition variables can express `not_empty`, `not_full`, and a closed state.
Waiters must check predicates in loops while holding the mutex, and shutdown
must broadcast to wake blocked producers and consumers. This supports a
conventional `close` operation but requires careful predicate and wakeup
logic.

## Recommended baseline

Use the semaphore-and-mutex bounded-buffer model for the first implementation
because it maps directly to the classic producer-consumer synchronization
pattern. Keep queue operations blocking. For the demo, join all producers
before placing one stop item per consumer; consumers exit when they receive
their stop item. This keeps termination explicit without adding a separate
queue-close API to the initial core.

The concrete payload representation remains a Phase 1 decision. Integer work
item IDs are the simplest deterministic choice; a pointer payload is more
reusable but brings ownership and lifetime rules that are not central to the
first synchronization exercise.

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
   synchronized blocking operations.
3. **Phase 2 - Workload**: run multiple producers and consumers over unique
   work item IDs.
4. **Phase 3 - Lifecycle**: implement orderly worker termination, error
   handling, and safe synchronization cleanup.
5. **Phase 4 - Demonstration**: report requested, enqueued, and consumed work
   without claiming deterministic scheduling order.
6. **Phase 5 - Tests**: cover queue boundaries, blocking, wraparound, and
   concurrent item accounting.
7. **Phase 6 - pcqueue v1.0**: integrate documentation, tests, CLI, and release
   checks.

## Phase 0 findings

- The queue must be bounded so producer backpressure is observable.
- Mutual exclusion protects ring-buffer state; availability synchronization
  controls whether producers or consumers may proceed.
- Shutdown and object lifetime are part of correctness, not optional cleanup.
- Concurrency tests should verify exact item accounting without depending on
  thread scheduling order.
