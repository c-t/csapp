#include <stdio.h>
#include "misscope.h"

int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    printf("misscope - Cache Miss Analyzer\n");
    printf("Version: %s\n", MISSCOPE_VERSION);

    return 0;
}