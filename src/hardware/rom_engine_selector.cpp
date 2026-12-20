#include "rom_engine_selector.h"
#include <stdexcept>

namespace mda {
RomEngineKind engineForFamily(SonicRomFamily family) noexcept {
    switch (family) {
        case SonicRomFamily::Sonic1: return RomEngineKind::Sonic1M68K;
        case SonicRomFamily::Sonic2:
        case SonicRomFamily::Sonic3:
        case SonicRomFamily::Sonic3AndKnuckles:
            return RomEngineKind::OriginalZ80;
        default: return RomEngineKind::Unsupported;
    }
}
RomEngineKind engineForRom(const std::vector<uint8_t>& rom) {
    return engineForFamily(inspectRom(rom).family);
}
const char* engineKindName(RomEngineKind kind) noexcept {
    switch(kind) {
        case RomEngineKind::Sonic1M68K: return "Sonic 1 / Motorola 68000";
        case RomEngineKind::OriginalZ80: return "Sonic 2/3/S3K / Original Z80";
        default: return "Unsupported ROM";
    }
}
std::shared_ptr<RomMusicStream> createRomMusicStream(
    const std::vector<uint8_t>& rom, uint8_t musicId, int region) {
    if(region!=50 && region!=60)
        throw std::invalid_argument("ROM audio region must be 50 or 60 Hz");
    switch(engineForRom(rom)) {
        case RomEngineKind::Sonic1M68K:
#ifdef MDA_SONIC1_ENGINE_AVAILABLE
            return std::make_shared<Sonic1MusicStream>(rom,musicId,region);
#else
            throw std::runtime_error("Sonic 1 engine is not available in this build");
#endif
        case RomEngineKind::OriginalZ80:
            return std::make_shared<Sonic3KStream>(rom,musicId,region);
        default:
            throw std::invalid_argument("ROM does not match a supported Sonic music driver");
    }
}
}
