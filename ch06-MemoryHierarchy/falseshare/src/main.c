#include "../include/falseshare.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { DEMO_CONFIG_COUNT = 3, DEMO_TRIAL_COUNT = 5 };
static const size_t DEMO_WORKER_COUNTS[DEMO_CONFIG_COUNT] = {1, 2, 4};
static const uint64_t DEMO_ITERATIONS = UINT64_C(100000);

static int run_demo(void)
{
    falseshare_scaling_result_t results[DEMO_CONFIG_COUNT];
    falseshare_analysis_result_t analysis[DEMO_CONFIG_COUNT];
    falseshare_error_t error;
    falseshare_status_t status;

    status = falseshare_benchmark_scaling(
        DEMO_WORKER_COUNTS, DEMO_CONFIG_COUNT, DEMO_ITERATIONS,
        DEMO_TRIAL_COUNT, results, &error);
    if (status != FALSESHARE_STATUS_OK) {
        fprintf(stderr, "Unable to run benchmark: %s",
                falseshare_status_string(status));
        if (error.error_code != 0) {
            if (error.worker_index == SIZE_MAX) {
                fprintf(stderr, " (code %d)", error.error_code);
            } else {
                fprintf(stderr, " (worker %zu, code %d)", error.worker_index,
                        error.error_code);
            }
        }
        fputc('\n', stderr);
        return EXIT_FAILURE;
    }

    status = falseshare_analyze_scaling(results, DEMO_CONFIG_COUNT,
                                        DEMO_ITERATIONS, analysis, &error);
    if (status != FALSESHARE_STATUS_OK) {
        fprintf(stderr, "Unable to analyze benchmark: %s",
                falseshare_status_string(status));
        if (error.error_code != 0) {
            fprintf(stderr, " (code %d)", error.error_code);
        }
        fputc('\n', stderr);
        return EXIT_FAILURE;
    }

    status = falseshare_write_report(stdout, DEMO_ITERATIONS,
                                     DEMO_TRIAL_COUNT, analysis,
                                     DEMO_CONFIG_COUNT, &error);
    if (status != FALSESHARE_STATUS_OK) {
        fprintf(stderr, "Unable to write benchmark report: %s",
                falseshare_status_string(status));
        if (error.error_code != 0) {
            fprintf(stderr, " (code %d)", error.error_code);
        }
        fputc('\n', stderr);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

static int print_help(FILE *stream, const char *program_name)
{
    if (fprintf(stream,
                "FalseShare v%s\n"
                "Usage: %s [demo|help|version]\n\n"
                "Modes:\n"
                "  demo     Run the scaling benchmark and comparative report\n"
                "  help     Show this help message\n"
                "  version  Show the FalseShare version\n\n"
                "With no mode, FalseShare runs the demo.\n",
                FALSESHARE_VERSION, program_name) < 0 ||
        ferror(stream)) {
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

int main(int argc, char *argv[])
{
    if (argc == 1 || (argc == 2 && strcmp(argv[1], "demo") == 0)) {
        return run_demo();
    }

    if (argc == 2 && strcmp(argv[1], "help") == 0) {
        return print_help(stdout, argv[0]);
    }

    if (argc == 2 && strcmp(argv[1], "version") == 0) {
        if (printf("FalseShare v%s\n", FALSESHARE_VERSION) < 0 ||
            ferror(stdout)) {
            return EXIT_FAILURE;
        }
        return EXIT_SUCCESS;
    }

    (void)fprintf(stderr, "Invalid command or arguments.\n");
    (void)print_help(stderr, argv[0]);
    return EXIT_FAILURE;
}
