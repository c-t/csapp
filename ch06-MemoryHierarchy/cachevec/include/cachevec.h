#ifndef CACHEVEC_H
#define CACHEVEC_H

#include <stddef.h>

#define CACHEVEC_VERSION "0.1.0"

typedef struct
{
    size_t length;
    double *data;
} Vector;

Vector *vector_create(size_t length);
void vector_destroy(Vector *vector);
void vector_fill(Vector *vector);
void vector_print(const Vector *vector);

#endif