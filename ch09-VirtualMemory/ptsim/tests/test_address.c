#include <stdio.h>
#include <assert.h>

#include "ptsim.h"

int global_var = 42;

int main()
{
	int stack_var = 10;
	printf("global	: %p\n", (void*)&global_var);
	printf("stack	: %p\n", (void*)&stack_var);

    page_indices_t indices;

    extract_indices(0x123456789abcULL, &indices);

    assert(indices.offset == 0xabc);
    assert(indices.pt == ((0x123456789abcULL >> 12) & 0x1ff));
    assert(indices.pd == ((0x123456789abcULL >> 21) & 0x1ff));
    assert(indices.pdpt == ((0x123456789abcULL >> 30) & 0x1ff));
    assert(indices.pml4 == ((0x123456789abcULL >> 39) & 0x1ff));

	return 0;
}
