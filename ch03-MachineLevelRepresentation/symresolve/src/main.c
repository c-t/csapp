#include <stdio.h>

#include "symbols.h"

int main(int argc, char **argv)
{
    if (argc != 2)
    {
        fprintf(stderr, "Usage: %s <elf-file>\n", argv[0]);
        return 1;
    }

    if (load_symbols(argv[1]) != 0)
        return 1;

    print_symbols();
    free_symbols();

    return 0;
}