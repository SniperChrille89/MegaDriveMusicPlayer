#include "hardware/m68k_driver.h"
#include "hardware/audio_bus.h"
#include <array>
#include <cstdint>
#include <iostream>
int main(){
    // Synthetic boot vectors: SP=$00FFFE00, PC=$00000200.
    std::array<uint8_t,4096> rom{};
    rom[0]=0;rom[1]=0xFF;rom[2]=0xFE;rom[3]=0x00;
    rom[4]=0;rom[5]=0;rom[6]=2;rom[7]=0;
    rom[0x200]=0x4E;rom[0x201]=0x75; // RTS
    mda::SoundBus bus;
    mda::M68KDriver cpu(bus);
    cpu.load(rom.data(),rom.size());
    if(cpu.pc()!=0x200){std::cerr<<"Wrong reset PC\n";return 1;}
    if(!cpu.callSubroutine(0x200,50000)){
        std::cerr<<"Synthetic 68000 RTS did not return\n";return 2;
    }
    std::cout<<"Musashi init, ROM reset vectors, RTS trampoline OK\n";
    return 0;
}
