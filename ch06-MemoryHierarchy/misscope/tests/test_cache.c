#include <assert.h>
#include <stdio.h>

#include "misscope.h"

int main(void)
{
    Cache cache;
    cache_init(&cache);

    assert(cache_access(&cache, 0x1000) == 0);
    assert(cache_access(&cache, 0x1004) == 1);
    assert(cache_access(&cache, 0x1008) == 1);
    assert(cache_access(&cache, 0x2000) == 0);

    assert(cache.accesses == 4);
    assert(cache.hits == 2);
    assert(cache.misses == 2);

    printf("test_cache: PASS\n");
    return 0;
}
