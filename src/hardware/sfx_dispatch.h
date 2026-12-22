#pragma once
#include "rom_catalog.h"
#include <cstdint>
#include <string>
#include <vector>

namespace mda {
struct SfxEntry { uint8_t command; std::string label; };
// Verified names from Sonic Retro disassemblies and RSDK Origins audio tables.
// Unverified IDs remain addressable by hexadecimal code, never guessed.
inline const char* knownSfxName(SonicRomFamily family, unsigned id) {
  switch(family) {
    case SonicRomFamily::Sonic1:
      switch(id) {
        case 0xA0: return "Jump";
        case 0xA1: return "Lamppost";
        case 0xA3: return "Death";
        case 0xA4: return "Skid";
        case 0xA6: return "Hit Spikes";
        case 0xA7: return "Push Block";
        case 0xA8: return "Special Stage Goal";
        case 0xA9: return "Special Stage Item";
        case 0xAA: return "Splash";
        case 0xAC: return "Hit Boss";
        case 0xAD: return "Get Bubble";
        case 0xAE: return "Fireball";
        case 0xAF: return "Shield";
        case 0xB0: return "Saw";
        case 0xB1: return "Electric";
        case 0xB2: return "Drown Death";
        case 0xB3: return "Flamethrower";
        case 0xB4: return "Bumper";
        case 0xB5: return "Ring";
        case 0xB6: return "Spikes Move";
        case 0xB7: return "Rumbling";
        case 0xB9: return "Collapse";
        case 0xBA: return "Special Stage Glass";
        case 0xBB: return "Door";
        case 0xBC: return "Teleport";
        case 0xBD: return "Chain Stomp";
        case 0xBE: return "Roll";
        case 0xBF: return "Get Continue";
        case 0xC0: return "Basaran Flap";
        case 0xC1: return "Break Item";
        case 0xC2: return "Drown Warning";
        case 0xC3: return "Giant Ring";
        case 0xC4: return "Bomb";
        case 0xC5: return "Cash Register";
        case 0xC6: return "Ring Loss";
        case 0xC7: return "Chain Rising";
        case 0xC8: return "Burning";
        case 0xC9: return "Hidden Bonus";
        case 0xCA: return "Enter Special Stage";
        case 0xCB: return "Wall Smash";
        case 0xCC: return "Spring";
        case 0xCD: return "Switch";
        case 0xCE: return "Ring Left Speaker";
        case 0xCF: return "Signpost";
        case 0xD0: return "Waterfall";
        default: break;
      }
      break;
    case SonicRomFamily::Sonic2:
      switch(id) {
        case 0xA0: return "Jump";
        case 0xA1: return "Checkpoint";
        case 0xA2: return "Spike Switch";
        case 0xA3: return "Hurt";
        case 0xA4: return "Skidding";
        case 0xA5: return "Missile Dissolve";
        case 0xA6: return "Hurt by Spikes";
        case 0xA7: return "Sparkle";
        case 0xA8: return "Beep";
        case 0xA9: return "Bwoop";
        case 0xAA: return "Splash";
        case 0xAB: return "Swish";
        case 0xAC: return "Boss Hit";
        case 0xAD: return "Inhaling Bubble";
        case 0xAE: return "Arrow Firing / Lava Ball";
        case 0xAF: return "Shield";
        case 0xB0: return "Laser Beam";
        case 0xB1: return "Zap";
        case 0xB2: return "Drown";
        case 0xB3: return "Fire Burn";
        case 0xB4: return "Bumper";
        case 0xB5: return "Ring";
        case 0xB6: return "Spikes Move";
        case 0xB7: return "Rumbling";
        case 0xB9: return "Smash";
        case 0xBB: return "Door Slam";
        case 0xBC: return "Spindash Release";
        case 0xBD: return "Hammer";
        case 0xBE: return "Roll";
        case 0xBF: return "Continue Jingle";
        case 0xC0: return "Casino Bonus";
        case 0xC1: return "Explosion";
        case 0xC2: return "Water Warning";
        case 0xC3: return "Enter Giant Ring";
        case 0xC4: return "Boss Explosion";
        case 0xC5: return "Tally End";
        case 0xC6: return "Ring Spill";
        case 0xC8: return "Flamethrower";
        case 0xC9: return "Bonus";
        case 0xCA: return "Special Stage Entry";
        case 0xCB: return "Slow Smash";
        case 0xCC: return "Spring";
        case 0xCD: return "Blip";
        case 0xCE: return "Ring Left";
        case 0xCF: return "Signpost";
        case 0xD0: return "Casino Night Boss Zap";
        case 0xD3: return "Signpost 2P";
        case 0xD4: return "Oil Ocean Lid Pop";
        case 0xD5: return "Sliding Spike";
        case 0xD6: return "Casino Night Elevator";
        case 0xD7: return "Platform Knock";
        case 0xD8: return "Bonus Bumper";
        case 0xD9: return "Large Bumper";
        case 0xDA: return "Gloop";
        case 0xDB: return "Pre Arrow Firing";
        case 0xDC: return "Fire";
        case 0xDD: return "Arrow Stick";
        case 0xDE: return "Helicopter";
        case 0xDF: return "Super Transform";
        case 0xE0: return "Spindash Rev";
        case 0xE1: return "Rumbling 2";
        case 0xE2: return "Casino Night Launch";
        case 0xE3: return "Flipper";
        case 0xE4: return "Hill Top Lift Click";
        case 0xE5: return "Leaves";
        case 0xE6: return "Mega Mack Drop";
        case 0xE7: return "Drawbridge Move";
        case 0xE8: return "Quick Door Slam";
        case 0xE9: return "Drawbridge Down";
        case 0xEA: return "Laser Burst";
        case 0xEB: return "Scatter / Laser Floor";
        case 0xEC: return "Teleport";
        case 0xED: return "Error";
        case 0xEE: return "Mecha Sonic Buzz";
        case 0xEF: return "Large Laser";
        default: break;
      }
      break;
    case SonicRomFamily::Sonic3:
      switch(id) {
        case 0x33: return "Ring Left";
        case 0x34: return "Ring Right";
        case 0x35: return "Hurt";
        case 0x36: return "Skidding";
        case 0x37: return "Spikes";
        case 0x38: return "Breathe";
        case 0x39: return "Splash";
        case 0x3A: return "Blue Shield";
        case 0x3B: return "Drown";
        case 0x3C: return "Roll";
        case 0x3D: return "Destroy";
        case 0x3E: return "Fire Shield";
        case 0x3F: return "Bubble Shield";
        case 0x41: return "Lightning Shield";
        case 0x42: return "Insta Shield";
        case 0x43: return "Fire Dash";
        case 0x44: return "Bubble Bounce";
        case 0x45: return "Lightning Jump";
        case 0x46: return "Recovery";
        case 0x47: return "Sand Pillar";
        case 0x48: return "Huff";
        case 0x49: return "Impact";
        case 0x4A: return "Grab";
        case 0x4B: return "Splash 3";
        case 0x4C: return "Land";
        case 0x4D: return "Shot";
        case 0x4E: return "Explosion 3";
        case 0x4F: return "Small Flame";
        case 0x50: return "Machine Activate";
        case 0x51: return "Drop";
        case 0x52: return "Spikes Move";
        case 0x53: return "Charge";
        case 0x54: return "Big Laser";
        case 0x55: return "Platform Track";
        case 0x57: return "Water Gush";
        case 0x58: return "Clack";
        case 0x59: return "Ledge Break";
        case 0x5A: return "Rev";
        case 0x5B: return "Button";
        case 0x5C: return "Mecha Spark";
        case 0x5D: return "Impact 3";
        case 0x5E: return "Laser Fire";
        case 0x5F: return "Impact 4";
        case 0x60: return "Fly Away";
        case 0x61: return "Thunk Thunk";
        case 0x62: return "Jump";
        case 0x63: return "Star Post";
        case 0x64: return "Pulley Grab";
        case 0x65: return "Blue Sphere";
        case 0x66: return "Special Stage Jettison";
        case 0x67: return "Push";
        case 0x68: return "Special Stage Event";
        case 0x69: return "Push 2";
        case 0x6A: return "Special Stage Exit";
        case 0x6B: return "Special Stage Rotate";
        case 0x6C: return "Splash 2";
        case 0x6D: return "Clack 4";
        case 0x6E: return "Boss Hit";
        case 0xAB: return "Spindash Charge";
        case 0xB6: return "Spindash Release";
        default: break;
      }
      break;
    case SonicRomFamily::Sonic3AndKnuckles:
      switch(id) {
        case 0x33: return "Ring Left";
        case 0x34: return "Ring Right";
        case 0x35: return "Hurt";
        case 0x36: return "Skidding";
        case 0x37: return "Spikes";
        case 0x38: return "Breathe";
        case 0x39: return "Splash";
        case 0x3A: return "Blue Shield";
        case 0x3B: return "Drown";
        case 0x3C: return "Roll";
        case 0x3D: return "Destroy";
        case 0x3E: return "Fire Shield";
        case 0x3F: return "Bubble Shield";
        case 0x41: return "Lightning Shield";
        case 0x42: return "Insta Shield";
        case 0x43: return "Fire Dash";
        case 0x44: return "Bubble Bounce";
        case 0x45: return "Lightning Jump";
        case 0x46: return "Recovery";
        case 0x47: return "Sand Pillar";
        case 0x48: return "Huff";
        case 0x49: return "Impact";
        case 0x4A: return "Grab";
        case 0x4B: return "Splash 3";
        case 0x4C: return "Land";
        case 0x4D: return "Shot";
        case 0x4E: return "Explosion 3";
        case 0x4F: return "Small Flame";
        case 0x50: return "Machine Activate";
        case 0x51: return "Drop";
        case 0x52: return "Spikes Move";
        case 0x53: return "Charge";
        case 0x54: return "Big Laser";
        case 0x55: return "Platform Track";
        case 0x57: return "Water Gush";
        case 0x58: return "Clack";
        case 0x59: return "Ledge Break";
        case 0x5A: return "Rev";
        case 0x5B: return "Button";
        case 0x5C: return "Mecha Spark";
        case 0x5D: return "Impact 3";
        case 0x5E: return "Laser Fire";
        case 0x5F: return "Impact 4";
        case 0x60: return "Fly Away";
        case 0x61: return "Thunk Thunk";
        case 0x62: return "Jump";
        case 0x63: return "Star Post";
        case 0x64: return "Pulley Grab";
        case 0x65: return "Blue Sphere";
        case 0x66: return "Special Stage Jettison";
        case 0x67: return "Push";
        case 0x68: return "Special Stage Event";
        case 0x69: return "Push 2";
        case 0x6A: return "Special Stage Exit";
        case 0x6B: return "Special Stage Rotate";
        case 0x6C: return "Splash 2";
        case 0x6D: return "Clack 4";
        case 0x6E: return "Boss Hit";
        case 0xAB: return "Spindash Charge";
        case 0xB6: return "Spindash Release";
        default: break;
      }
      break;
    default: break;
  }
  return nullptr;
}
inline std::vector<SfxEntry> candidateSoundEffects(SonicRomFamily family) {
  unsigned first=0, last=0;
  switch(family) {
    case SonicRomFamily::Sonic1: first=0xA0;last=0xD0;break;
    case SonicRomFamily::Sonic2: first=0xA0;last=0xEF;break;
    case SonicRomFamily::Sonic3:
    case SonicRomFamily::Sonic3AndKnuckles: first=0x33;last=0xDB;break;
    default: return {};
  }
  const char* hex="0123456789ABCDEF";
  std::vector<SfxEntry> out;
  out.reserve(last-first+1);
  for(unsigned id=first;id<=last;++id) {
    std::string label;
    label += hex[id>>4]; label += hex[id&15];
    label += "  -  ";
    if(const char* known=knownSfxName(family,id)) label += known;
    else label += "Unidentified / reserved";
    out.push_back({static_cast<uint8_t>(id),std::move(label)});
  }
  return out;
}
} // namespace mda
