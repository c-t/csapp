#include <stdio.h>

int foo(void)
{
    return 100;
}

int bar(void)
{
    return foo() + 1;
}

int main(void)
{
    printf("%d\n", bar());
    return 0;
}