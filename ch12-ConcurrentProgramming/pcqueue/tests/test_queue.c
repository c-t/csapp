#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

#include "../include/pcqueue.h"

enum { ITEM_COUNT = 10000 };
enum {
    PRODUCER_COUNT = 4,
    CONSUMER_COUNT = 4,
    ITEMS_PER_PRODUCER = ITEM_COUNT / PRODUCER_COUNT,
    MPMC_QUEUE_CAPACITY = 7
};

typedef struct {
    pcqueue_t *queue;
} worker_context_t;

typedef enum {
    BLOCKING_PUSH,
    BLOCKING_POP
} blocking_operation_t;

typedef struct {
    pcqueue_t *queue;
    pthread_mutex_t state_mutex;
    pthread_cond_t state_changed;
    blocking_operation_t operation;
    int input_item;
    int output_item;
    int result;
    bool started;
    bool completed;
} blocking_context_t;

typedef struct {
    pcqueue_t *queue;
    size_t first_item;
    size_t item_count;
    int error;
    int close_error;
} producer_context_t;

typedef struct {
    pcqueue_t *queue;
    unsigned char *seen;
    size_t item_count;
    pthread_mutex_t *seen_mutex;
    int error;
    int close_error;
} consumer_context_t;

_Static_assert(ITEM_COUNT % PRODUCER_COUNT == 0,
               "items must divide evenly among producers");

static void stop_queue_after_error(pcqueue_t *queue, int *worker_error,
                                  int *close_error, int error)
{
    *worker_error = error;
    *close_error = pcqueue_close(queue);
}

static void record_first_error(int *result, int error)
{
    if (*result == 0 && error != 0) {
        *result = error;
    }
}

static void init_blocking_context(blocking_context_t *context,
                                  pcqueue_t *queue,
                                  blocking_operation_t operation,
                                  int item)
{
    context->queue = queue;
    context->operation = operation;
    context->input_item = item;
    context->output_item = 0;
    context->result = -1;
    context->started = false;
    context->completed = false;
    assert(pthread_mutex_init(&context->state_mutex, NULL) == 0);
    assert(pthread_cond_init(&context->state_changed, NULL) == 0);
}

static void destroy_blocking_context(blocking_context_t *context)
{
    assert(pthread_cond_destroy(&context->state_changed) == 0);
    assert(pthread_mutex_destroy(&context->state_mutex) == 0);
}

static void *run_blocking_operation(void *argument)
{
    blocking_context_t *context = argument;

    assert(pthread_mutex_lock(&context->state_mutex) == 0);
    context->started = true;
    assert(pthread_cond_signal(&context->state_changed) == 0);
    assert(pthread_mutex_unlock(&context->state_mutex) == 0);

    if (context->operation == BLOCKING_PUSH) {
        context->result = pcqueue_push(context->queue, context->input_item);
    } else {
        context->result = pcqueue_pop(context->queue, &context->output_item);
    }

    assert(pthread_mutex_lock(&context->state_mutex) == 0);
    context->completed = true;
    assert(pthread_cond_signal(&context->state_changed) == 0);
    assert(pthread_mutex_unlock(&context->state_mutex) == 0);
    return NULL;
}

static void assert_operation_is_blocked(blocking_context_t *context)
{
    struct timespec deadline;
    int wait_error = 0;

    assert(pthread_mutex_lock(&context->state_mutex) == 0);
    while (!context->started) {
        assert(pthread_cond_wait(&context->state_changed,
                                 &context->state_mutex) == 0);
    }

    assert(clock_gettime(CLOCK_REALTIME, &deadline) == 0);
    deadline.tv_nsec += 100000000L;
    if (deadline.tv_nsec >= 1000000000L) {
        ++deadline.tv_sec;
        deadline.tv_nsec -= 1000000000L;
    }

    while (!context->completed && wait_error == 0) {
        wait_error = pthread_cond_timedwait(&context->state_changed,
                                            &context->state_mutex, &deadline);
    }
    assert(wait_error == ETIMEDOUT);
    assert(!context->completed);
    assert(pthread_mutex_unlock(&context->state_mutex) == 0);
}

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
        int error = pcqueue_push(context->queue, item);

        if (error != 0) {
            stop_queue_after_error(context->queue, &context->error,
                                   &context->close_error, error);
            break;
        }
    }
    return NULL;
}

static void *consume_and_record_items(void *argument)
{
    consumer_context_t *context = argument;

    for (;;) {
        int item;
        int error = pcqueue_pop(context->queue, &item);

        if (error == ECANCELED) {
            break;
        }
        if (error != 0) {
            stop_queue_after_error(context->queue, &context->error,
                                   &context->close_error, error);
            break;
        }
        if (item < 0 || (size_t)item >= context->item_count) {
            if (context->error == 0) {
                context->error = ERANGE;
            }
            continue;
        }

        error = pthread_mutex_lock(context->seen_mutex);
        if (error != 0) {
            stop_queue_after_error(context->queue, &context->error,
                                   &context->close_error, error);
            break;
        }
        if (context->seen[item] != 0 && context->error == 0) {
            context->error = EEXIST;
        }
        context->seen[item] = 1;
        error = pthread_mutex_unlock(context->seen_mutex);
        if (error != 0) {
            stop_queue_after_error(context->queue, &context->error,
                                   &context->close_error, error);
            break;
        }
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

static int run_multiple_producers_and_consumers(void)
{
    pcqueue_t queue;
    pthread_t producers[PRODUCER_COUNT];
    pthread_t consumers[CONSUMER_COUNT];
    producer_context_t producer_contexts[PRODUCER_COUNT];
    consumer_context_t consumer_contexts[CONSUMER_COUNT];
    unsigned char seen[ITEM_COUNT] = {0};
    pthread_mutex_t seen_mutex;
    size_t producers_started = 0;
    size_t consumers_started = 0;
    size_t size;
    size_t index;
    int error;
    int result = 0;

    error = pcqueue_init(&queue, MPMC_QUEUE_CAPACITY);
    if (error != 0) {
        return error;
    }
    error = pthread_mutex_init(&seen_mutex, NULL);
    if (error != 0) {
        (void)pcqueue_destroy(&queue);
        return error;
    }

    for (index = 0; index < CONSUMER_COUNT; ++index) {
        consumer_contexts[index].queue = &queue;
        consumer_contexts[index].seen = seen;
        consumer_contexts[index].item_count = ITEM_COUNT;
        consumer_contexts[index].seen_mutex = &seen_mutex;
        consumer_contexts[index].error = 0;
        consumer_contexts[index].close_error = 0;
        error = pthread_create(&consumers[index], NULL,
                               consume_and_record_items,
                               &consumer_contexts[index]);
        if (error != 0) {
            record_first_error(&result, error);
            break;
        }
        ++consumers_started;
    }

    for (index = 0; result == 0 && index < PRODUCER_COUNT; ++index) {
        producer_contexts[index].queue = &queue;
        producer_contexts[index].first_item = index * ITEMS_PER_PRODUCER;
        producer_contexts[index].item_count = ITEMS_PER_PRODUCER;
        producer_contexts[index].error = 0;
        producer_contexts[index].close_error = 0;
        error = pthread_create(&producers[index], NULL, produce_unique_items,
                               &producer_contexts[index]);
        if (error != 0) {
            record_first_error(&result, error);
            break;
        }
        ++producers_started;
    }

    for (index = 0; index < producers_started; ++index) {
        error = pthread_join(producers[index], NULL);
        assert(error == 0);
        record_first_error(&result, error);
        record_first_error(&result, producer_contexts[index].error);
        record_first_error(&result, producer_contexts[index].close_error);
    }
    error = pcqueue_close(&queue);
    record_first_error(&result, error);
    for (index = 0; index < consumers_started; ++index) {
        error = pthread_join(consumers[index], NULL);
        assert(error == 0);
        record_first_error(&result, error);
        record_first_error(&result, consumer_contexts[index].error);
        record_first_error(&result, consumer_contexts[index].close_error);
    }

    if (result == 0) {
        for (index = 0; index < ITEM_COUNT; ++index) {
            if (seen[index] != 1) {
                record_first_error(&result, EIO);
                break;
            }
        }
    }

    error = pcqueue_size(&queue, &size);
    record_first_error(&result, error);
    if (error == 0 && size != 0) {
        record_first_error(&result, EIO);
    }

    error = pthread_mutex_destroy(&seen_mutex);
    record_first_error(&result, error);
    error = pcqueue_destroy(&queue);
    record_first_error(&result, error);
    return result;
}

static void test_multiple_producers_and_consumers(void)
{
    int error = run_multiple_producers_and_consumers();

    assert(error == 0);
}

static void test_close_drains_and_rejects_operations(void)
{
    pcqueue_t queue;
    int item;

    assert(pcqueue_init(&queue, 2) == 0);
    assert(pcqueue_push(&queue, 17) == 0);
    assert(pcqueue_push(&queue, 23) == 0);
    assert(pcqueue_close(&queue) == 0);
    assert(pcqueue_close(&queue) == 0);

    assert(pcqueue_push(&queue, 42) == ECANCELED);
    assert(pcqueue_pop(&queue, &item) == 0);
    assert(item == 17);
    assert(pcqueue_pop(&queue, &item) == 0);
    assert(item == 23);
    assert(pcqueue_pop(&queue, &item) == ECANCELED);
    assert(pcqueue_destroy(&queue) == 0);
}

static void test_empty_pop_blocks_until_item_arrives(void)
{
    pcqueue_t queue;
    blocking_context_t context;
    pthread_t consumer;

    assert(pcqueue_init(&queue, 1) == 0);
    init_blocking_context(&context, &queue, BLOCKING_POP, 0);
    assert(pthread_create(&consumer, NULL, run_blocking_operation,
                          &context) == 0);
    assert_operation_is_blocked(&context);

    assert(pcqueue_push(&queue, 31) == 0);
    assert(pthread_join(consumer, NULL) == 0);
    assert(context.result == 0);
    assert(context.output_item == 31);

    destroy_blocking_context(&context);
    assert(pcqueue_destroy(&queue) == 0);
}

static void test_full_push_blocks_until_space_is_available(void)
{
    pcqueue_t queue;
    blocking_context_t context;
    pthread_t producer;
    int item;

    assert(pcqueue_init(&queue, 1) == 0);
    assert(pcqueue_push(&queue, 41) == 0);
    init_blocking_context(&context, &queue, BLOCKING_PUSH, 42);
    assert(pthread_create(&producer, NULL, run_blocking_operation,
                          &context) == 0);
    assert_operation_is_blocked(&context);

    assert(pcqueue_pop(&queue, &item) == 0);
    assert(item == 41);
    assert(pthread_join(producer, NULL) == 0);
    assert(context.result == 0);
    assert(pcqueue_pop(&queue, &item) == 0);
    assert(item == 42);

    destroy_blocking_context(&context);
    assert(pcqueue_destroy(&queue) == 0);
}

static void test_close_wakes_blocked_consumer(void)
{
    pcqueue_t queue;
    blocking_context_t context;
    pthread_t consumer;

    assert(pcqueue_init(&queue, 1) == 0);
    init_blocking_context(&context, &queue, BLOCKING_POP, 0);
    assert(pthread_create(&consumer, NULL, run_blocking_operation,
                          &context) == 0);
    assert_operation_is_blocked(&context);

    assert(pcqueue_close(&queue) == 0);
    assert(pthread_join(consumer, NULL) == 0);
    assert(context.result == ECANCELED);

    destroy_blocking_context(&context);
    assert(pcqueue_destroy(&queue) == 0);
}

static void test_close_wakes_blocked_producer(void)
{
    pcqueue_t queue;
    blocking_context_t context;
    pthread_t producer;
    int item;

    assert(pcqueue_init(&queue, 1) == 0);
    assert(pcqueue_push(&queue, 51) == 0);
    init_blocking_context(&context, &queue, BLOCKING_PUSH, 52);
    assert(pthread_create(&producer, NULL, run_blocking_operation,
                          &context) == 0);
    assert_operation_is_blocked(&context);

    assert(pcqueue_close(&queue) == 0);
    assert(pthread_join(producer, NULL) == 0);
    assert(context.result == ECANCELED);
    assert(pcqueue_pop(&queue, &item) == 0);
    assert(item == 51);
    assert(pcqueue_pop(&queue, &item) == ECANCELED);

    destroy_blocking_context(&context);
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
    assert(pcqueue_close(NULL) == EINVAL);

    assert(pcqueue_init(&queue, 2) == 0);
    assert(pcqueue_push(NULL, 1) == EINVAL);
    assert(pcqueue_pop(NULL, &item) == EINVAL);
    assert(pcqueue_pop(&queue, NULL) == EINVAL);
    assert(pcqueue_size(NULL, &size) == EINVAL);
    assert(pcqueue_size(&queue, NULL) == EINVAL);
    assert(pcqueue_destroy(NULL) == EINVAL);
    assert(pcqueue_destroy(&queue) == 0);
    assert(pcqueue_destroy(&queue) == EINVAL);
    assert(pcqueue_close(&queue) == EINVAL);
}

int main(void)
{
    test_fifo_and_wraparound();
    test_single_producer_consumer();
    test_multiple_producers_and_consumers();
    test_close_drains_and_rejects_operations();
    test_empty_pop_blocks_until_item_arrives();
    test_full_push_blocks_until_space_is_available();
    test_close_wakes_blocked_consumer();
    test_close_wakes_blocked_producer();
    test_single_slot_capacity();
    test_invalid_arguments();
    return 0;
}
