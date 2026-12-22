#pragma once
#include "rom_catalog.h"
#include <cstdint>
#include <string>
#include <vector>
#include <utility>

namespace mda {
struct SfxEntry { uint8_t command; std::string label; };
// The candidate ranges are exposed for manual sound-driver inspection.
// This catalog makes NO assertion about the name, behavior or validity of
// an individual command in every ROM revision. Never send music/fade commands.
inline std::vector<SfxEntry> candidateSoundEffects(SonicRomFamily family) {
    unsigned first=0, last=0;
    switch(family) {
      case SonicRomFamily::Sonic1: first=0xA0;last=0xCF;break;
      case SonicRomFamily::Sonic2: first=0xA0;last=0xDF;break;
      case SonicRomFamily::Sonic3: first=0x33;last=0xDF;break;
      case SonicRomFamily::Sonic3AndKnuckles: first=0x33;last=0xDF;break;
      default: return {};
    }
    const char* hex="0123456789ABCDEF";
    std::vector<SfxEntry> entries;
    entries.reserve(last-first+1);
    for (unsigned id=first;id<=last;++id) {
        std::string label="SFX candidate [$";
        label+=hex[id>>4]; label+=hex[id&15];label+="]";
        entries.push_back({static_cast<uint8_t>(id),std::move(label)});
    }
    return entries;
}
} // namespace mda
