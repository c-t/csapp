#include "../include/falseshare.h"

#include <stdatomic.h>
#include <stdint.h>
#include <stdlib.h>

typedef struct {
    _Alignas(FALSESHARE_CACHE_LINE_SIZE) _Atomic uint64_t value;
} padded_counter_t;

typedef struct {
    padded_counter_t *counters;
    uint64_t iterations;
} padded_context_t;

_Static_assert(_Alignof(padded_counter_t) >= FALSESHARE_CACHE_LINE_SIZE,
               "padded counters must meet the configured alignment");
_Static_assert(sizeof(padded_counter_t) >= FALSESHARE_CACHE_LINE_SIZE,
               "padded counters must occupy at least one configured line");

static int increment_padded_counter(size_t worker_index, void *opaque)
{
    padded_context_t *context = opaque;
    uint64_t iteration;

    for (iteration = 0; iteration < context->iterations; ++iteration) {
        (void)atomic_fetch_add_explicit(&context->counters[worker_index].value,
                                        1, memory_order_relaxed);
    }

    return 0;
}

falseshare_status_t falseshare_run_padded(size_t worker_count,
                                          uint64_t iterations,
                                          uint64_t *final_counts,
                                          falseshare_error_t *error)
{
    padded_counter_t *counters;
    padded_context_t context;
    falseshare_status_t status;
    size_t index;
    size_t allocation_size;

    if (error != NULL) {
        error->worker_index = SIZE_MAX;
        error->error_code = 0;
    }
    if (worker_count == 0 || final_counts == NULL) {
        return FALSESHARE_STATUS_INVALID_ARGUMENT;
    }
    if (worker_count > SIZE_MAX / sizeof(*counters)) {
        return FALSESHARE_STATUS_OUT_OF_MEMORY;
    }

    allocation_size = worker_count * sizeof(*counters);
    counters = aligned_alloc(_Alignof(padded_counter_t), allocation_size);
    if (counters == NULL) {
        return FALSESHARE_STATUS_OUT_OF_MEMORY;
    }
    for (index = 0; index < worker_count; ++index) {
        atomic_init(&counters[index].value, 0);
    }

    context.counters = counters;
    context.iterations = iterations;
    status = falseshare_run_workers(worker_count, increment_padded_counter,
                                    &context, error);
    if (status == FALSESHARE_STATUS_OK) {
        for (index = 0; index < worker_count; ++index) {
            final_counts[index] = atomic_load_explicit(
                &counters[index].value, memory_order_relaxed);
        }
    }

    free(counters);
    return status;
}
