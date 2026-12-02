#include <stdio.h>

#include "cachevec.h"

int main(void)
{
    Vector *vector = vector_create(8);

    if (!vector)
    {
        fprintf(stderr, "Failed to create vector\n");
        return 1;
    }

    vector_fill(vector);

    printf("cachevec - Cache Aware Vector Toolkit\n");
    printf("Version: %s\n\n", CACHEVEC_VERSION);

    vector_print(vector);
    vector_destroy(vector);

    return 0;
}