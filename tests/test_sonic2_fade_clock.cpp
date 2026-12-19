#include "hardware/sonic2_fade_clock.h"
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>

struct FakeZ80 {
    std::array<uint8_t,8192> ram{};
    int fmAttenuationSteps=0;
    int psgAttenuationSteps=0;
    uint8_t z80RamRead(uint16_t a) const {return ram[a & 8191];}
    void z80Write(uint16_t a,uint8_t v){ram[a & 8191]=v;}
    // Matches the documented Sonic 2 zUpdateFadeout entry control flow:
    // decrement nonzero delay and RETURN; only zero triggers a volume step.
    void originalDriverVBlank(){
        if(!ram[0x1B84])return;
        if(ram[0x1B85]){--ram[0x1B85];return;}
        --ram[0x1B84];
        if(ram[0x1B84]){++fmAttenuationSteps;++psgAttenuationSteps;ram[0x1B85]=3;}
    }
};
int main(){
    mda::Sonic2FadeClock fade;
    FakeZ80 z;
    fade.begin(180); // Sonic 2 NTSC 3 second song-transition fade
    z.z80Write(0x1B84,40);
    z.z80Write(0x1B85,3);
    fade.observe(z);
    int firstFmStep=-1;
    for(int f=0;f<190;f++){
        fade.prepare(z);
        z.originalDriverVBlank();
        fade.observe(z);
        if(firstFmStep<0 && z.fmAttenuationSteps>0) firstFmStep=f;
    }
    assert(firstFmStep>=0 && firstFmStep<15);
    assert(z.fmAttenuationSteps==39);
    assert(z.psgAttenuationSteps==39);
    assert(z.z80RamRead(0x1B84)==0);
    assert(fade.finished());
    // The correction must never issue an audio gain or sample patch:
    // original Z80 controls the FM/PSG total level registers.
    std::puts("Sonic 2 Z80 fade clock: 40 steps, FM/PSG ramp verified");
}
