#include "hardware/rom_catalog.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

// Standalone metadata scanner. Does NOT run the game's original driver.
int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: mda_sonic_music_scan <user-owned-sonic3.bin>\n";
        return 2;
    }
    std::ifstream input(argv[1], std::ios::binary);
    if (!input) {
        std::cerr << "Cannot open ROM.\n";
        return 2;
    }
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(input)), {});
    const auto catalog = mda::inspectRom(bytes);
    std::cout << "Game: " << catalog.overseasTitle << "\n"
              << "Profile: " << catalog.profile << "\n";
    if (!catalog.valid) {
        std::cerr << catalog.error << "\n";
        return 3;
    }
    if (catalog.family == mda::SonicRomFamily::Sonic3) {
        std::cout << "Discovery: " << catalog.discoveryMessage << "\n";
        if (!catalog.discoveredFromRom) return 4;
    } else {
        std::cout << "Warning: only Sonic 3 standalone currently has automated ROM-derived IDs.\n";
    }
    for (const auto& track: catalog.tracks) std::cout << track.label << '\n';
    std::cout << "Distinct entries: " << catalog.tracks.size() << "\n";
    return 0;
}
