# pcqueue Design

## Objective

Demonstrate the bounded producer-consumer pattern with a circular FIFO,
multiple POSIX threads, and explicit synchronization.

## Planned architecture

```text
Producer threads
       |
       v
  bounded FIFO <--- not-full / not-empty condition variables
       |
       v
Consumer threads
       |
       v
exactly-once work-item accounting
```

The queue core owns a fixed-capacity item array, head and tail indices, and
the synchronization state. Queue state is protected while producers publish
items and consumers remove them. A full queue blocks producers; an empty
queue blocks consumers.

## Synchronization model

The implementation uses a mutex for ring-buffer state and condition variables
for the full and empty predicates:

- `not_full` is signaled after an item is removed.
- `not_empty` is signaled after an item is inserted.
- The mutex protects queue indices, slots, and occupancy.

Producers wait in a loop while the queue is full; consumers wait in a loop
while it is empty. The loops recheck the predicates after every wakeup,
including spurious wakeups.

## Phase 1 queue core

`pcqueue_t` stores integer items in a dynamically allocated, fixed-capacity
ring. `pcqueue_push` waits while the queue is full, writes the item while
holding the mutex, advances the tail, and signals `not_empty`.
`pcqueue_pop` waits while the queue is empty, removes the item while holding
the mutex, and signals `not_full`. Condition-variable waits atomically
release and reacquire the mutex.

`pcqueue_size` reads occupancy under the same mutex. Initialization rejects
zero capacity and values whose allocation size would overflow, and unwinds
resources if a later initialization step fails.

The caller must stop and join all users before destroying the queue. The
current core has no close operation; stop-item representation and the
producer/consumer shutdown protocol remain for a later phase.

## Validation

The Phase 1 tests verify initialization errors, sequential FIFO behavior,
wraparound, single-slot capacity, size reporting, invalid API arguments, and
ordered delivery between one producer and one consumer. Later tests will
cover exact multi-worker delivery without assuming a deterministic thread
interleaving.

## Non-goals

- Lock-free operations or wait-free progress
- Fair scheduling or real-time guarantees
- Benchmarking one synchronization primitive against another
- Reusing this queue as an undocumented dependency of `threadpool`
