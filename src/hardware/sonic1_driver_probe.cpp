#include "sonic1_driver_probe.h"
#include <algorithm>
namespace mda {
namespace {
uint32_t be32(const std::vector<uint8_t>& r,size_t a){
 return (uint32_t(r[a])<<24)|(uint32_t(r[a+1])<<16)|(uint32_t(r[a+2])<<8)|r[a+3];
}
uint16_t be16(const std::vector<uint8_t>& r,size_t a){return uint16_t(r[a]<<8|r[a+1]);}
// Standard Sonic 1 SMPS track header: relative voice offset (2), FM count,
// PSG count, tempo divider, main tempo, then FM and PSG 6-byte descriptors.
// This validates a structural layout without assuming a fixed ROM revision.
bool plausibleHeader(const std::vector<uint8_t>& r,uint32_t at){
 if(at<0x200 || at+12>=r.size())return false;
 const unsigned fm=r[at+2],psg=r[at+3];
 if(fm==0 || fm>7 || psg>3 || fm+psg<2)return false;
 if(r[at+4]==0 || r[at+5]==0)return false;
 if(uint64_t(at)+6+6ull*(fm+psg)>r.size())return false;
 const uint16_t voices=be16(r,at);
 if(uint64_t(at)+voices>=r.size())return false;
 // Every track descriptor begins with a 16-bit offset from song header.
 unsigned valid=0;
 for(unsigned i=0;i<fm+psg;++i){
  // Sonic 1 uses SIGNED 16-bit SMPS channel offsets.  Several FM
  // channels point backwards into an earlier data stream (e.g. $F412).
  const int16_t rel=static_cast<int16_t>(be16(r,at+6+6*i));
  const int64_t target=int64_t(at)+rel;
  if(rel && target>=0x200 && target<int64_t(r.size()))++valid;
 }
 return valid>=2 && valid==fm+psg;
}
}
Sonic1MusicTable probeSonic1MusicTable(const std::vector<uint8_t>& rom){
 Sonic1MusicTable result;
 constexpr unsigned tracks=19;
 if(rom.size()<0x4000){result.message="ROM too small for Sonic 1 music table";return result;}
 // The stock sound driver contains 19 consecutive absolute 68000 pointers
 // for IDs $81..$93. Require 17/19 plausible song headers, and no pointers
 // outside the cartridge; a score alone must never enable playback.
 unsigned best=0;size_t bestAt=0;
 for(size_t p=0x200;p+tracks*4<=rom.size();p+=2){
  const uint32_t first=be32(rom,p);
  if(first<0x200 || first>=rom.size() || (first&1))continue;
  if(!plausibleHeader(rom,first))continue;
  unsigned good=1;
  for(unsigned i=1;i<tracks;++i){
   uint32_t addr=be32(rom,p+4*i);
   if(addr>=rom.size() || (addr&1))break;
   if(plausibleHeader(rom,addr))++good;
  }
  if(good>best){best=good;bestAt=p;}
  if(good>=17){
    result.found=true;result.tableOffset=p;result.validatedTracks=good;
    result.message="Identified 19-entry Sonic 1 68000 SMPS music table; playback engine still requires 68000 execution";
    return result;
  }
 }
 result.validatedTracks=best;result.tableOffset=bestAt;
 result.message="No structurally verified Sonic 1 68000 music table; unsupported ROM revision or hack";
 return result;
}
}
