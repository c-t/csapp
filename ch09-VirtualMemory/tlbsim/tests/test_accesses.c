#include <assert.h>

#include "tlbsim.h"

int main(void)
{
    tlb_t tlb;
    initialize_tlb(&tlb);

    fifo_insert(&tlb, 0xAAA, 0x100, 0);
    fifo_insert(&tlb, 0xBBB, 0x200, 0);
    fifo_insert(&tlb, 0xCCC, 0x300, 0);
    fifo_insert(&tlb, 0xDDD, 0x400, 0);

    assert(tlb.entries[0].vpn == 0xAAA);
    assert(tlb.entries[1].vpn == 0xBBB);
    assert(tlb.entries[2].vpn == 0xCCC);
    assert(tlb.entries[3].vpn == 0xDDD);

    return 0;
}
