#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/massif.h"
#include "../include/massif_workload.h"

static int print_help(FILE *stream, const char *program_name)
{
    if (fprintf(stream,
                "Massif heap-usage profiler\n"
                "Usage: %s [demo|help]\n\n"
                "With no command, runs the deterministic demo profile.\n",
                program_name) < 0 ||
        ferror(stream) || fflush(stream) != 0 || ferror(stream)) {
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

static void print_error(const char *operation, massif_status_t status)
{
    fprintf(stderr, "%s: %s\n", operation, massif_status_string(status));
}

int main(int argc, char **argv)
{
    massif_tracker_t tracker;
    massif_status_t status;
    const char *program_name = argv[0];

    if (argc > 2 ||
        (argc == 2 && strcmp(argv[1], "demo") != 0 &&
         strcmp(argv[1], "help") != 0)) {
        fprintf(stderr, "Invalid command.\n");
        (void)print_help(stderr, program_name);
        return EXIT_FAILURE;
    }
    if (argc == 2 && strcmp(argv[1], "help") == 0) {
        return print_help(stdout, program_name);
    }

    status = massif_tracker_init(&tracker);
    if (status != MASSIF_STATUS_OK) {
        print_error("Unable to initialize profiler", status);
        return EXIT_FAILURE;
    }

    status = massif_run_demo_profile(&tracker);
    if (status != MASSIF_STATUS_OK) {
        print_error("Unable to run demo profile", status);
        massif_tracker_destroy(&tracker);
        return EXIT_FAILURE;
    }

    status = massif_write_report(stdout, &tracker);
    if (status != MASSIF_STATUS_OK) {
        print_error("Unable to write report", status);
        massif_tracker_destroy(&tracker);
        return EXIT_FAILURE;
    }

    massif_tracker_destroy(&tracker);
    return EXIT_SUCCESS;
}
