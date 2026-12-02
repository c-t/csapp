#include <assert.h>
#include <stdint.h>
#include <string.h>

#include "bwbench.h"

int main(void)
{
    const size_t elements = 1024;

    BenchmarkResult read = sequential_read_benchmark(elements);
    assert(read.name != NULL);
    assert(strcmp(read.name, "Sequential Read") == 0);
    assert(read.bytes_processed == elements * sizeof(uint64_t));

    BenchmarkResult write = sequential_write_benchmark(elements);
    assert(write.name != NULL);
    assert(strcmp(write.name, "Sequential Write") == 0);
    assert(write.bytes_processed == elements * sizeof(uint64_t));

    BenchmarkResult readwrite = sequential_readwrite_benchmark(elements);
    assert(readwrite.name != NULL);
    assert(strcmp(readwrite.name, "Sequential Read/Write") == 0);
    assert(readwrite.bytes_processed == elements * sizeof(uint64_t) * 2);

    BenchmarkResult stride = stride_benchmark(elements, 16);
    assert(stride.name != NULL);
    assert(strcmp(stride.name, "Stride 16") == 0);
    assert(stride.bytes_processed == (elements / 16) * sizeof(uint64_t));

    BenchmarkResult copy = memcpy_benchmark(elements);
    assert(copy.name != NULL);
    assert(strcmp(copy.name, "memcpy") == 0);
    assert(copy.bytes_processed == elements * sizeof(uint64_t) * 2);

    BenchmarkResult random = random_read_benchmark(elements);
    assert(random.name != NULL);
    assert(strcmp(random.name, "Random Read") == 0);
    assert(random.bytes_processed == elements * sizeof(uint64_t));

    return 0;
}
