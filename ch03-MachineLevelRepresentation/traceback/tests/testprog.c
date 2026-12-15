#include "traceback.h"

void baz(void)
{
    tb_print();
}

void bar(void)
{
    baz();
}

void foo(void)
{
    bar();
}

int main(void)
{
    foo();

    return 0;
}