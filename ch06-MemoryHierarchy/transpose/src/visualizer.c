#include <stdio.h>

#include "transpose.h"

void visualize_naive_access(size_t rows, size_t cols)
{
    printf("\nNaive Access Pattern\n");
    printf("====================================\n");

    for (size_t i = 0; i < rows; i++)
    {
        for (size_t j = 0; j < cols; j++)
        {
            printf("(%zu,%zu) ", i, j);
        }

        printf("\n");
    }
}

void visualize_blocked_access(size_t rows, size_t cols, size_t block_size)
{
    printf("\nBlocked Access Pattern (%zux%zu)\n", block_size, block_size);
    printf("====================================\n");

    for (size_t ii = 0; ii < rows; ii += block_size)
    {
        for (size_t jj = 0; jj < cols; jj += block_size)
        {
            printf("\n");
            printf("Block [%zu,%zu]\n", ii, jj);

            for (size_t i = ii; i < ii + block_size && i < rows; i++)
            {
                for (size_t j = jj; j < jj + block_size && j < cols; j++)
                {
                    printf("(%zu,%zu) ", i, j);
                }

                printf("\n");
            }
        }
    }
}