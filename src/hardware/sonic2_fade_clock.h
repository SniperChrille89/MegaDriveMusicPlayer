#pragma once
#include <algorithm>
#include <cstdint>

namespace mda {
// Sonic 2's native fade state at zComRange ($1B80):
// FadeOutCounter=$1B84, FadeOutDelay=$1B85. Original Sonic 2 Z80 code:
//   if (FadeOutDelay != 0) { --FadeOutDelay; return; }
//   --FadeOutCounter; ...attenuate FM and PSG...
// A zero (NOT one) is therefore required *before* the VBlank interrupt
// when the next fade step is due. Previously repeatedly writing 1 could
// starve FM of all attenuation steps while the DAC stopped immediately.
// This adjusts only step cadence; all FM/PSG writes remain original Z80 code.
class Sonic2FadeClock {
public:
    void begin(unsigned frames) noexcept { total_=std::max(1u,frames); elapsed_=0; observed_=finished_=false; }
    void cancel() noexcept {total_=elapsed_=0;observed_=finished_=false;}
    bool active() const noexcept {return total_!=0;}
    bool finished() const noexcept {return finished_;}
    unsigned elapsedFrames() const noexcept {return elapsed_;}
    unsigned totalFrames() const noexcept {return total_;}
    template<class Ram> void prepare(Ram& bus) noexcept {
        if(!active() || !observed_ || finished_)return;
        if(elapsed_<total_)++elapsed_;
        unsigned remaining=bus.z80RamRead(0x1B84);
        if(!remaining)return;
        unsigned done=40u-std::min(40u,remaining);
        unsigned due=std::min(40u,unsigned(uint64_t(elapsed_)*40u/total_));
        bus.z80Write(0x1B85, done<due?0:0x7f);
    }
    template<class Ram> void observe(Ram& bus) noexcept {
        if(!active() || finished_)return;
        unsigned remaining=bus.z80RamRead(0x1B84);
        if(!observed_){if(remaining>0 && remaining<=40){observed_=true;elapsed_=1;}return;}
        if(!remaining && elapsed_>=total_)finished_=true;
    }
private:
    unsigned total_=0, elapsed_=0;
    bool observed_=false,finished_=false;
};
}
