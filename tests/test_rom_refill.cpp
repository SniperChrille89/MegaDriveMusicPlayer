#include "hardware/rom_refill.h"
#include <cassert>
int main() {
    constexpr uint64_t horizon=2646;
    assert(!mda::needsRomRefill(12000,5000,horizon));
    assert(mda::needsRomRefill(12000,11000,horizon));
    // Regression: Stop -> drained audio -> new song needs more Z80 frames.
    assert(mda::needsRomRefill(12000,12000,horizon));
    assert(mda::needsRomRefill(12000,12001,horizon));
    return 0;
}
