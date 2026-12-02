#include <assert.h>

#include "tlbsim.h"

int main(void)
{
    tlb_t tlb;
    initialize_tlb(&tlb);

    assert(insert_translation(&tlb, 0x123, 0x45) == 0);

    uint64_t frame = 0;
    assert(tlb_lookup(&tlb, 0x123, &frame) == 1);
    assert(frame == 0x45);

    assert(tlb_lookup(&tlb, 0x456, &frame) == 0);

    return 0;
}
