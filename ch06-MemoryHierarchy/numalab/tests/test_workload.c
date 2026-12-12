#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

#include "../include/numalab.h"

static void test_sequential_read_modify_write(void)
{
    unsigned char data[] = {1, 2, 3, 4, 5, 6, 7, 8};
    numalab_buffer_t buffer = {
        .address = data,
        .size = sizeof(data),
        .mapped_size = sizeof(data),
        .policy_applied = true,
        .touched = true};
    numalab_workload_result_t result = {0};
    numalab_error_t error;
    numalab_status_t status;
    size_t index;

    status = numalab_buffer_run_streaming_workload(&buffer, 1, &result, &error);
    assert(status == NUMALAB_STATUS_INVALID_ARGUMENT);

    buffer.placement_verified = true;
    buffer.placement_matches = false;
    status = numalab_buffer_run_streaming_workload(&buffer, 1, &result, &error);
    assert(status == NUMALAB_STATUS_PLACEMENT_MISMATCH);
    assert(error.error_code == EXDEV);

    buffer.placement_matches = true;
    status = numalab_buffer_run_streaming_workload(&buffer, 0, &result, &error);
    assert(status == NUMALAB_STATUS_INVALID_ARGUMENT);
    status = numalab_buffer_run_streaming_workload(
        &buffer, (size_t)NUMALAB_MAX_WORKLOAD_ITERATIONS + 1, &result, &error);
    assert(status == NUMALAB_STATUS_INVALID_ARGUMENT);

    status = numalab_buffer_run_streaming_workload(&buffer, 2, &result, &error);
    assert(status == NUMALAB_STATUS_OK);
    assert(result.iterations == 2);
    assert(result.bytes_read == 2 * sizeof(data));
    assert(result.bytes_written == 2 * sizeof(data));
    assert(result.checksum == 80);
    for (index = 0; index < sizeof(data); ++index) {
        assert(data[index] == index + 4);
    }
}

int main(void)
{
    test_sequential_read_modify_write();
    puts("test_workload: PASS");
    return EXIT_SUCCESS;
}
