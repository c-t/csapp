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