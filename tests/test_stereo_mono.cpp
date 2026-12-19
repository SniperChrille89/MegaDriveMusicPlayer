#include "hardware/stereo_mono.h"
#include <cassert>
#include <cstdint>
int main(){
 int16_t data[]={10000,-10000,32767,32767,-32768,-32768,32767,-32768,201,-200};
 mda::stereoToDualMono(data,5);
 const int16_t expected[]={0,0,32767,32767,-32768,-32768,0,0,0,0};
 for(int i=0;i<10;++i)assert(data[i]==expected[i]);
 mda::stereoToDualMono(nullptr,5);
 return 0;
}
