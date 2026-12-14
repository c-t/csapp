#include <stdio.h>
#include <stdlib.h>

#include "source_info.h"

int print_source_location(const char *elf_file, unsigned long address)
{
    char cmd[512];

    snprintf(cmd, sizeof(cmd), "addr2line -e %s %lx", elf_file, address);

    FILE *fp = popen(cmd, "r");

    if (!fp)
        return -1;

    char line[512];

    if (fgets(line, sizeof(line), fp))
    {
        printf("Source : %s", line);
    }

    pclose(fp);

    return 0;
}