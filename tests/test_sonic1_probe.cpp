#include "hardware/sonic1_driver_probe.h"
#include "hardware/rom_catalog.h"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <string>
#include <vector>
static void be16(std::vector<uint8_t>& r,size_t at,uint16_t v){r[at]=v>>8;r[at+1]=v;}
static void be32(std::vector<uint8_t>& r,size_t at,uint32_t v){
 r[at]=v>>24;r[at+1]=v>>16;r[at+2]=v>>8;r[at+3]=v;
}
int main(){
 std::vector<uint8_t> rom(0x20000,0);
 const std::string console="SEGA MEGA DRIVE", title="SONIC THE HEDGEHOG";
 std::copy(console.begin(),console.end(),rom.begin()+0x100);
 std::copy(title.begin(),title.end(),rom.begin()+0x150);
 const auto initial=mda::inspectRom(rom);
 assert(initial.valid && initial.family==mda::SonicRomFamily::Sonic1);
 assert(initial.hasSoundTestProfile && !initial.discoveredFromRom);
 assert(initial.tracks.size()==19);
 assert(initial.tracks[0].command==0x81);
 assert(initial.tracks[0].label.find("Green Hill")!=std::string::npos);
 assert(initial.tracks[18].command==0x93);
 assert(initial.tracks[18].label.find("Chaos Emerald")!=std::string::npos);
 // Synthetic 68000 SMPS headers; not any copyrighted game audio.
 for(unsigned i=0;i<19;++i){
  const uint32_t song=0x2000+0x100*i;
  be32(rom,0x1000+i*4,song);
  be16(rom,song,0x80);rom[song+2]=3;rom[song+3]=2;
  rom[song+4]=1;rom[song+5]=0x70;
  for(unsigned t=0;t<5;++t)be16(rom,song+6+6*t,uint16_t(0x40+t*4));
 }
 auto probe=mda::probeSonic1MusicTable(rom);
 assert(probe.found && probe.tableOffset==0x1000 && probe.validatedTracks==19);
 auto detected=mda::inspectRom(rom);
 assert(detected.discoveredFromRom && detected.tracks.size()==19);
 // Changing most pointers invalidates the probe: no invented playback support.
 for(unsigned i=0;i<10;++i)be32(rom,0x1000+i*4,0xffffffff);
 assert(!mda::probeSonic1MusicTable(rom).found);
 std::cout<<"Sonic 1 68000 SMPS table probe and catalog PASS\n";
}
