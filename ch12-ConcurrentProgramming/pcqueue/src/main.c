#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/pcqueue.h"

enum {
    PRODUCER_COUNT = 2,
    CONSUMER_COUNT = 2,
    ITEMS_PER_PRODUCER = 4,
    ITEM_COUNT = PRODUCER_COUNT * ITEMS_PER_PRODUCER,
    QUEUE_CAPACITY = 3
};

typedef struct {
    pcqueue_t *queue;
    size_t first_item;
    size_t item_count;
    size_t enqueued;
    int error;
    int close_error;
} producer_context_t;

typedef struct {
    pcqueue_t *queue;
    unsigned char *seen;
    pthread_mutex_t *seen_mutex;
    size_t consumed;
    int error;
    int close_error;
} consumer_context_t;

static void record_first_error(int *result, int error)
{
    if (*result == 0 && error != 0) {
        *result = error;
    }
}

static void stop_queue_after_error(pcqueue_t *queue, int *worker_error,
                                   int *close_error, int error)
{
    *worker_error = error;
    *close_error = pcqueue_close(queue);
}

static void *produce_items(void *argument)
{
    producer_context_t *context = argument;
    size_t offset;

    for (offset = 0; offset < context->item_count; ++offset) {
        int item = (int)(context->first_item + offset + 1);
        int error = pcqueue_push(context->queue, item);

        if (error != 0) {
            stop_queue_after_error(context->queue, &context->error,
                                   &context->close_error, error);
            break;
        }

        ++context->enqueued;
    }
    return NULL;
}

static void *consume_items(void *argument)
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

        if (item < 1 || (size_t)item > ITEM_COUNT) {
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
        if (context->seen[item - 1] != 0 && context->error == 0) {
            context->error = EEXIST;
        }
        context->seen[item - 1] = 1;
        error = pthread_mutex_unlock(context->seen_mutex);
        if (error != 0) {
            stop_queue_after_error(context->queue, &context->error,
                                   &context->close_error, error);
            break;
        }

        ++context->consumed;
    }
    return NULL;
}

static int report_error(const char *operation, int error)
{
    (void)fprintf(stderr, "pcqueue: %s: %s (%d)\n", operation,
                  strerror(error), error);
    return EXIT_FAILURE;
}

static int run_demo(void)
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
    size_t enqueued = 0;
    size_t consumed = 0;
    size_t unique_consumed = 0;
    size_t remaining = 0;
    size_t index;
    bool remaining_available = false;
    int error;
    int result = 0;

    error = pcqueue_init(&queue, QUEUE_CAPACITY);
    if (error != 0) {
        return report_error("initialize queue", error);
    }
    error = pthread_mutex_init(&seen_mutex, NULL);
    if (error != 0) {
        (void)pcqueue_destroy(&queue);
        return report_error("initialize accounting mutex", error);
    }

    (void)printf("pcqueue bounded producer-consumer demonstration\n");
    (void)printf("Queue capacity: %d items\n", QUEUE_CAPACITY);
    (void)printf("Workers: %d producers, %d consumers\n",
                 PRODUCER_COUNT, CONSUMER_COUNT);
    (void)printf("Work: %d items per producer, %d total\n",
                 ITEMS_PER_PRODUCER, ITEM_COUNT);
    (void)printf("Worker scheduling order varies; final item accounting is checked.\n\n");
    (void)printf("Starting %d consumers; they wait for queued items.\n",
                 CONSUMER_COUNT);

    for (index = 0; index < CONSUMER_COUNT; ++index) {
        consumer_contexts[index].queue = &queue;
        consumer_contexts[index].seen = seen;
        consumer_contexts[index].seen_mutex = &seen_mutex;
        consumer_contexts[index].consumed = 0;
        consumer_contexts[index].error = 0;
        consumer_contexts[index].close_error = 0;
        error = pthread_create(&consumers[index], NULL, consume_items,
                               &consumer_contexts[index]);
        if (error != 0) {
            record_first_error(&result, error);
            break;
        }
        ++consumers_started;
    }

    if (result == 0) {
        (void)printf("Starting producers.\n");
    }
    for (index = 0; result == 0 && index < PRODUCER_COUNT; ++index) {
        producer_contexts[index].queue = &queue;
        producer_contexts[index].first_item = index * ITEMS_PER_PRODUCER;
        producer_contexts[index].item_count = ITEMS_PER_PRODUCER;
        producer_contexts[index].enqueued = 0;
        producer_contexts[index].error = 0;
        producer_contexts[index].close_error = 0;
        error = pthread_create(&producers[index], NULL, produce_items,
                               &producer_contexts[index]);
        if (error != 0) {
            record_first_error(&result, error);
            break;
        }
        ++producers_started;
    }

    for (index = 0; index < producers_started; ++index) {
        error = pthread_join(producers[index], NULL);
        if (error != 0) {
            (void)pcqueue_close(&queue);
            return report_error("join producer", error);
        }
        enqueued += producer_contexts[index].enqueued;
        record_first_error(&result, producer_contexts[index].error);
        record_first_error(&result, producer_contexts[index].close_error);
    }

    (void)printf("Producers finished: %zu / %d items enqueued.\n",
                 enqueued, ITEM_COUNT);
    (void)printf("Closing the queue; consumers drain remaining items and stop.\n");
    error = pcqueue_close(&queue);
    record_first_error(&result, error);

    for (index = 0; index < consumers_started; ++index) {
        error = pthread_join(consumers[index], NULL);
        if (error != 0) {
            return report_error("join consumer", error);
        }
        consumed += consumer_contexts[index].consumed;
        record_first_error(&result, consumer_contexts[index].error);
        record_first_error(&result, consumer_contexts[index].close_error);
    }

    (void)printf("Consumers finished: %zu items consumed.\n", consumed);
    for (index = 0; index < ITEM_COUNT; ++index) {
        if (seen[index] != 0) {
            ++unique_consumed;
        }
    }
    error = pcqueue_size(&queue, &remaining);
    remaining_available = error == 0;
    record_first_error(&result, error);
    if (result == 0 &&
        (enqueued != ITEM_COUNT || consumed != ITEM_COUNT ||
         unique_consumed != ITEM_COUNT || remaining != 0)) {
        result = EIO;
    }

    error = pthread_mutex_destroy(&seen_mutex);
    record_first_error(&result, error);
    error = pcqueue_destroy(&queue);
    record_first_error(&result, error);

    (void)printf("\nRun summary\n");
    (void)printf("  Workers started: %zu producers, %zu consumers\n",
                 producers_started, consumers_started);
    (void)printf("  Requested: %d\n", ITEM_COUNT);
    (void)printf("  Enqueued:  %zu\n", enqueued);
    (void)printf("  Consumed:  %zu\n", consumed);
    (void)printf("  Unique:    %zu / %d\n", unique_consumed, ITEM_COUNT);
    if (remaining_available) {
        (void)printf("  Remaining: %zu\n", remaining);
    } else {
        (void)printf("  Remaining: unavailable\n");
    }
    if (result == 0) {
        (void)printf("Result: PASS - all requested items were consumed once.\n");
        return EXIT_SUCCESS;
    }

    (void)printf("Result: FAIL\n");
    return report_error("workload", result);
}

static int print_help(FILE *stream, const char *program_name)
{
    if (fprintf(stream,
                "pcqueue v%s bounded producer-consumer queue\n"
                "Usage: %s [demo|help|version]\n\n"
                "Modes:\n"
                "  demo     Run the producer-consumer demonstration\n"
                "  help     Show this help message\n"
                "  version  Show the pcqueue version\n\n"
                "With no command, runs the demonstration.\n",
                PCQUEUE_VERSION, program_name) < 0 ||
        ferror(stream) || fflush(stream) != 0 || ferror(stream)) {
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

static int print_version(FILE *stream)
{
    if (fprintf(stream, "pcqueue v%s\n", PCQUEUE_VERSION) < 0 ||
        ferror(stream) || fflush(stream) != 0 || ferror(stream)) {
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

int main(int argc, char **argv)
{
    const char *program_name = argv[0];

    if (argc > 2 ||
        (argc == 2 && strcmp(argv[1], "demo") != 0 &&
         strcmp(argv[1], "help") != 0 &&
         strcmp(argv[1], "version") != 0)) {
        (void)fprintf(stderr, "Invalid command.\n");
        (void)print_help(stderr, program_name);
        return EXIT_FAILURE;
    }
    if (argc == 2 && strcmp(argv[1], "help") == 0) {
        return print_help(stdout, program_name);
    }
    if (argc == 2 && strcmp(argv[1], "version") == 0) {
        return print_version(stdout);
    }
    return run_demo();
}
