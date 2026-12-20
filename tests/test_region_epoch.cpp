#include <cassert>
#include <cstdint>
// The region scheduler must anchor on absolute CPU cycle position when Hz
// changes, not reinterpret elapsed old-region frames at the new frequency.
int main(){
    constexpr uint64_t clock=3579545;
    uint64_t cycles=500000, frames=0, anchorFrame=0, anchorCycle=500000;
    auto frame=[&](int hz){++frames; const uint64_t next=anchorCycle+(frames-anchorFrame)*clock/hz;assert(next>cycles);cycles=next;};
    for(int i=0;i<120;++i)frame(60);
    const uint64_t after60=cycles;
    anchorFrame=frames;anchorCycle=cycles;
    frame(50);assert(cycles-after60>clock/51 && cycles-after60<clock/49);
    for(int i=0;i<50;++i)frame(50);
    anchorFrame=frames;anchorCycle=cycles;
    const uint64_t after50=cycles;frame(60);
    assert(cycles-after50>clock/61 && cycles-after50<clock/59);
    return 0;
}
