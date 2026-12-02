#include <assert.h>
#include <stdio.h>

#include "transpose.h"

int main(void)
{
    Matrix *source = matrix_create(3, 4);
    assert(source != NULL);

    int values[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
    for (size_t i = 0; i < 12; i++)
    {
        source->data[i] = values[i];
    }

    Matrix *expected = matrix_create(4, 3);
    assert(expected != NULL);

    int transposed[] = {1, 5, 9, 2, 6, 10, 3, 7, 11, 4, 8, 12};
    for (size_t i = 0; i < 12; i++)
    {
        expected->data[i] = transposed[i];
    }

    Matrix *naive = matrix_transpose_naive(source);
    Matrix *blocked = matrix_transpose_blocked(source, 2);

    assert(naive != NULL);
    assert(blocked != NULL);
    assert(matrix_equals(naive, expected));
    assert(matrix_equals(blocked, expected));

    matrix_destroy(blocked);
    matrix_destroy(naive);
    matrix_destroy(expected);
    matrix_destroy(source);

    printf("test_matrix: PASS\n");
    return 0;
}
