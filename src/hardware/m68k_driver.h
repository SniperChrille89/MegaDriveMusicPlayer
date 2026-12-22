#pragma once
#include "sonic1_memory_map.h"
#include <cstddef>
#include <cstdint>
#include <vector>

namespace mda {
// Musashi backend bridge. An experiment for running raw 68000 sound drivers.
// Not yet a Mega Drive ROM loader or complete 68000 address map.
class M68KDriver {
public:
    explicit M68KDriver(SoundBus& bus);
    ~M68KDriver();
    void load(const uint8_t* data,size_t count);
    void reset();
    int runCycles(int cycles);
    uint32_t pc() const;
    uint32_t lastStopPc() const {return lastStopPc_;}
    bool acknowledgeDacBetweenFrames(){return memory_.acknowledgeDacBetweenFrames();}
    // Execute a real ROM 68000 subroutine without booting Sonic's entire game.
    // Returns false if its RTS is not reached inside the cycle budget.
    // Entry must come from a verified ROM-specific disassembly/locator.
    bool callSubroutine(uint32_t entry, uint32_t cycleBudget=200000);
    // Sonic 1 queues sound commands in the 68000 SMPS RAM at $FFF00A.
    void queueSound(uint8_t command);
    void queueSfx(uint8_t command);
    Sonic1MemoryMap& memory() { return memory_; }
    const Sonic1MemoryMap& memory() const { return memory_; }
    uint64_t cycles() const {return cycles_;}
    uint8_t read8(uint32_t address) const;
    uint16_t read16(uint32_t address) const;
    void write8(uint32_t address,uint8_t value);
    void write16(uint32_t address,uint16_t value);
private:
    SoundBus& bus_;
    Sonic1MemoryMap memory_;
    uint64_t cycles_=0;
    uint32_t lastStopPc_=0;
};
}
