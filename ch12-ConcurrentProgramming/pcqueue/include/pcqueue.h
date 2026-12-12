#ifndef PCQUEUE_H
#define PCQUEUE_H

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <pthread.h>

#define PCQUEUE_VERSION "1.0"

typedef struct {
    int *items;
    size_t capacity;
    size_t head;
    size_t tail;
    size_t count;
    pthread_mutex_t mutex;
    pthread_cond_t not_full;
    pthread_cond_t not_empty;
    bool initialized;
    bool closed;
} pcqueue_t;

/*
 * Initialize an uninitialized queue with nonzero capacity.
 * Returns zero or an errno value.
 */
int pcqueue_init(pcqueue_t *queue, size_t capacity);

/*
 * Push and pop block while the queue is full or empty, respectively.
 * Push returns ECANCELED after close. Pop drains queued items, then returns
 * ECANCELED once a closed queue is empty.
 * The queue must remain initialized for the duration of each operation.
 * Do not reinitialize a live queue or destroy it while operations are active.
 */
int pcqueue_push(pcqueue_t *queue, int item);
int pcqueue_pop(pcqueue_t *queue, int *item_out);

/*
 * Close the queue and wake blocked operations. Repeated calls succeed.
 * New items cannot be pushed after close; queued items remain available.
 * Returns zero or an errno value.
 */
int pcqueue_close(pcqueue_t *queue);

/* Obtain a synchronized snapshot of the number of queued items. */
int pcqueue_size(pcqueue_t *queue, size_t *size_out);

/*
 * Destroy only after all callers and worker threads have stopped using queue.
 * Returns zero or an errno value; a queue must not be reused after failure.
 */
int pcqueue_destroy(pcqueue_t *queue);

#endif
