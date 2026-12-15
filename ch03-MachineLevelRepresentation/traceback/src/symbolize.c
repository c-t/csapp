#include <stdio.h>
#include <stdint.h>
#include <dlfcn.h>

#include "symbolize.h"

void symbolize_address(uint64_t address)
{
    Dl_info info;

    if (dladdr((void *)address, &info) &&
        info.dli_sname)
    {
        printf("%s", info.dli_sname);
    }
    else
    {
        printf("0x%016lx", address);
    }
}