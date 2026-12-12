#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <stdint.h>

#include "../include/pcqueue.h"

enum { ITEM_COUNT = 10000 };
enum {
    PRODUCER_COUNT = 4,
    CONSUMER_COUNT = 4,
    ITEMS_PER_PRODUCER = ITEM_COUNT / PRODUCER_COUNT,
    ITEMS_PER_CONSUMER = ITEM_COUNT / CONSUMER_COUNT,
    MPMC_QUEUE_CAPACITY = 7
};

typedef struct {
    pcqueue_t *queue;
} worker_context_t;

typedef struct {
    pcqueue_t *queue;
    size_t first_item;
    size_t item_count;
} producer_context_t;

typedef struct {
    pcqueue_t *queue;
    unsigned char *seen;
    size_t item_count;
    size_t items_to_consume;
    pthread_mutex_t *seen_mutex;
} consumer_context_t;

_Static_assert(ITEM_COUNT % PRODUCER_COUNT == 0,
               "items must divide evenly among producers");
_Static_assert(ITEM_COUNT % CONSUMER_COUNT == 0,
               "items must divide evenly among consumers");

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

static void *produce_unique_items(void *argument)
{
    producer_context_t *context = argument;
    size_t offset;

    for (offset = 0; offset < context->item_count; ++offset) {
        int item = (int)(context->first_item + offset);

        assert(pcqueue_push(context->queue, item) == 0);
    }
    return NULL;
}

static void *consume_and_record_items(void *argument)
{
    consumer_context_t *context = argument;
    size_t index;

    for (index = 0; index < context->items_to_consume; ++index) {
        int item;

        assert(pcqueue_pop(context->queue, &item) == 0);
        assert(item >= 0);
        assert((size_t)item < context->item_count);
        assert(pthread_mutex_lock(context->seen_mutex) == 0);
        assert(context->seen[item] == 0);
        context->seen[item] = 1;
        assert(pthread_mutex_unlock(context->seen_mutex) == 0);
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

static void test_multiple_producers_and_consumers(void)
{
    pcqueue_t queue;
    pthread_t producers[PRODUCER_COUNT];
    pthread_t consumers[CONSUMER_COUNT];
    producer_context_t producer_contexts[PRODUCER_COUNT];
    consumer_context_t consumer_contexts[CONSUMER_COUNT];
    unsigned char seen[ITEM_COUNT] = {0};
    pthread_mutex_t seen_mutex;
    size_t size;
    size_t index;

    assert(pcqueue_init(&queue, MPMC_QUEUE_CAPACITY) == 0);
    assert(pthread_mutex_init(&seen_mutex, NULL) == 0);

    for (index = 0; index < CONSUMER_COUNT; ++index) {
        consumer_contexts[index].queue = &queue;
        consumer_contexts[index].seen = seen;
        consumer_contexts[index].item_count = ITEM_COUNT;
        consumer_contexts[index].items_to_consume = ITEMS_PER_CONSUMER;
        consumer_contexts[index].seen_mutex = &seen_mutex;
        assert(pthread_create(&consumers[index], NULL, consume_and_record_items,
                              &consumer_contexts[index]) == 0);
    }

    for (index = 0; index < PRODUCER_COUNT; ++index) {
        producer_contexts[index].queue = &queue;
        producer_contexts[index].first_item = index * ITEMS_PER_PRODUCER;
        producer_contexts[index].item_count = ITEMS_PER_PRODUCER;
        assert(pthread_create(&producers[index], NULL, produce_unique_items,
                              &producer_contexts[index]) == 0);
    }

    for (index = 0; index < PRODUCER_COUNT; ++index) {
        assert(pthread_join(producers[index], NULL) == 0);
    }
    for (index = 0; index < CONSUMER_COUNT; ++index) {
        assert(pthread_join(consumers[index], NULL) == 0);
    }

    for (index = 0; index < ITEM_COUNT; ++index) {
        assert(seen[index] == 1);
    }
    assert(pcqueue_size(&queue, &size) == 0);
    assert(size == 0);
    assert(pthread_mutex_destroy(&seen_mutex) == 0);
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
    test_multiple_producers_and_consumers();
    test_single_slot_capacity();
    test_invalid_arguments();
    return 0;
}
