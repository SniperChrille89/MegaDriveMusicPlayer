#pragma once
#include <algorithm>
#include <cstdint>

namespace mda {
// Schedules the ORIGINAL Sonic 3 & Knuckles Z80 $E1 fade, without touching
// YM2612, PSG, DAC, or PCM samples. The Z80 itself performs each of its
// 40 attenuation steps; we only regulate its inter-step countdown.
class OriginalFadeClock {
public:
    static constexpr uint8_t Steps=40;
    static constexpr uint16_t TimeoutAddress=0x1c0d;
    static constexpr uint16_t DelayAddress=0x1c0f;

    void begin(unsigned frames) noexcept {
        totalFrames_=std::max(1u,frames);
        elapsedFrames_=0;
        observed_=false;
        finished_=false;
    }
    void cancel() noexcept {totalFrames_=elapsedFrames_=0;observed_=finished_=false;}
    bool active() const noexcept {return totalFrames_!=0;}
    bool observed() const noexcept {return observed_;}
    bool finished() const noexcept {return finished_;}
    unsigned elapsedFrames() const noexcept {return elapsedFrames_;}
    unsigned totalFrames() const noexcept {return totalFrames_;}

    // Called once per video frame BEFORE the Z80 interrupt. Setting the
    // counter to 2 while waiting (v0.37) was wrong: the driver's countdown
    // would still reach zero every OTHER frame, completing 40 steps in ~80
    // frames, regardless of the requested 150/250-frame duration. Hold it
    // well away from zero until the scheduled frame; then set it to 1 so
    // the original driver performs exactly one attenuation step.
    template<class Ram>
    void prepare(Ram& bus) noexcept {
        if(!active() || !observed_ || finished_) return;
        if(elapsedFrames_<totalFrames_) ++elapsedFrames_;
        const unsigned remaining=bus.z80RamRead(TimeoutAddress);
        if(remaining==0) return;
        const unsigned done=Steps-std::min<unsigned>(remaining,Steps);
        const unsigned due=std::min<unsigned>(Steps,
            (uint64_t(elapsedFrames_)*Steps)/totalFrames_);
        // 0x7F cannot expire in a single driver update. The driver normally
        // decrements this byte only once per video frame.
        bus.z80Write(DelayAddress, done<due ? uint8_t(1) : uint8_t(0x7f));
    }
    template<class Ram>
    void observe(Ram& bus) noexcept {
        if(!active() || finished_) return;
        const unsigned remaining=bus.z80RamRead(TimeoutAddress);
        if(!observed_) {
            if(remaining==Steps){
                observed_=true;
                elapsedFrames_=1;
            }
            return;
        }
        if(remaining==0 && elapsedFrames_>=totalFrames_) finished_=true;
    }
private:
    unsigned totalFrames_=0,elapsedFrames_=0;
    bool observed_=false,finished_=false;
};
}
