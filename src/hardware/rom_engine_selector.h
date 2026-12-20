#pragma once
#include "rom_audio.h"
#include "rom_catalog.h"
#include <memory>
#include <vector>

namespace mda {
// Each ROM is dispatched to exactly one execution backend. This is separate
// from the shared YM2612/PSG/DAC renderer and from the Windows controls.
enum class RomEngineKind { Unsupported, Sonic1M68K, OriginalZ80 };
RomEngineKind engineForFamily(SonicRomFamily family) noexcept;
RomEngineKind engineForRom(const std::vector<uint8_t>& rom);
const char* engineKindName(RomEngineKind engine) noexcept;

// Constructs the appropriate persistent music session. A recognized Sonic 1
// ROM must NEVER silently fall back to the Sonic 2/3 Z80 backend.
// May throw if a required CPU backend is not compiled or its initialization
// fails. Caller handles failure without replacing its current session.
std::shared_ptr<RomMusicStream> createRomMusicStream(
    const std::vector<uint8_t>& rom, uint8_t musicId, int region);
}
