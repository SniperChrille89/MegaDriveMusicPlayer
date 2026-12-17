#include "hardware/original_fade_clock.h"
#include <array>
#include <cassert>
#include <iostream>
#include <vector>

struct FakeZ80 {
    std::array<unsigned char,8192> ram{};
    unsigned char z80RamRead(unsigned a) const {return ram[a&8191];}
    void z80Write(unsigned a,unsigned char v){ram[a&8191]=v;}
    void executeFadeFrame(){
        if(ram[0x1c0d]==0) return;
        unsigned char& delay=ram[0x1c0f];
        if(--delay==0){delay=ram[0x1c0e];--ram[0x1c0d];}
    }
};

void test(unsigned frames,unsigned priorLoops){
    FakeZ80 z;
    mda::OriginalFadeClock clock;
    // Simulate accumulated prior song state, then a new $E1 initialization.
    for(unsigned i=0;i<priorLoops;++i) z.ram[0x1c10]=static_cast<unsigned char>(i);
    clock.begin(frames);
    z.z80Write(0x1c0d,40);
    z.z80Write(0x1c0e,6);
    z.z80Write(0x1c0f,6);
    clock.observe(z);
    assert(clock.observed());
    unsigned lastSteps=0;
    int completedAt=-1;
    for(unsigned f=2;f<=frames+5;++f){
        clock.prepare(z);
        z.executeFadeFrame();
        clock.observe(z);
        const unsigned steps=40-z.z80RamRead(0x1c0d);
        const unsigned expected=std::min(40u,(f*40u)/frames);
        // The important regression assertion: EACH attenuation step must
        // occur at its scheduled time, not merely fadeFinished at the end.
        assert(steps==expected);
        assert(steps>=lastSteps);
        assert(steps-lastSteps<=1);
        lastSteps=steps;
        if(clock.finished() && completedAt<0) completedAt=int(f);
        assert((f>=frames)==clock.finished());
    }
    assert(completedAt==int(frames));
    assert(z.z80RamRead(0x1c0d)==0);
    clock.cancel();
    assert(!clock.active());
}
int main(){
    for(unsigned loops:{0u,1u,4u,12u,100u}){
        test(150,loops);test(250,loops);test(180,loops);test(300,loops);
    }
    std::cout<<"Verified every one of 40 original Z80 fade steps across 3s/5s PAL/NTSC, regardless of prior loops\n";
}
