#include <stdio.h>
#include <stdlib.h>

#include "transpose.h"

Matrix *matrix_create(size_t rows, size_t cols)
{
    Matrix *matrix = malloc(sizeof(Matrix));

    if (!matrix)
    {
        return NULL;
    }

    matrix->rows = rows;
    matrix->cols = cols;

    matrix->data = malloc(rows * cols * sizeof(int));

    if (!matrix->data)
    {
        free(matrix);
        return NULL;
    }

    return matrix;
}

void matrix_destroy(Matrix *matrix)
{
    if (!matrix)
    {
        return;
    }

    free(matrix->data);
    free(matrix);
}

void matrix_fill(Matrix *matrix)
{
    int value = 1;

    for (size_t r = 0; r < matrix->rows; r++)
    {
        for (size_t c = 0; c < matrix->cols; c++)
        {
            matrix->data[r * matrix->cols + c] = value++;
        }
    }
}

void matrix_print(const Matrix *matrix)
{
    printf("Matrix (%zux%zu)\n", matrix->rows, matrix->cols);
    printf("====================\n");

    for (size_t r = 0; r < matrix->rows; r++)
    {
        for (size_t c = 0; c < matrix->cols; c++)
        {
            printf("%4d ", matrix->data[r * matrix->cols + c]);
        }

        printf("\n");
    }
}