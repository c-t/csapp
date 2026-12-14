#include <stdio.h>

void print_shared_libraries(const char *elf_file)
{
    char cmd[512];

    snprintf(cmd, sizeof(cmd), "ldd %s", elf_file);

    FILE *fp = popen(cmd, "r");

    if (!fp)
        return;

    printf("\nShared Libraries\n");
    printf("-------------------------\n");

    char line[512];

    while (fgets(line, sizeof(line), fp))
    {
        printf("%s", line);
    }

    pclose(fp);
}