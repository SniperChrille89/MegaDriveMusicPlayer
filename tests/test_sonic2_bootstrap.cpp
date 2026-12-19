#include "hardware/sonic_driver_image.h"
#include <cassert>
#include <iostream>
#include <vector>
int main(){
 std::vector<uint8_t> rom(0x1000,0);
 // M68K opcode sequence, LEA $0200(PC),A6 (from $0100); MOVE #0x51,D7.
 rom[0x100]=0x4D;rom[0x101]=0xFA;rom[0x102]=0;rom[0x103]=0xFE;
 rom[0x104]=0x3E;rom[0x105]=0x3C;rom[0x106]=0;rom[0x107]=0x51;
 rom[0x108]=0x7C;rom[0x109]=0;
 // Ten groups of 8 literals (80 decompressed Z80 bytes).
 // First bytes match the Z80 reset entry used by Sonic 2.
 size_t at=0x200;
 for(int group=0;group<9;++group){
   rom[at++]=0xff;
   for(int i=0;i<8;++i){
     const int n=group*8+i;
     rom[at++]=n==0?0xF3:n==1?0x31:uint8_t(n);
   }
 }
 // Compressed length must exactly match nine groups (81 bytes).
 const auto image=mda::findSonic2Z80Bootstrap(rom);
 assert(image.found && image.romOffset==0x200 && image.dataRomOffset==0x100);
 assert(image.initialRam.size()==8192 && image.initialRam[0]==0xf3 && image.initialRam[1]==0x31);
 assert(image.initialRam[71]==71 && image.initialRam[72]==0);
 rom[0x104]=0;
 assert(!mda::findSonic2Z80Bootstrap(rom).found);
 std::cout<<"Sonic 2 Saxman bootstrap test: PASS\\n";
}
