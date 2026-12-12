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
close operation wakes blocked workers, but the caller remains responsible for
joining them before destruction.

## Phase 2 workload

The workload starts four producers and four consumers over a capacity-seven
queue. Producers own disjoint contiguous ID ranges.
Consumers update a shared `seen` array under a separate mutex. After joining
all workers, the test verifies every expected ID was observed once and the
queue is empty. The test makes no assertion about inter-thread ordering.

## Phase 3 shutdown

`pcqueue_close` marks the queue closed and broadcasts both condition
variables. New pushes return `ECANCELED`; consumers can drain queued items,
then receive `ECANCELED` once the closed queue is empty. Repeated close calls
are harmless. The workload joins producers before closing, then joins
consumers after they have drained the queue. On a worker operation error, the
worker closes the queue so blocked peers can exit; errors are stored in
per-thread contexts and checked after joining.

Closing does not replace joining workers. The caller must stop and join every
queue user before destroying the synchronization objects.

## Phase 4 demonstration

The `pcqueue` executable runs two producers and two consumers against a
capacity-three queue, moving eight uniquely numbered items. It reports the
workload stages and then prints requested/enqueued/consumed totals, unique-item
count, and remaining queue size. The output notes that scheduling can change
event order while the final accounting remains deterministic.

## Phase 6 release

Version `1.0` is exposed through `PCQUEUE_VERSION`. The CLI accepts `demo`,
`help`, and `version`; no arguments still run the demo. `make release` builds
the static library and executable, runs the test suite, checks CLI behavior
including invalid commands, and displays the version/help/demo output.

## Validation

The tests verify initialization errors, sequential FIFO behavior, wraparound,
single-slot capacity, size reporting, invalid API arguments, and ordered
delivery between one producer and one consumer. The MPMC workload checks
exact-once item delivery without assuming a deterministic thread
interleaving. Blocking tests confirm that empty pops and full pushes wait for
their predicates, and that close wakes both kinds of waiters. Start handshakes
and bounded condition-variable waits avoid sleep-only synchronization.

## Non-goals

- Lock-free operations or wait-free progress
- Fair scheduling or real-time guarantees
- Benchmarking one synchronization primitive against another
- Reusing this queue as an undocumented dependency of `threadpool`
