#include <assert.h>
#include <stdio.h>

#include "misscope.h"

int main(void)
{
    Trace trace;

    assert(load_trace("samples/sample_trace.txt", &trace) == 0);
    assert(trace.count == 10);
    assert(trace.accesses[0].type == 'R');
    assert(trace.accesses[0].address == 0x1000);
    assert(trace.accesses[5].type == 'W');
    assert(trace.accesses[5].address == 0x2004);

    printf("test_parser: PASS\n");
    return 0;
}
