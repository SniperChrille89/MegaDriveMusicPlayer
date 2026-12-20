#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
namespace mda {
struct Sonic1SoundEntry {
  bool found=false;
  uint32_t update=0;
  unsigned callSites=0;
  std::string explanation;
};
// Strictly verify original 68000 UpdateMusic against instructions in the
// supplied cartridge. Not a fixed-offset assumption and not a ROM patch.
Sonic1SoundEntry locateSonic1SoundEntry(const std::vector<uint8_t>& rom);
}
