#include <assert.h>
#include <stdint.h>
#include <string.h>

#include "demangle.h"
#include "symbols.h"

int main(void)
{
    assert(load_symbols("build/testprog") == 0);

    const Symbol *foo = resolve_address(0x1149);
    assert(foo != NULL);
    assert(strcmp(foo->name, "foo") == 0);

    const Symbol *bar = resolve_address(0x115d);
    assert(bar != NULL);
    assert(strcmp(bar->name, "bar") == 0);

    const Symbol *main_symbol = resolve_address(0x116f);
    assert(main_symbol != NULL);
    assert(strcmp(main_symbol->name, "main") == 0);

    assert(resolve_address(0x2000) == NULL);
    free_symbols();

    assert(load_symbols("build/testcpp") == 0);

    const Symbol *square_int = resolve_address(0x22c9);
    assert(square_int != NULL);
    assert(strcmp(square_int->name, "square(int)") == 0);

    const Symbol *calculator = resolve_address(0x257a);
    assert(calculator != NULL);
    assert(strcmp(calculator->name, "Math::Calculator::add(int, int)") == 0);

    assert(strcmp(demangle_symbol("_Z6squarei"), "square(int)") == 0);

    free_symbols();

    assert(load_symbols("build/missing-test-fixture") != 0);

    return 0;
}
