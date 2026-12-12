#include "../include/falseshare.h"

#include <stdatomic.h>
#include <stdint.h>
#include <stdlib.h>

typedef struct {
    _Atomic uint64_t *counters;
    uint64_t iterations;
} packed_context_t;

static int increment_packed_counter(size_t worker_index, void *opaque)
{
    packed_context_t *context = opaque;
    uint64_t iteration;

    for (iteration = 0; iteration < context->iterations; ++iteration) {
        (void)atomic_fetch_add_explicit(&context->counters[worker_index], 1,
                                        memory_order_relaxed);
    }

    return 0;
}

falseshare_status_t falseshare_run_packed(size_t worker_count,
                                          uint64_t iterations,
                                          uint64_t *final_counts,
                                          falseshare_error_t *error)
{
    _Atomic uint64_t *counters;
    packed_context_t context;
    falseshare_status_t status;
    size_t index;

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

    counters = malloc(worker_count * sizeof(*counters));
    if (counters == NULL) {
        return FALSESHARE_STATUS_OUT_OF_MEMORY;
    }
    for (index = 0; index < worker_count; ++index) {
        atomic_init(&counters[index], 0);
    }

    context.counters = counters;
    context.iterations = iterations;
    status = falseshare_run_workers(worker_count, increment_packed_counter,
                                    &context, error);
    if (status == FALSESHARE_STATUS_OK) {
        for (index = 0; index < worker_count; ++index) {
            final_counts[index] =
                atomic_load_explicit(&counters[index], memory_order_relaxed);
        }
    }

    free(counters);
    return status;
}
