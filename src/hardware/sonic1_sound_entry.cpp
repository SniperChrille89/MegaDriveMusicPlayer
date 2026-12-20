#include "sonic1_sound_entry.h"
#include <algorithm>
namespace mda {
Sonic1SoundEntry locateSonic1SoundEntry(const std::vector<uint8_t>& rom) {
  Sonic1SoundEntry result;
  // 33 FC 01 00 00 A1 11 00 is MOVE.W #$100,$A11100 (stop Z80)
  // followed by three NOPs and BTST #0,$A11100 (wait for bus).
  constexpr uint8_t prefix[]={0x33,0xFC,0x01,0x00,0x00,0xA1,0x11,0x00,
    0x4E,0x71,0x4E,0x71,0x4E,0x71,0x08,0x39,0x00,0x00,0x00,0xA1,0x11,0x00};
  constexpr uint8_t tail[]={0x33,0xFC,0x00,0x00,0x00,0xA1,0x11,0x00,0x4E,0x75};
  // Actual UpdateMusic exits by releasing the Z80 and RTS. Require both
  // the entry instructions and a plausible tail within 0x200 bytes.
  for(size_t p=0x200;p+sizeof(prefix)<rom.size();p+=2){
    if(!std::equal(std::begin(prefix),std::end(prefix),rom.begin()+p)) continue;
    bool terminator=false;
    for(size_t t=p+32;t+sizeof(tail)<=rom.size() && t<=p+0x200;t+=2){
      if(std::equal(std::begin(tail),std::end(tail),rom.begin()+t)) {terminator=true;break;}
    }
    if(!terminator)continue;
    unsigned sites=0;
    // Search absolute 68000 JSR $xxxxxxxx invocations in actual game code.
    for(size_t i=0x200;i+6<=rom.size();i+=2){
      if(rom[i]==0x4e && rom[i+1]==0xb9 && rom[i+2]==0 &&
         rom[i+3]==uint8_t(p>>16) && rom[i+4]==uint8_t(p>>8) && rom[i+5]==uint8_t(p))++sites;
    }
    if(sites<1)continue;
    result.found=true;result.update=uint32_t(p);result.callSites=sites;
    result.explanation="Verified Sonic 1 68000 UpdateMusic: Z80 bus-request prologue, bus-release RTS and game JSR reference";
    return result;
  }
  result.explanation="No verified 68000 UpdateMusic signature with in-ROM call sites";
  return result;
}
}
