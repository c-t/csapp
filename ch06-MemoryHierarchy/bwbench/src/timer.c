#include <time.h>

#include "bwbench.h"

double bwbench_now(void)
{
    return (double)clock() / CLOCKS_PER_SEC;
}
