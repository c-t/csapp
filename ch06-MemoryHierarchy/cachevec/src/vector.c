#include <stdio.h>
#include <stdlib.h>

#include "cachevec.h"

Vector *vector_create(size_t length)
{
    Vector *vector = malloc(sizeof(Vector));

    if (!vector)
    {
        return NULL;
    }

    vector->length = length;
    vector->data = malloc(length * sizeof(double));

    if (!vector->data)
    {
        free(vector);
        return NULL;
    }

    return vector;
}

void vector_destroy(Vector *vector)
{
    if (!vector)
    {
        return;
    }

    free(vector->data);
    free(vector);
}

void vector_fill(Vector *vector)
{
    for (size_t i = 0; i < vector->length; i++)
    {
        vector->data[i] = (double)(i + 1);
    }
}

void vector_print(const Vector *vector)
{
    printf("Vector (%zu)\n", vector->length);
    printf("====================\n");

    for (size_t i = 0; i < vector->length; i++)
    {
        printf("%.2f ", vector->data[i]);
    }

    printf("\n");
}

Vector *vector_add(const Vector *a, const Vector *b)
{
    if (!a || !b)
    {
        return NULL;
    }

    if (a->length != b->length)
    {
        return NULL;
    }

    Vector *result = vector_create(a->length);

    if (!result)
    {
        return NULL;
    }

    for (size_t i = 0; i < a->length; i++)
    {
        result->data[i] = a->data[i] + b->data[i];
    }

    return result;
}

void vector_scale(Vector *vector, double scalar)
{
    if (!vector)
    {
        return;
    }

    for (size_t i = 0; i < vector->length; i++)
    {
        vector->data[i] *= scalar;
    }
}

double vector_dot(const Vector *a, const Vector *b)
{
    if (!a || !b)
    {
        return 0.0;
    }

    if (a->length != b->length)
    {
        return 0.0;
    }

    double sum = 0.0;

    for (size_t i = 0; i < a->length; i++)
    {
        sum += a->data[i] * b->data[i];
    }

    return sum;
}