#include "hardware/m68k_driver.h"
#include "hardware/audio_bus.h"
#include <array>
#include <cstdint>
#include <iostream>
#include <exception>
int main(){
    std::cerr << "[68K-TEST] Entered main" << std::endl;
    try {
    // Synthetic boot vectors: SP=$00FFFE00, PC=$00000200.
    std::array<uint8_t,4096> rom{};
    rom[0]=0;rom[1]=0xFF;rom[2]=0xFE;rom[3]=0x00;
    rom[4]=0;rom[5]=0;rom[6]=2;rom[7]=0;
    rom[0x200]=0x4E;rom[0x201]=0x75; // RTS
    std::cerr << "[68K-TEST] Synthetic ROM prepared" << std::endl;
    mda::SoundBus bus;
    std::cerr << "[68K-TEST] SoundBus constructed; constructing Musashi" << std::endl;
    // A Stop -> Play cycle must destroy the previous 68000 driver before
    // constructing its successor.  Direct in-session song changes are tested
    // separately by the ROM stream tests.
    for(int pass=0; pass<2; ++pass){
      mda::M68KDriver cpu(bus);
      std::cerr << "[68K-TEST] Musashi instance " << pass+1 << " constructed; loading ROM and resetting" << std::endl;
      cpu.load(rom.data(),rom.size());
      std::cerr << "[68K-TEST] Musashi reset complete; PC=" << std::hex << cpu.pc() << std::dec << std::endl;
      if(cpu.pc()!=0x200){std::cerr<<"Wrong reset PC\n";return 1;}
      if(!cpu.callSubroutine(0x200,50000)){
          std::cerr<<"Synthetic 68000 RTS did not return\n";return 2;
      }
    }
    std::cout<<"Musashi init, ROM reset vectors, RTS, and sequential instance recreation OK\n";
    return 0;
    } catch (const std::exception& e) {
        std::cerr << "[68K-TEST] C++ exception: " << e.what() << std::endl;
        return 3;
    } catch (...) {
        std::cerr << "[68K-TEST] Unknown C++ exception" << std::endl;
        return 4;
    }
}
