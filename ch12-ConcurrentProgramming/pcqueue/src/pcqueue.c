#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "../include/pcqueue.h"

static int unlock_preserving_error(pthread_mutex_t *mutex, int operation_error)
{
    int unlock_error = pthread_mutex_unlock(mutex);

    return unlock_error == 0 ? operation_error : unlock_error;
}

int pcqueue_init(pcqueue_t *queue, size_t capacity)
{
    int error;

    if (queue == NULL || capacity == 0) {
        return EINVAL;
    }
    if (capacity > SIZE_MAX / sizeof(*queue->items)) {
        return EOVERFLOW;
    }

    memset(queue, 0, sizeof(*queue));
    queue->items = calloc(capacity, sizeof(*queue->items));
    if (queue->items == NULL) {
        return ENOMEM;
    }

    error = pthread_mutex_init(&queue->mutex, NULL);
    if (error != 0) {
        free(queue->items);
        memset(queue, 0, sizeof(*queue));
        return error;
    }

    error = pthread_cond_init(&queue->not_empty, NULL);
    if (error != 0) {
        (void)pthread_mutex_destroy(&queue->mutex);
        free(queue->items);
        memset(queue, 0, sizeof(*queue));
        return error;
    }

    error = pthread_cond_init(&queue->not_full, NULL);
    if (error != 0) {
        (void)pthread_cond_destroy(&queue->not_empty);
        (void)pthread_mutex_destroy(&queue->mutex);
        free(queue->items);
        memset(queue, 0, sizeof(*queue));
        return error;
    }

    queue->capacity = capacity;
    queue->initialized = true;
    return 0;
}

int pcqueue_push(pcqueue_t *queue, int item)
{
    int error;
    int signal_error;
    int unlock_error;
    size_t previous_tail;

    if (queue == NULL || !queue->initialized) {
        return EINVAL;
    }

    error = pthread_mutex_lock(&queue->mutex);
    if (error != 0) {
        return error;
    }

    while (queue->count == queue->capacity && !queue->closed) {
        error = pthread_cond_wait(&queue->not_full, &queue->mutex);
        if (error != 0) {
            return unlock_preserving_error(&queue->mutex, error);
        }
    }

    if (queue->closed) {
        return unlock_preserving_error(&queue->mutex, ECANCELED);
    }

    previous_tail = queue->tail;
    queue->items[queue->tail] = item;
    queue->tail = (queue->tail + 1) % queue->capacity;
    ++queue->count;

    signal_error = pthread_cond_signal(&queue->not_empty);
    if (signal_error != 0) {
        queue->tail = previous_tail;
        --queue->count;
    }
    unlock_error = pthread_mutex_unlock(&queue->mutex);
    if (signal_error != 0) {
        return signal_error;
    }
    return unlock_error;
}

int pcqueue_pop(pcqueue_t *queue, int *item_out)
{
    int error;
    int signal_error;
    int unlock_error;
    size_t previous_head;
    int item;

    if (queue == NULL || !queue->initialized || item_out == NULL) {
        return EINVAL;
    }

    error = pthread_mutex_lock(&queue->mutex);
    if (error != 0) {
        return error;
    }

    while (queue->count == 0 && !queue->closed) {
        error = pthread_cond_wait(&queue->not_empty, &queue->mutex);
        if (error != 0) {
            return unlock_preserving_error(&queue->mutex, error);
        }
    }

    if (queue->count == 0) {
        return unlock_preserving_error(&queue->mutex, ECANCELED);
    }

    previous_head = queue->head;
    item = queue->items[queue->head];
    queue->head = (queue->head + 1) % queue->capacity;
    --queue->count;

    signal_error = pthread_cond_signal(&queue->not_full);
    if (signal_error != 0) {
        queue->head = previous_head;
        ++queue->count;
    } else {
        *item_out = item;
    }
    unlock_error = pthread_mutex_unlock(&queue->mutex);
    if (signal_error != 0) {
        return signal_error;
    }
    return unlock_error;
}

int pcqueue_close(pcqueue_t *queue)
{
    int error;
    int not_empty_error;
    int not_full_error;
    int unlock_error;

    if (queue == NULL || !queue->initialized) {
        return EINVAL;
    }

    error = pthread_mutex_lock(&queue->mutex);
    if (error != 0) {
        return error;
    }

    queue->closed = true;
    not_empty_error = pthread_cond_broadcast(&queue->not_empty);
    not_full_error = pthread_cond_broadcast(&queue->not_full);
    unlock_error = pthread_mutex_unlock(&queue->mutex);

    if (not_empty_error != 0) {
        return not_empty_error;
    }
    if (not_full_error != 0) {
        return not_full_error;
    }
    return unlock_error;
}

int pcqueue_size(pcqueue_t *queue, size_t *size_out)
{
    int error;

    if (queue == NULL || !queue->initialized || size_out == NULL) {
        return EINVAL;
    }

    error = pthread_mutex_lock(&queue->mutex);
    if (error != 0) {
        return error;
    }
    *size_out = queue->count;
    return pthread_mutex_unlock(&queue->mutex);
}

int pcqueue_destroy(pcqueue_t *queue)
{
    int error;

    if (queue == NULL || !queue->initialized) {
        return EINVAL;
    }

    error = pthread_cond_destroy(&queue->not_full);
    if (error != 0) {
        return error;
    }
    error = pthread_cond_destroy(&queue->not_empty);
    if (error != 0) {
        return error;
    }
    error = pthread_mutex_destroy(&queue->mutex);
    if (error != 0) {
        return error;
    }

    free(queue->items);
    memset(queue, 0, sizeof(*queue));
    return 0;
}
