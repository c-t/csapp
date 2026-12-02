#include <assert.h>
#include <stdio.h>

#include "transpose.h"

int main(void)
{
    Matrix *source = matrix_create(5, 7);
    assert(source != NULL);
    matrix_fill(source);

    Matrix *naive = matrix_transpose_naive(source);
    assert(naive != NULL);

    for (size_t block_size = 1; block_size <= 8; block_size++)
    {
        Matrix *blocked = matrix_transpose_blocked(source, block_size);
        assert(blocked != NULL);
        assert(matrix_equals(blocked, naive));
        matrix_destroy(blocked);
    }

    matrix_destroy(naive);
    matrix_destroy(source);

    printf("test_blocked: PASS\n");
    return 0;
}
