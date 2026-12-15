#include <stdio.h>

#include "frame.h"
#include "traceback.h"
#include "symbolize.h"

void tb_print(void)
{
    StackFrame *frame;
    frame = (StackFrame *)__builtin_frame_address(0);
	
    int depth = 0;

    while (frame && depth < 64)
    {
        printf("Frame %d: ", depth);
		symbolize_address(frame->return_address);
		printf("\n");
        frame = frame->prev;
        depth++;
    }
}