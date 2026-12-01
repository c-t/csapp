#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>

#include "misscope.h"

int load_trace(const char *filename, Trace *trace)
{
    FILE *fp = fopen(filename, "r");

    if (!fp)
    {
        perror("fopen");
        return -1;
    }

    trace->count = 0;

    while (!feof(fp))
    {
        char op;
        uint64_t addr;

        int result = fscanf(fp, " %c %" SCNx64, &op, &addr);

        if (result != 2)
        {
            continue;
        }

        if (trace->count >= MAX_ACCESSES)
        {
            fprintf(stderr, "Trace too large\n");
            fclose(fp);
            return -1;
        }

        trace->accesses[trace->count].type = op;
        trace->accesses[trace->count].address = addr;

        trace->count++;
    }

    fclose(fp);

    return 0;
}