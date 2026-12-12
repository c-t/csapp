#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <stdint.h>

#include "../include/pcqueue.h"

enum { ITEM_COUNT = 10000 };

typedef struct {
    pcqueue_t *queue;
} worker_context_t;

static void *produce_sequence(void *argument)
{
    worker_context_t *context = argument;
    int item;

    for (item = 0; item < ITEM_COUNT; ++item) {
        assert(pcqueue_push(context->queue, item) == 0);
    }
    return NULL;
}

static void *consume_sequence(void *argument)
{
    worker_context_t *context = argument;
    int expected;

    for (expected = 0; expected < ITEM_COUNT; ++expected) {
        int item;

        assert(pcqueue_pop(context->queue, &item) == 0);
        assert(item == expected);
    }
    return NULL;
}

static void test_fifo_and_wraparound(void)
{
    pcqueue_t queue;
    size_t size;
    int item;

    assert(pcqueue_init(&queue, 3) == 0);
    assert(pcqueue_size(&queue, &size) == 0);
    assert(size == 0);

    assert(pcqueue_push(&queue, 10) == 0);
    assert(pcqueue_push(&queue, 20) == 0);
    assert(pcqueue_push(&queue, 30) == 0);
    assert(pcqueue_size(&queue, &size) == 0);
    assert(size == 3);

    assert(pcqueue_pop(&queue, &item) == 0);
    assert(item == 10);
    assert(pcqueue_push(&queue, 40) == 0);

    assert(pcqueue_pop(&queue, &item) == 0);
    assert(item == 20);
    assert(pcqueue_pop(&queue, &item) == 0);
    assert(item == 30);
    assert(pcqueue_pop(&queue, &item) == 0);
    assert(item == 40);
    assert(pcqueue_size(&queue, &size) == 0);
    assert(size == 0);
    assert(pcqueue_destroy(&queue) == 0);
}

static void test_single_producer_consumer(void)
{
    pcqueue_t queue;
    worker_context_t context = {&queue};
    pthread_t producer;
    pthread_t consumer;
    size_t size;

    assert(pcqueue_init(&queue, 1) == 0);
    assert(pthread_create(&producer, NULL, produce_sequence, &context) == 0);
    assert(pthread_create(&consumer, NULL, consume_sequence, &context) == 0);
    assert(pthread_join(producer, NULL) == 0);
    assert(pthread_join(consumer, NULL) == 0);
    assert(pcqueue_size(&queue, &size) == 0);
    assert(size == 0);
    assert(pcqueue_destroy(&queue) == 0);
}

static void test_single_slot_capacity(void)
{
    pcqueue_t queue;
    int item;

    assert(pcqueue_init(&queue, 1) == 0);
    assert(pcqueue_push(&queue, -7) == 0);
    assert(pcqueue_pop(&queue, &item) == 0);
    assert(item == -7);
    assert(pcqueue_destroy(&queue) == 0);
}

static void test_invalid_arguments(void)
{
    pcqueue_t queue;
    size_t size;
    int item;

    assert(pcqueue_init(NULL, 1) == EINVAL);
    assert(pcqueue_init(&queue, 0) == EINVAL);
    assert(pcqueue_init(&queue, SIZE_MAX) == EOVERFLOW);

    assert(pcqueue_init(&queue, 2) == 0);
    assert(pcqueue_push(NULL, 1) == EINVAL);
    assert(pcqueue_pop(NULL, &item) == EINVAL);
    assert(pcqueue_pop(&queue, NULL) == EINVAL);
    assert(pcqueue_size(NULL, &size) == EINVAL);
    assert(pcqueue_size(&queue, NULL) == EINVAL);
    assert(pcqueue_destroy(NULL) == EINVAL);
    assert(pcqueue_destroy(&queue) == 0);
    assert(pcqueue_destroy(&queue) == EINVAL);
}

int main(void)
{
    test_fifo_and_wraparound();
    test_single_producer_consumer();
    test_single_slot_capacity();
    test_invalid_arguments();
    return 0;
}
