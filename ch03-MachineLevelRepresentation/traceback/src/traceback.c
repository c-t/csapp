#include <stdio.h>

#include "frame.h"
#include "traceback.h"

void tb_print(void)
{
    StackFrame *frame;
    frame = (StackFrame *)__builtin_frame_address(0);
	
    int depth = 0;

    while (frame && depth < 64)
    {
        printf("Frame %d: 0x%016lx\n", depth, frame->return_address);
        frame = frame->prev;
        depth++;
    }
}