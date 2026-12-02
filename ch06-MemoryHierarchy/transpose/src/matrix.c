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

Matrix *matrix_transpose_naive(const Matrix *src)
{
    Matrix *dst = matrix_create(src->cols, src->rows);

    if (!dst)
    {
        return NULL;
    }

    for (size_t r = 0; r < src->rows; r++)
    {
        for (size_t c = 0; c < src->cols; c++)
        {
            dst->data[c * dst->cols + r] = src->data[r * src->cols + c];
        }
    }

    return dst;
}

int matrix_equals(const Matrix *a, const Matrix *b)
{
    if (a->rows != b->rows || a->cols != b->cols)
    {
        return 0;
    }

    size_t total = a->rows * a->cols;

    for (size_t i = 0; i < total; i++)
    {
        if (a->data[i] != b->data[i])
        {
            return 0;
        }
    }

    return 1;
}

Matrix *matrix_transpose_blocked(const Matrix *src, size_t block_size)
{
    Matrix *dst = matrix_create(src->cols, src->rows);

    if (!dst)
    {
        return NULL;
    }

    for (size_t ii = 0; ii < src->rows; ii += block_size)
    {
        for (size_t jj = 0; jj < src->cols; jj += block_size)
        {
            size_t i_end = (ii + block_size < src->rows) ? ii + block_size : src->rows;
            size_t j_end = (jj + block_size < src->cols) ? jj + block_size : src->cols;

            for (size_t i = ii; i < i_end; i++)
            {
                for (size_t j = jj; j < j_end; j++)
                {
                    dst->data[j * dst->cols + i] = src->data[i * src->cols + j];
                }
            }
        }
    }

    return dst;
}