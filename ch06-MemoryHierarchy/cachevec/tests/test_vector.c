#include <assert.h>
#include <stdio.h>

#include "cachevec.h"

int main(void)
{
    Vector *a = vector_create(4);
    Vector *b = vector_create(4);

    assert(a != NULL);
    assert(b != NULL);

    vector_fill(a);
    vector_fill(b);

    Vector *sum = vector_add(a, b);
    assert(sum != NULL);

    for (size_t i = 0; i < sum->length; i++)
    {
        assert(sum->data[i] == 2.0 * (double)(i + 1));
    }

    vector_scale(a, 2.0);
    assert(a->data[0] == 2.0);
    assert(a->data[3] == 8.0);

    assert(vector_dot(a, b) == 60.0);
    assert(calculate_bandwidth(1024 * 1024 * 1024, 1.0) == 1.0);
    assert(calculate_bandwidth(1024 * 1024 * 1024, 0.0) == 0.0);

    Vector *wrong_size = vector_create(3);
    assert(wrong_size != NULL);
    assert(vector_add(a, wrong_size) == NULL);

    vector_destroy(wrong_size);
    vector_destroy(sum);
    vector_destroy(a);
    vector_destroy(b);

    printf("test_vector: PASS\n");
    return 0;
}
