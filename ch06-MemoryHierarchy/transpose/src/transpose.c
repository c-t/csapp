#include <stdio.h>

#include "transpose.h"

int main(void)
{
    Matrix *matrix = matrix_create(4, 4);

    if (!matrix)
    {
        fprintf(stderr, "Failed to create matrix\n");

        return 1;
    }

    matrix_fill(matrix);

    printf("transpose - Matrix Transpose Optimizer\n");
    printf("Version: %s\n\n", TRANSPOSE_VERSION);

    matrix_print(matrix);
    matrix_destroy(matrix);

    return 0;
}