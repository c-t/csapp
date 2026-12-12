#include "../include/numalab.h"

#include <errno.h>

static numalab_status_t fail(numalab_status_t status, numalab_error_t *error,
                             int error_code)
{
    if (error != NULL) {
        error->error_code = error_code;
    }
    return status;
}

numalab_status_t numalab_buffer_run_streaming_workload(
    numalab_buffer_t *buffer, size_t iterations,
    numalab_workload_result_t *result, numalab_error_t *error)
{
    unsigned char *bytes;
    uint64_t checksum = 0;
    size_t iteration;

    if (error != NULL) {
        error->error_code = 0;
    }
    if (result != NULL) {
        *result = (numalab_workload_result_t){0};
    }
    if (buffer == NULL || result == NULL || buffer->address == NULL ||
        buffer->size == 0 || buffer->size > NUMALAB_MAX_BUFFER_SIZE ||
        buffer->mapped_size < buffer->size || !buffer->policy_applied ||
        !buffer->touched || !buffer->placement_verified) {
        return fail(NUMALAB_STATUS_INVALID_ARGUMENT, error, EINVAL);
    }
    if (!buffer->placement_matches) {
        return fail(NUMALAB_STATUS_PLACEMENT_MISMATCH, error, EXDEV);
    }
    if (iterations == 0 || iterations > NUMALAB_MAX_WORKLOAD_ITERATIONS) {
        return fail(NUMALAB_STATUS_INVALID_ARGUMENT, error, EINVAL);
    }

    bytes = buffer->address;
    for (iteration = 0; iteration < iterations; ++iteration) {
        uint64_t pass_sum = 0;
        unsigned char increment =
            (unsigned char)((iteration % 255U) + 1U);
        size_t index;

        for (index = 0; index < buffer->size; ++index) {
            unsigned char value = bytes[index];

            pass_sum += value;
            bytes[index] = (unsigned char)(value + increment);
        }
        checksum += pass_sum;
    }

    result->bytes_read = (uint64_t)buffer->size * (uint64_t)iterations;
    result->bytes_written = result->bytes_read;
    result->checksum = checksum;
    result->iterations = iterations;
    return NUMALAB_STATUS_OK;
}
