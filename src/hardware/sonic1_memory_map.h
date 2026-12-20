#pragma once
#include "audio_bus.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>
namespace mda {
// Minimal 68000 address map for Sega's stock Sonic 1 SMPS driver.
// This models driver-facing devices only; NOT a Genesis/VDP emulator.
class Sonic1MemoryMap {
public:
 explicit Sonic1MemoryMap(SoundBus& bus):bus_(bus){}
 void setRom(const uint8_t* data,size_t count);
 void reset();
 // Sonic 1 sound RAM is cleared by the game and $FFF009 is then seeded
 // with $80 (no pending sound). Without this, queued music never starts.
 void initializeSoundDriverIdle();
 // Audio-only DAC stand-in: emulate the Z80 acknowledging completion between VBlanks.
 // The full sample-accurate Z80 DAC engine still needs implementation.
 bool acknowledgeDacBetweenFrames();
 size_t romSize() const {return rom_.size();}
 uint8_t read8(uint32_t address) const;
 uint16_t read16(uint32_t address) const;
 uint32_t read32(uint32_t address) const;
 void write8(uint32_t address,uint8_t value);
 void write16(uint32_t address,uint16_t value);
 void write32(uint32_t address,uint32_t value);
 bool z80BusRequested() const{return z80BusRequested_;}
 bool z80ResetAsserted() const{return z80ResetAsserted_;}
 uint8_t mainRamRead(uint16_t offset) const {return mainRam_[offset];}
 void mainRamWrite(uint16_t offset,uint8_t value){mainRam_[offset]=value;}
private:
 SoundBus& bus_;
 std::vector<uint8_t> rom_;
 std::array<uint8_t,65536> mainRam_{};
 bool z80BusRequested_=false;
 bool z80ResetAsserted_=false;
};
}
