#pragma once
#include <algorithm>
#include <cstdint>

namespace mda {
// All times here refer to the 44,100 Hz WAV timeline, not wall-clock render time.
// A Sonic3KStream includes its 500,000-cycle bootstrap before the first video
// interrupt. Compensate for that offset so $E1 starts inside the last 3/5
// seconds of the exported PCM, rather than one bootstrap interval late.
struct StemFadeSchedule {
    unsigned onsetFrame = 0;
    unsigned totalFrames = 0;
    unsigned fadeSeconds = 0;
    bool enabled() const noexcept { return fadeSeconds != 0; }
    static bool valid(unsigned duration, unsigned fade) noexcept {
        return duration != 0 && duration <= 3600 &&
               (fade == 0 || fade == 3 || fade == 5) && fade <= duration;
    }
    static StemFadeSchedule create(unsigned duration, unsigned fade, int hz) noexcept {
        StemFadeSchedule s{};
        s.fadeSeconds = fade;
        s.totalFrames = duration * unsigned(hz);
        if(!fade) { s.onsetFrame=s.totalFrames; return s; }
        const uint64_t clock = hz==50 ? 3546895u : 3579545u;
        const uint64_t bootSamples = (500000ull*44100ull + clock/2)/clock;
        const uint64_t fadeSample = uint64_t(duration-fade)*44100ull;
        const uint64_t adjusted = fadeSample>bootSamples ? fadeSample-bootSamples : 0;
        // Round to the closest video interrupt. The original driver adjusts
        // TL values once per game frame; finer scheduling is not possible here.
        s.onsetFrame=static_cast<unsigned>((adjusted*unsigned(hz)+22050ull)/44100ull);
        // Let the initial music mailbox command reach the driver first.
        // Otherwise an immediate $E1 would overwrite the song selection.
        s.onsetFrame=std::max(1u,std::min(s.onsetFrame,s.totalFrames));
        return s;
    }
};
}
