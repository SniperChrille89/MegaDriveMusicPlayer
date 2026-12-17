#include "hardware/stem_fade_schedule.h"
#include <cassert>
#include <cmath>
#include <iostream>
int main() {
    using mda::StemFadeSchedule;
    assert(!StemFadeSchedule::valid(2,3));
    assert(!StemFadeSchedule::valid(7,4));
    assert(!StemFadeSchedule::valid(0,0));
    for(int hz : {50,60}) {
        for(unsigned duration : {5u,7u,180u,420u,3600u}) {
            for(unsigned fade : {0u,3u,5u}) {
                auto s=StemFadeSchedule::create(duration,fade,hz);
                assert(s.totalFrames==duration*unsigned(hz));
                if(fade==0) assert(!s.enabled() && s.onsetFrame==s.totalFrames);
                else {
                    assert(s.enabled());
                    const double effectiveStart=double(s.onsetFrame)/hz+500000.0/(hz==50?3546895.0:3579545.0);
                    // Fade must start at the expected WAV sample time (to one video frame)
                    assert(std::fabs(effectiveStart-double(duration-fade))<0.03 || duration==fade);
                }
            }
        }
    }
    std::cout<<"WAV fade scheduling: 0/3/5 seconds, PAL/NTSC OK\n";
}
