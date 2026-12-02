#include <assert.h>
#include <math.h>

#include "bwbench.h"

int main(void)
{
    const size_t gib = 1024 * 1024 * 1024;

    assert(calculate_bandwidth(gib, 1.0) == 1.0);
    assert(calculate_bandwidth(gib, 0.5) == 2.0);
    assert(calculate_bandwidth(gib, 0.0) == 0.0);
    assert(calculate_bandwidth(gib, -1.0) == 0.0);

    return 0;
}
