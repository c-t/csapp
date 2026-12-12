#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/falseshare.h"

static void test_report_contents(void)
{
    const falseshare_analysis_result_t results[] = {
        {1, 1000, 2000, 100000000.0L, 50000000.0L, 0.5L, 1.0L, 1.0L},
        {2, 1000, 1000, 200000000.0L, 200000000.0L, 1.0L, 1.0L, 2.0L}};
    char content[4096];
    falseshare_error_t error;
    FILE *output = tmpfile();
    size_t bytes_read;

    assert(output != NULL);
    assert(falseshare_write_report(output, 100, 5, results, 2, &error) ==
           FALSESHARE_STATUS_OK);
    assert(fseek(output, 0, SEEK_SET) == 0);
    bytes_read = fread(content, 1, sizeof(content) - 1, output);
    assert(!ferror(output));
    assert(bytes_read < sizeof(content) - 1);
    content[bytes_read] = '\0';

    assert(strstr(content, "FalseShare Comparative Benchmark Report") != NULL);
    assert(strstr(content, "Workers tested: 1 2") != NULL);
    assert(strstr(content, "Increments per worker: 100") != NULL);
    assert(strstr(content, "0.500") != NULL);
    assert(strstr(content, "values above 1 favor padding") != NULL);
    assert(strstr(content, "not hardware detection") != NULL);

    assert(fclose(output) == 0);
}

static void test_invalid_report_inputs(void)
{
    const falseshare_analysis_result_t results[] = {
        {1, 1000, 1000, 100000000.0L, 100000000.0L, 1.0L, 1.0L, 1.0L}};
    falseshare_error_t error;

    assert(falseshare_write_report(NULL, 100, 5, results, 1, &error) ==
           FALSESHARE_STATUS_INVALID_ARGUMENT);
    assert(falseshare_write_report(stdout, 0, 5, results, 1, &error) ==
           FALSESHARE_STATUS_INVALID_ARGUMENT);
    assert(falseshare_write_report(stdout, 100, 5, results, 0, &error) ==
           FALSESHARE_STATUS_INVALID_ARGUMENT);
}

int main(void)
{
    test_report_contents();
    test_invalid_report_inputs();
    puts("test_report: PASS");
    return EXIT_SUCCESS;
}
