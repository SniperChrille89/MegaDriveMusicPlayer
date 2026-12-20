#include "hardware/rom_catalog.h"
#include <cassert>
#include <vector>
#include <string>
#include <iostream>
#include <fstream>
int main(int argc,char** argv){
 std::vector<uint8_t> rom(0x400,0);
 auto write=[&](size_t offset,std::string s){for(size_t i=0;i<s.size();++i)rom[offset+i]=s[i];};
 auto invalid=mda::inspectRom(rom); assert(!invalid.valid);
 write(0x100,"SEGA MEGA DRIVE");write(0x150,"SONIC 3 & KNUCKLES");write(0x1f0,"E");
 auto found=mda::inspectRom(rom);
 assert(found.valid && found.hasSoundTestProfile);
 assert(found.tracks.size()==51);
 assert(found.tracks[0].command==1 && found.tracks[49].command==0x32);
 assert(found.tracks[50].command==0xdc);
 assert(found.tracks[0].label=="Angel Island Zone - Act 1 [$01]");
 assert(found.tracks[0x0C].label=="Launch Base Zone - Act 1 [$0D]");
 assert(found.tracks[0x18].label=="End Boss / Big Arms [$19]");
 assert(found.tracks[0x1E].label=="Knuckles Theme [$1F]");
 assert(found.tracks[0x2D].label=="Miniboss - Robotnik [$2E]");
 assert(found.tracks[0x2F].label=="Final Boss [$30]");
 // The original S3 ROM must no longer be confused with the combined game.
 auto s3=rom;
 const std::string title3="SONIC THE HEDGEHOG 3";
 std::fill(s3.begin()+0x150,s3.begin()+0x150+48,0x20);
 std::copy(title3.begin(),title3.end(),s3.begin()+0x150);
 auto standalone=mda::inspectRom(s3);
 assert(standalone.valid && standalone.family==mda::SonicRomFamily::Sonic3);
 assert(!standalone.hasSoundTestProfile);
 assert(!standalone.discoveredFromRom && standalone.tracks.empty());
 // Real ROM title variants are not necessarily spaced the same way.
 auto s3compact=rom;
 std::fill(s3compact.begin()+0x150,s3compact.begin()+0x150+48,0x20);
 const std::string compactTitle="SONIC3";
 std::copy(compactTitle.begin(),compactTitle.end(),s3compact.begin()+0x150);
 assert(mda::inspectRom(s3compact).family==mda::SonicRomFamily::Sonic3);
 auto s3dash=rom;
 std::fill(s3dash.begin()+0x150,s3dash.begin()+0x150+48,0x20);
 const std::string dashedTitle="SONIC-3";
 std::copy(dashedTitle.begin(),dashedTitle.end(),s3dash.begin()+0x150);
 assert(mda::inspectRom(s3dash).family==mda::SonicRomFamily::Sonic3);

 // Real Sega header layout: the words SONIC THE and HEDGEHOG 3 are
 // separated by fixed-width blank fields. Preserve this detection.
 auto s3realheader=rom;
 std::fill(s3realheader.begin()+0x120,s3realheader.begin()+0x120+48,0x20);
 std::fill(s3realheader.begin()+0x150,s3realheader.begin()+0x150+48,0x20);
 const std::string spacedTitle="SONIC THE             HEDGEHOG 3";
 std::copy(spacedTitle.begin(),spacedTitle.end(),s3realheader.begin()+0x120);
 std::copy(spacedTitle.begin(),spacedTitle.end(),s3realheader.begin()+0x150);
 s3realheader.resize(0x4700,0);
 const uint8_t verifiedStageTable[48]={
  0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,
  0x09,0x0A,0x0B,0x0C,0x0D,0x0E,0x0F,0x10,
  0x11,0x12,0x13,0x14,0x15,0x16,0x17,0x17,
  0x1A,0x1A,0x1C,0x1C,0x20,0x20,0x21,0x21,
  0x22,0x22,0x23,0x23,0x24,0x24,0x1E,0x1E,
  0x1D,0x1D,0x1E,0x1E,0x1C,0x1C,0x1C,0x1C
 };
 std::copy(std::begin(verifiedStageTable),std::end(verifiedStageTable),s3realheader.begin()+0x4680);
 auto realLayout=mda::inspectRom(s3realheader);
 assert(realLayout.family==mda::SonicRomFamily::Sonic3);
 assert(realLayout.discoveredFromRom && realLayout.tracks.size()==49);
 assert(realLayout.tracks[0].command==0x01);
 assert(realLayout.tracks[0].label.find("Angel Island")!=std::string::npos);
 assert(realLayout.tracks[13].label.find("Launch Base")!=std::string::npos);
 assert(realLayout.tracks[14].label.find("Mushroom Hill Zone - Act 1")!=std::string::npos);
 assert(realLayout.tracks[18].label.find("Lava Reef Zone - Act 1")!=std::string::npos);
 assert(realLayout.tracks[23].label.find("Doomsday Zone")!=std::string::npos);
 assert(realLayout.tracks[24].label.find("Special Stage")!=std::string::npos);
 assert(realLayout.tracks[25].label.find("Azure Lake Zone")!=std::string::npos);
 assert(realLayout.tracks[29].label.find("Endless Mine Zone")!=std::string::npos);
 assert(realLayout.tracks[30].label.find("Gumball Bonus Stage")!=std::string::npos);
 assert(realLayout.tracks[31].command==0x1D);
 assert(realLayout.tracks[31].label.find("Slot Machine Bonus Stage")!=std::string::npos);
 assert(realLayout.tracks[31].label.find("40, 41")!=std::string::npos);
 // The scanner must use the bytes actually present in THIS ROM.
 s3.resize(0x6000,0);
 for(unsigned i=0;i<32;++i)s3[0x4680+i]=uint8_t(i%23+1);
 auto detected=mda::inspectRom(s3);
 assert(detected.hasSoundTestProfile && detected.discoveredFromRom);
 assert(detected.tracks.size()==40);
 assert(detected.tracks[0].command==1);
 assert(detected.tracks[1].command==2);
 s3[0x4680]=0x42;
 auto modified=mda::inspectRom(s3);
 assert(modified.tracks[0].command==0x42);
 assert(modified.tracks[0].label.find("[$42]")!=std::string::npos);
 auto s2=rom;
 std::fill(s2.begin()+0x150,s2.begin()+0x150+48,0x20);
 const std::string title2="SONIC THE HEDGEHOG 2";
 std::copy(title2.begin(),title2.end(),s2.begin()+0x150);
 auto second=mda::inspectRom(s2);
 assert(second.valid && second.family==mda::SonicRomFamily::Sonic2 && second.hasSoundTestProfile);
 assert(second.tracks.size()==31);
 assert(second.tracks[1].command==0x82 && second.tracks[1].label.find("Emerald Hill")!=std::string::npos);
 assert(second.tracks[13].command==0x8e && second.tracks[13].label.find("Chemical Plant")!=std::string::npos);
 auto s1=rom;
 std::fill(s1.begin()+0x150,s1.begin()+0x150+48,0x20);
 const std::string title1="SONIC THE HEDGEHOG";
 std::copy(title1.begin(),title1.end(),s1.begin()+0x150);
 auto first=mda::inspectRom(s1);
 assert(first.valid && first.family==mda::SonicRomFamily::Sonic1 && first.hasSoundTestProfile && first.tracks.size()==19);
 if(argc>1){
   std::ifstream f(argv[1],std::ios::binary);
   if(!f){std::cerr<<"Cannot open ROM\n";return 2;}
   std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)),{});
   auto c=mda::inspectRom(b);
   std::cout<<"ROM: "<<(c.valid?"valid":"invalid")<<"\nTitle: "<<c.overseasTitle
       <<"\nProfile: "<<c.profile<<"\nTracks: "<<c.tracks.size()<<"\n";
   if(!c.valid)return 3;
 }
 std::cout<<"ROM catalog parser: PASS\n";
}
