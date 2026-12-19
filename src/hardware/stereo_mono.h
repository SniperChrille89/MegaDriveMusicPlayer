#pragma once
#include <cstdint>
namespace mda {
// Post-emulation playback downmix. Keeps stereo output device configured
// for two channels. Uses a 32-bit accumulator (no 16-bit intermediate
// overflow); does not change chip panning or audio engine state.
inline void stereoToDualMono(int16_t* interleavedStereo, int frames){
    if(!interleavedStereo || frames<=0)return;
    for(int i=0;i<frames;++i){
        const int32_t l=interleavedStereo[i*2];
        const int32_t r=interleavedStereo[i*2+1];
        const int16_t m=static_cast<int16_t>((l+r)/2);
        interleavedStereo[i*2]=m;
        interleavedStereo[i*2+1]=m;
    }
}
}
