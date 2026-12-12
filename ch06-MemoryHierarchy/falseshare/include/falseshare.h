#ifndef FALSESHARE_H
#define FALSESHARE_H

#include <stddef.h>
#include <stdint.h>

#define FALSESHARE_CACHE_LINE_SIZE 64U

typedef enum {
    FALSESHARE_STATUS_OK = 0,
    FALSESHARE_STATUS_INVALID_ARGUMENT,
    FALSESHARE_STATUS_OUT_OF_MEMORY,
    FALSESHARE_STATUS_THREAD_ERROR,
    FALSESHARE_STATUS_WORKER_ERROR
} falseshare_status_t;

typedef struct {
    size_t worker_index;
    /* A pthread error code or the nonzero status returned by the worker. */
    int error_code;
} falseshare_error_t;

typedef int (*falseshare_worker_fn)(size_t worker_index, void *context);

falseshare_status_t falseshare_run_workers(size_t worker_count,
                                           falseshare_worker_fn worker,
                                           void *context,
                                           falseshare_error_t *error);
/* Both counter workloads require final_counts to hold worker_count values. */
falseshare_status_t falseshare_run_packed(size_t worker_count,
                                          uint64_t iterations,
                                          uint64_t *final_counts,
                                          falseshare_error_t *error);
falseshare_status_t falseshare_run_padded(size_t worker_count,
                                          uint64_t iterations,
                                          uint64_t *final_counts,
                                          falseshare_error_t *error);
const char *falseshare_status_string(falseshare_status_t status);

#endif
