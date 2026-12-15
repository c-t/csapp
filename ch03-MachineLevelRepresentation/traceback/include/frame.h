#ifndef FRAME_H
#define FRAME_H

#include <stdint.h>

typedef struct StackFrame
{
    struct StackFrame *prev;
    uint64_t return_address;
} StackFrame;

#endif