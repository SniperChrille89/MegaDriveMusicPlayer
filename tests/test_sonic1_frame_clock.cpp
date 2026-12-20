#include "hardware/sonic1_frame_clock.h"
#include <cassert>
#include <cstdint>
#include <iostream>
int main(){
 mda::Sonic1FrameClock ntsc(60),pal(50);
 for(int i=0;i<60;++i)assert(ntsc.nextFrameSamples()==735);
 for(int i=0;i<50;++i)assert(pal.nextFrameSamples()==882);
 assert(ntsc.elapsedSamples()==44100 && pal.elapsedSamples()==44100);
 assert(ntsc.frames()==60 && pal.frames()==50);
 // Switching does not reset frames or music position.
 ntsc.setRegion(50);
 for(int i=0;i<50;++i)ntsc.nextFrameSamples();
 assert(ntsc.elapsedSamples()==88200 && ntsc.frames()==110);
 ntsc.setRegion(60);
 for(int i=0;i<60;++i)ntsc.nextFrameSamples();
 assert(ntsc.elapsedSamples()==132300 && ntsc.frames()==170);
 std::cout << "Sonic 1 uncompensated 50/60 Hz clock PASS\n";
}