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
 // Stock 68k SMPS queue byte; must survive bus interactions and Z80 reset.
 m.write8(0xfff00a,0x81);
 assert(m.read8(0xfff00a)==0x81 && m.read8(0xeff00a)==0x81);
 // YM second port is essential for all six FM channels.
 m.write8(0xa04002,0xa4);m.write8(0xa04003,0x42);
 assert(sound.trace().size()==5 && sound.trace()[3].port==2 && sound.trace()[4].port==3);
 m.reset();
 assert(m.mainRamRead(0x10)==0 && !m.z80BusRequested());
 // Exact Sonic 1 SMPS bootstrap condition; $FFF009 must be $80, not zero.
 assert(m.read8(0xfff009)==0);
 m.initializeSoundDriverIdle();
 assert(m.read8(0xfff009)==0x80);
 // The original Sonic 1 FM writer tests bit 7 of $A04000 after a
 // register-address write. In an audio-only engine the busy flag must
 // be ready (0), NOT the previous latched address ($B4, $A4, etc.).
 m.write8(0xa04000,0xB4);
 assert(m.read8(0xa04000)==0);
 assert(m.read8(0xa04001)==0);
 m.write8(0xa04002,0xA4);
 assert(m.read8(0xa04002)==0);
 // No real sound write may be lost by emulating a ready status read.
 const size_t countAfterStatus=sound.trace().size();
 m.write8(0xa04001,0xC0);
 assert(sound.trace().size()==countAfterStatus+1);
 assert(sound.trace().back().chip==mda::Chip::YM2612);
 assert(sound.trace().back().port==1 && sound.trace().back().value==0xC0);
 // The stock Sonic 1 entry checks BTST #7,$A01FFD then BEQ.S into
 // .driverinput. The clear bit is required; set bit would retry forever.
 sound.z80Write(0x1ffd,0x80); // emulate DAC busy from earlier cycle
 m.initializeSoundDriverIdle();
 assert((m.read8(0xa01ffd)&0x80)==0);
 assert((sound.z80Read(0x1ffd)&0x80)==0);
 // The sound-only engine must service Z80 DAC busy between frames,
 // otherwise the original 68K driver can enter the busy retry loop.
 sound.z80Write(0x1ffd,0xF5);
 assert(m.acknowledgeDacBetweenFrames());
 assert(sound.z80Read(0x1ffd)==0x75); // preserve all status bits except bit 7
 assert(!m.acknowledgeDacBetweenFrames());
 assert(m.read8(0xeff009)==0x80);
 m.write8(0xfff00a,0x81);
 assert(m.read16(0xfff009)==0x8081);
 std::cout<<"Sonic 1 sound-facing 68000 RAM and MMIO mapping PASS\n";
}
