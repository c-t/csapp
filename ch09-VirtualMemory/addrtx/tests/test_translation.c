#include <assert.h>

#include "addrtx.h"

int main(void)
{
    address_info_t info;

    translate_address(0x123456789abcULL, &info);

    assert(info.virtual_address == 0x123456789abcULL);
    assert(info.vpn == 0x123456789);
    assert(info.offset == 0xabc);

    translate_address(PAGE_SIZE, &info);
    assert(info.vpn == 1);
    assert(info.offset == 0);

    return 0;
}
