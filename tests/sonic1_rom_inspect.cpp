#include "hardware/rom_catalog.h"
#include "hardware/sonic1_driver_probe.h"
#include "hardware/sonic1_sound_entry.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <vector>
int main(int argc,char** argv){
 if(argc!=2){std::cerr<<"Usage: mda_sonic1_inspect <your_sonic1_rom.bin>\n";return 2;}
 std::ifstream in(argv[1],std::ios::binary);
 if(!in){std::cerr<<"Could not open ROM\n";return 2;}
 const std::vector<uint8_t> rom{std::istreambuf_iterator<char>(in),{}};
 const auto info=mda::inspectRom(rom);
 std::cout<<"ROM valid: "<<(info.valid?"yes":"no")<<"\n"
          <<"Title: "<<info.overseasTitle<<"\n"
          <<"Profile: "<<info.profile<<"\n"
          <<"Music IDs: "<<info.tracks.size()<<"\n";
 if(info.family!=mda::SonicRomFamily::Sonic1){
  std::cerr<<"Not identified as Sonic the Hedgehog (1991)\n";return 3;
 }
 const auto probe=mda::probeSonic1MusicTable(rom);
 const auto sound=mda::locateSonic1SoundEntry(rom);
 std::cout<<"68000 SMPS table: "<<(probe.found?"verified structure":"NOT verified")
          <<"\nCandidate offset: $"<<std::hex<<probe.tableOffset<<std::dec
          <<"\nPlausible headers: "<<probe.validatedTracks<<"/19\n"
          <<"Message: "<<probe.message<<"\n"
          <<"68000 UpdateMusic: "<<(sound.found?"verified":"NOT verified")
 <<" at $"<<std::hex<<sound.update<<std::dec<<"; JSR sites "<<sound.callSites<<"\n"
 <<"Playback: NOT ENABLED (68000/Z80 DAC integration pending)\n";
 for(const auto& track:info.tracks) std::cout<<"  "<<track.label<<"\n";
 return probe.found?0:4;
}
