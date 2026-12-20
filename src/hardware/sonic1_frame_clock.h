#pragma once
#include <cstdint>
#include <stdexcept>
namespace mda {
// Sonic 1's original SMPS 68k driver is updated once per VBlank, with no
// Sonic 2-style extra PAL updates. The frame timeline is exact and drift-free.
class Sonic1FrameClock {
public:
 explicit Sonic1FrameClock(int hz):hz_(hz){if(hz!=50&&hz!=60)throw std::invalid_argument("region");}
 void setRegion(int hz){if(hz!=50&&hz!=60)throw std::invalid_argument("region");hz_=hz;}
 int region() const{return hz_;}
 uint64_t frames() const{return frames_;}
 uint64_t elapsedSamples() const{return samples_;}
 // 44100 PCM samples per second; every frame's duration is rounded from
 // absolute rational time so PAL/NTSC switching never accumulates drift.
 uint32_t nextFrameSamples(){
   // 300 is divisible by both 50 and 60: one fixed fractional epoch.
   rem_+=uint64_t(44100)*(300/uint64_t(hz_));
   const auto delta=rem_/300;
   rem_%=300;
   samples_+=delta;
   ++frames_;
   return uint32_t(delta);
 }
private:
 int hz_;
 uint64_t frames_=0,samples_=0,rem_=0;
};
}
