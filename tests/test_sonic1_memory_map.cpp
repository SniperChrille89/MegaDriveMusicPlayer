#include "hardware/sonic1_memory_map.h"
#include <cassert>
#include <iostream>
#include <vector>
int main(){
 mda::SoundBus sound;
 mda::Sonic1MemoryMap m(sound);
 std::vector<uint8_t> rom(4096,0);
 rom[0]=0x12;rom[1]=0x34;
 m.setRom(rom.data(),rom.size());
 assert(m.read16(0)==0x1234 && m.read32(0)==0x12340000);
 m.write32(0xff0010,0xdeadbeef);
 assert(m.read32(0xe00010)==0xdeadbeef);
 assert(m.mainRamRead(0x10)==0xde);
 m.write8(0xff0011,0x42);
 assert(m.read8(0xe00011)==0x42);
 m.write16(0xa11100,0x0100);
 assert(m.z80BusRequested() && m.read16(0xa11100)==0);
 m.write16(0xa11200,0x0000);
 assert(m.z80ResetAsserted());
 m.write16(0xa11200,0x0100);
 assert(!m.z80ResetAsserted());
 // Actual 68K sound ports; FM and PSG writes must reach shared SoundBus.
 m.write8(0xa04000,0x22);
 m.write8(0xa04001,0x08);
 m.write8(0xc00011,0x9f);
 assert(sound.trace().size()==3);
 assert(sound.trace()[0].chip==mda::Chip::YM2612);
 assert(sound.trace()[0].port==0 && sound.trace()[0].value==0x22);
 assert(sound.trace()[1].port==1 && sound.trace()[1].value==0x08);
 assert(sound.trace()[2].chip==mda::Chip::PSG);
 m.reset();
 assert(m.mainRamRead(0x10)==0 && !m.z80BusRequested());
 std::cout<<"Sonic 1 sound-facing 68000 RAM and MMIO mapping PASS\n";
}
