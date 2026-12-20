#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
namespace mda {
struct Sonic1MusicTable {
    bool found=false;
    size_t tableOffset=0;
    unsigned validatedTracks=0;
    std::string message;
};
// Sonic 1 keeps the SMPS sequencer on the Motorola 68000. This identifies
// the 19-entry pointer table in a user-supplied ROM; it is NOT a player.
Sonic1MusicTable probeSonic1MusicTable(const std::vector<uint8_t>& rom);
}
