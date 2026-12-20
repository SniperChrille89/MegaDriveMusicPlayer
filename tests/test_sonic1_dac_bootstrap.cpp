#include "hardware/sonic_driver_image.h"
#include <fstream>
#include <iterator>
#include <cassert>
#include <iostream>
int main(int argc,char** argv){
 if(argc<2){std::cout<<"ROM unavailable: structural test skipped\n";return 0;}
 std::ifstream f(argv[1],std::ios::binary);
 if(!f){std::cerr<<"Cannot open Sonic 1 ROM\n";return 1;}
 std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)),{});
 auto r=mda::findSonic1DacZ80Bootstrap(b);
 if(!r.found){std::cerr<<r.message<<"\n";return 1;}
 if(r.initialRam.size()!=8192 || r.initialRam[0]!=0xf3 || r.romOffset>=b.size())return 2;
 std::cout<<"Sonic 1 original Z80 DAC driver decoded, ROM offset "<<r.romOffset<<"\n";
 return 0;
}
