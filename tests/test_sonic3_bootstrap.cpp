#include "hardware/sonic_driver_image.h"
#include <cassert>
#include <vector>
#include <iostream>
int main(){
 std::vector<uint8_t> rom(0x25000,0);
 const size_t code=0x20000,defs=0x21000;
 auto lea=[&](size_t at,uint32_t source,uint32_t dest){
  rom[at]=0x41;rom[at+1]=0xF9;
  for(int j=0;j<4;++j)rom[at+2+j]=uint8_t(source>>(24-j*8));
  rom[at+6]=0x43;rom[at+7]=0xF9;
  for(int j=0;j<4;++j)rom[at+8+j]=uint8_t(dest>>(24-j*8));
 };
 lea(0x400,code,0xA00000);lea(0x420,defs,0xA01C00);
 rom[code]=0xF3;rom[code+1]=0xF3;rom[code+2]=0xED;rom[code+3]=0x56;
 rom[code+4]=0xC3;rom[code+5]=0x89;rom[code+6]=0;
 rom[code+0x89]=0x31;rom[code+0x8A]=0;rom[code+0x8B]=0x20;
 rom[defs]=0x29;rom[defs+15]=0xAB;
 auto result=mda::findSonic3StandaloneZ80Bootstrap(rom);
 assert(result.found && result.romOffset==code && result.dataRomOffset==defs);
 assert(result.initialRam.size()==8192 && result.initialRam[0x1C00]==0x29);
 assert(result.initialRam[0x1C0F]==0xAB);
 // Truncated pointers are refused, not read out of bounds.
 rom.resize(0x2000);
 assert(!mda::findSonic3StandaloneZ80Bootstrap(rom).found);
 std::cout<<"Sonic 3 standalone Z80 bootstrap: PASS\n";
}
