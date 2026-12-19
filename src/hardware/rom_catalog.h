#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace mda {
enum class SonicRomFamily { Unknown, Sonic1, Sonic2, Sonic3, Sonic3AndKnuckles };
struct RomTrack { uint8_t command; std::string label; };
struct RomCatalog {
    std::string domesticTitle;
    std::string overseasTitle;
    std::string productCode;
    std::string region;
    std::string platform;
    std::string profile;
    SonicRomFamily family=SonicRomFamily::Unknown;
    bool hasSoundTestProfile=false;
    bool valid=false;
    std::string error;
    std::vector<RomTrack> tracks;
    bool discoveredFromRom=false;
    std::string discoveryMessage;

};
// File must be an uncompressed binary Mega Drive cartridge image (.bin/.md).
// Parser intentionally does not execute untrusted ROM code.
RomCatalog inspectRom(const std::vector<uint8_t>& data);
}
