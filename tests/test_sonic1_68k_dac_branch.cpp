// v0.77: execute the real Sonic 1 BTST/BEQ/BRA decision on Musashi.
// This synthetic ROM contains NO copyrighted game data.
#include "hardware/m68k_driver.h"
#include "hardware/audio_bus.h"
#include <array>
#include <iostream>
int main() {
    std::array<uint8_t,4096> rom{};
    // Reset initial SP and PC.
    rom[0]=0x00;rom[1]=0xFF;rom[2]=0xFE;rom[3]=0x00;
    rom[4]=0;rom[5]=0;rom[6]=2;rom[7]=0;
    // $0200: BTST #7,$A01FFD
    // $0208: BEQ.s $020C (driver ready)
    // $020A: BRA.s $0200 (DAC busy: retry)
    // $020C: RTS
    constexpr unsigned char instructions[]={0x08,0x39,0x00,0x07,0x00,0xA0,0x1F,0xFD,0x67,0x02,0x60,0xF4,0x4E,0x75};
    for(size_t i=0;i<sizeof(instructions);++i)rom[0x200+i]=instructions[i];
    mda::SoundBus sound;
    mda::M68KDriver cpu(sound);
    cpu.load(rom.data(),rom.size());
    if(cpu.read8(0xA01FFD)&0x80){std::cerr<<"DAC must start ready (bit 7 clear)\n";return 1;}
    if(!cpu.callSubroutine(0x200,50000)){
        std::cerr<<"Sonic 1-style BTST #7 / BEQ did not reach RTS with DAC ready\n";
        return 2;
    }
    std::cout<<"Sonic 1 DAC-ready branch executes and returns on Musashi\n";
    return 0;
}
