#include "../include/falseshare.h"

#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

typedef struct {
    pthread_mutex_t mutex;
    pthread_cond_t condition;
    bool ready;
    bool abort;
} worker_gate_t;

typedef struct {
    worker_gate_t *gate;
    falseshare_worker_fn worker;
    void *context;
    size_t worker_index;
    int thread_error;
    int worker_status;
} worker_argument_t;

static void set_error(falseshare_error_t *error, size_t worker_index,
                      int error_code)
{
    if (error != NULL) {
        error->worker_index = worker_index;
        error->error_code = error_code;
    }
}

static void *worker_entry(void *opaque)
{
    worker_argument_t *argument = opaque;
    worker_gate_t *gate = argument->gate;
    bool should_run;
    int status;

    status = pthread_mutex_lock(&gate->mutex);
    if (status != 0) {
        argument->thread_error = status;
        return NULL;
    }

    while (!gate->ready) {
        status = pthread_cond_wait(&gate->condition, &gate->mutex);
        if (status != 0) {
            argument->thread_error = status;
            (void)pthread_mutex_unlock(&gate->mutex);
            return NULL;
        }
    }

    should_run = !gate->abort;
    status = pthread_mutex_unlock(&gate->mutex);
    if (status != 0) {
        argument->thread_error = status;
        return NULL;
    }

    if (should_run) {
        argument->worker_status =
            argument->worker(argument->worker_index, argument->context);
    }

    return NULL;
}

static int release_gate(worker_gate_t *gate, bool abort)
{
    int broadcast_status;
    int unlock_status;

    gate->abort = abort;
    gate->ready = true;
    broadcast_status = pthread_cond_broadcast(&gate->condition);
    unlock_status = pthread_mutex_unlock(&gate->mutex);
    return broadcast_status != 0 ? broadcast_status : unlock_status;
}

static falseshare_status_t destroy_gate(worker_gate_t *gate,
                                        bool condition_initialized,
                                        bool mutex_initialized,
                                        int *error_code)
{
    int first_error = 0;
    int status;

    if (condition_initialized) {
        status = pthread_cond_destroy(&gate->condition);
        if (status != 0 && first_error == 0) {
            first_error = status;
        }
    }

    if (mutex_initialized) {
        status = pthread_mutex_destroy(&gate->mutex);
        if (status != 0 && first_error == 0) {
            first_error = status;
        }
    }

    if (first_error != 0) {
        *error_code = first_error;
        return FALSESHARE_STATUS_THREAD_ERROR;
    }

    return FALSESHARE_STATUS_OK;
}

falseshare_status_t falseshare_run_workers(size_t worker_count,
                                           falseshare_worker_fn worker,
                                           void *context,
                                           falseshare_error_t *error)
{
    pthread_t *threads;
    worker_argument_t *arguments;
    worker_gate_t gate;
    falseshare_status_t result = FALSESHARE_STATUS_OK;
    size_t created = 0;
    size_t index;
    int error_code = 0;
    int status;
    bool mutex_initialized = false;
    bool condition_initialized = false;
    bool gate_locked = false;

    set_error(error, SIZE_MAX, 0);
    if (worker_count == 0 || worker == NULL) {
        return FALSESHARE_STATUS_INVALID_ARGUMENT;
    }
    if (worker_count > SIZE_MAX / sizeof(*threads) ||
        worker_count > SIZE_MAX / sizeof(*arguments)) {
        return FALSESHARE_STATUS_OUT_OF_MEMORY;
    }

    threads = malloc(worker_count * sizeof(*threads));
    arguments = calloc(worker_count, sizeof(*arguments));
    if (threads == NULL || arguments == NULL) {
        free(threads);
        free(arguments);
        return FALSESHARE_STATUS_OUT_OF_MEMORY;
    }

    status = pthread_mutex_init(&gate.mutex, NULL);
    if (status != 0) {
        result = FALSESHARE_STATUS_THREAD_ERROR;
        error_code = status;
        goto cleanup;
    }
    mutex_initialized = true;

    status = pthread_cond_init(&gate.condition, NULL);
    if (status != 0) {
        result = FALSESHARE_STATUS_THREAD_ERROR;
        error_code = status;
        goto cleanup;
    }
    condition_initialized = true;
    gate.ready = false;
    gate.abort = false;

    status = pthread_mutex_lock(&gate.mutex);
    if (status != 0) {
        result = FALSESHARE_STATUS_THREAD_ERROR;
        error_code = status;
        goto cleanup;
    }
    gate_locked = true;

    for (created = 0; created < worker_count; ++created) {
        arguments[created].gate = &gate;
        arguments[created].worker = worker;
        arguments[created].context = context;
        arguments[created].worker_index = created;

        status = pthread_create(&threads[created], NULL, worker_entry,
                                &arguments[created]);
        if (status != 0) {
            result = FALSESHARE_STATUS_THREAD_ERROR;
            error_code = status;
            set_error(error, created, status);
            break;
        }
    }

    status = release_gate(&gate, result != FALSESHARE_STATUS_OK);
    gate_locked = false;
    if (status != 0 && result == FALSESHARE_STATUS_OK) {
        result = FALSESHARE_STATUS_THREAD_ERROR;
        error_code = status;
    }

    for (index = 0; index < created; ++index) {
        status = pthread_join(threads[index], NULL);
        if (status != 0 && result == FALSESHARE_STATUS_OK) {
            result = FALSESHARE_STATUS_THREAD_ERROR;
            error_code = status;
            set_error(error, index, status);
        }
    }

    if (result == FALSESHARE_STATUS_OK) {
        for (index = 0; index < created; ++index) {
            if (arguments[index].thread_error != 0) {
                result = FALSESHARE_STATUS_THREAD_ERROR;
                error_code = arguments[index].thread_error;
                set_error(error, index, error_code);
                break;
            }
            if (arguments[index].worker_status != 0) {
                result = FALSESHARE_STATUS_WORKER_ERROR;
                error_code = arguments[index].worker_status;
                set_error(error, index, error_code);
                break;
            }
        }
    }

cleanup:
    if (gate_locked) {
        (void)pthread_mutex_unlock(&gate.mutex);
    }
    if (destroy_gate(&gate, condition_initialized, mutex_initialized,
                     &status) != FALSESHARE_STATUS_OK &&
        result == FALSESHARE_STATUS_OK) {
        result = FALSESHARE_STATUS_THREAD_ERROR;
        error_code = status;
    }
    free(arguments);
    free(threads);
    if (result != FALSESHARE_STATUS_OK && error != NULL &&
        error->error_code == 0) {
        set_error(error, SIZE_MAX, error_code);
    }

    return result;
}

const char *falseshare_status_string(falseshare_status_t status)
{
    switch (status) {
    case FALSESHARE_STATUS_OK:
        return "success";
    case FALSESHARE_STATUS_INVALID_ARGUMENT:
        return "invalid argument";
    case FALSESHARE_STATUS_OUT_OF_MEMORY:
        return "out of memory";
    case FALSESHARE_STATUS_THREAD_ERROR:
        return "thread infrastructure error";
    case FALSESHARE_STATUS_WORKER_ERROR:
        return "worker callback failed";
    case FALSESHARE_STATUS_CLOCK_ERROR:
        return "monotonic clock error";
    case FALSESHARE_STATUS_VALIDATION_ERROR:
        return "workload result validation failed";
    case FALSESHARE_STATUS_ANALYSIS_ERROR:
        return "comparative analysis failed";
    case FALSESHARE_STATUS_REPORT_ERROR:
        return "report output failed";
    }

    return "unknown status";
}
