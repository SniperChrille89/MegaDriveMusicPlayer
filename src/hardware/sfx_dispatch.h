#pragma once
#include "rom_catalog.h"
#include <cstdint>

namespace mda {
// Sound effects travel through the game's own sound-command input, not a
// second audio renderer. The original driver owns channel priority and return.
// The two Sonic 1 sound queues are in Motorola 68000 work RAM.
inline constexpr uint32_t sonic1MusicQueue = 0xfff00a;
inline constexpr uint32_t sonic1SfxQueue   = 0xfff00b;

// Sonic 2 queue-to-play is $1B88. The next byte is the driver's Queue0.
inline constexpr uint16_t sonic2MusicQueue = 0x1b88;
inline constexpr uint16_t sonic2SfxQueue   = 0x1b89;

// Sonic 3 and Sonic 3 & Knuckles have dedicated input mailboxes.
inline constexpr uint16_t sonic3MusicQueue = 0x1c0a;
inline constexpr uint16_t sonic3SfxQueue   = 0x1c0b;

inline constexpr bool isSfxId(SonicRomFamily family,uint8_t id) {
    switch(family) {
    case SonicRomFamily::Sonic1: return id>=0xa0 && id<=0xd0;
    case SonicRomFamily::Sonic2: return id>=0xa0 && id<=0xf0;
    case SonicRomFamily::Sonic3:
    case SonicRomFamily::Sonic3AndKnuckles: return id>=0x32 && id<=0xd8;
    default: return false;
    }
}
inline constexpr uint16_t z80SfxQueue(SonicRomFamily family) {
    return family==SonicRomFamily::Sonic2 ? sonic2SfxQueue : sonic3SfxQueue;
}
}
