# pcqueue Design

## Objective

Demonstrate the bounded producer-consumer pattern with a circular FIFO,
multiple POSIX threads, and explicit synchronization.

## Planned architecture

```text
Producer threads
       |
       v
  bounded FIFO <--- empty-slot / available-item coordination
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

## Initial synchronization model

The recommended implementation uses POSIX counting semaphores for free slots
and available items, plus a mutex for ring-buffer state:

- `empty_slots` begins at queue capacity.
- `available_items` begins at zero.
- The mutex protects queue indices and slot access.

Operations reserve the relevant semaphore before accessing the ring and
update the opposite semaphore only after the operation is complete. Semaphore
wait interruption and initialization failure require explicit handling.

## Demo lifecycle

The demo starts a fixed number of producers and consumers. Producers finish
and are joined before the coordinator enqueues one stop item per consumer.
Each consumer exits on its stop item; the coordinator then joins all
consumers before destroying the queue's synchronization objects.

This initial design does not add a queue-wide close operation. The choice of
work-item representation and how to distinguish stop items will be finalized
before Phase 1 implementation.

## Validation

Tests will verify sequential FIFO behavior, wraparound, blocking at empty and
full boundaries, and exact concurrent delivery of unique work item IDs.
Concurrent tests must not assume a deterministic interleaving between
producers or consumers.

## Non-goals

- Lock-free operations or wait-free progress
- Fair scheduling or real-time guarantees
- Benchmarking one synchronization primitive against another
- Reusing this queue as an undocumented dependency of `threadpool`
