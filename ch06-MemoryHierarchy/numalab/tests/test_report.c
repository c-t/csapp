#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/numalab.h"

static char *read_report(FILE *stream)
{
    long length;
    char *text;

    assert(fflush(stream) == 0);
    assert(fseek(stream, 0, SEEK_END) == 0);
    length = ftell(stream);
    assert(length >= 0);
    assert(fseek(stream, 0, SEEK_SET) == 0);
    text = malloc((size_t)length + 1);
    assert(text != NULL);
    assert(fread(text, 1, (size_t)length, stream) == (size_t)length);
    text[length] = '\0';
    return text;
}

static numalab_benchmark_result_t make_result(unsigned int node_id,
                                               double median_seconds,
                                               double throughput)
{
    numalab_benchmark_result_t result = {
        .warmup_count = 1,
        .trial_count = 3,
        .workload_iterations = 1,
        .working_set_size = 4096,
        .node_id = node_id,
        .placement_verified = true,
        .placement_matches = true,
        .bytes_read_per_trial = UINT64_C(4096),
        .bytes_written_per_trial = UINT64_C(4096),
        .median_seconds = median_seconds,
        .throughput_bytes_per_second = throughput};

    return result;
}

static void test_measured_report(void)
{
    numalab_benchmark_result_t local = make_result(0, 0.125, 65536.0);
    numalab_benchmark_result_t remote = make_result(1, 0.25, 32768.0);
    numalab_report_case_t local_case = {
        .status = NUMALAB_STATUS_OK,
        .node_id_known = true,
        .node_id = 0,
        .benchmark = &local};
    numalab_report_case_t remote_case = {
        .status = NUMALAB_STATUS_OK,
        .node_id_known = true,
        .node_id = 1,
        .benchmark = &remote};
    numalab_error_t error;
    numalab_status_t status;
    FILE *stream = tmpfile();
    char *text;

    assert(stream != NULL);
    status = numalab_report_benchmark(stream, 3, 0, &local_case, &remote_case,
                                      &error);
    assert(status == NUMALAB_STATUS_OK);
    text = read_report(stream);
    assert(strstr(text, "Source CPU: 3 (NUMA node 0)") != NULL);
    assert(strstr(text, "Working set: 4096 bytes") != NULL);
    assert(strstr(text, "Placement: verified on requested node") != NULL);
    assert(strstr(text, "Remote/local throughput ratio: 0.500x") != NULL);
    assert(strstr(text, "Remote throughput change: -50.00%") != NULL);
    free(text);
    assert(fclose(stream) == 0);
}

static void test_unavailable_report(void)
{
    numalab_benchmark_result_t local = make_result(0, 0.125, 65536.0);
    numalab_report_case_t local_case = {
        .status = NUMALAB_STATUS_OK,
        .node_id_known = true,
        .node_id = 0,
        .benchmark = &local};
    numalab_report_case_t remote_case = {
        .status = NUMALAB_STATUS_NOT_SUPPORTED,
        .error_code = ENODEV};
    numalab_error_t error;
    numalab_status_t status;
    FILE *stream = tmpfile();
    char *text;

    assert(stream != NULL);
    status = numalab_report_benchmark(stream, 3, 0, &local_case, &remote_case,
                                      &error);
    assert(status == NUMALAB_STATUS_OK);
    text = read_report(stream);
    assert(strstr(text,
                  "Status: unavailable (NUMA operation is not supported, "
                  "error 19)") != NULL);
    assert(strstr(text, "Comparison: unavailable; both verified cases are "
                        "required.") != NULL);
    free(text);
    assert(fclose(stream) == 0);
}

static void test_rejects_unverified_report(void)
{
    numalab_benchmark_result_t local = make_result(0, 0.125, 65536.0);
    numalab_report_case_t local_case = {
        .status = NUMALAB_STATUS_OK,
        .node_id_known = true,
        .node_id = 0,
        .benchmark = &local};
    numalab_report_case_t remote_case = {
        .status = NUMALAB_STATUS_NOT_SUPPORTED};
    numalab_error_t error;
    numalab_status_t status;
    FILE *stream = tmpfile();

    assert(stream != NULL);
    local.placement_matches = false;
    status = numalab_report_benchmark(stream, 3, 0, &local_case, &remote_case,
                                      &error);
    assert(status == NUMALAB_STATUS_INVALID_ARGUMENT);
    assert(error.error_code == EINVAL);
    assert(ftell(stream) == 0);
    assert(fclose(stream) == 0);
}

int main(void)
{
    test_measured_report();
    test_unavailable_report();
    test_rejects_unverified_report();
    puts("test_report: PASS");
    return EXIT_SUCCESS;
}
