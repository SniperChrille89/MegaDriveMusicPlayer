#include "hardware/sfx_dispatch.h"
#include <cassert>
int main() {
    using namespace mda;
    assert(candidateSoundEffects(SonicRomFamily::Unknown).empty());
    for(auto family:{SonicRomFamily::Sonic1,SonicRomFamily::Sonic2,
                     SonicRomFamily::Sonic3,SonicRomFamily::Sonic3AndKnuckles}) {
        const auto entries=candidateSoundEffects(family);
        assert(!entries.empty());
        for (auto e:entries) {
            assert(e.command>=0x33 && e.command<=0xEF);
            assert(family==SonicRomFamily::Sonic2 || e.command!=0xE1);
            assert(!e.label.empty());
        }
        auto label=[&](uint8_t code)->std::string {for(const auto& e:entries)if(e.command==code)return e.label;return {};};
        if(family==SonicRomFamily::Sonic1) assert(label(0xB5).find("Ring")!=std::string::npos);
        if(family==SonicRomFamily::Sonic2) {assert(label(0xDF).find("Super Transform")!=std::string::npos);assert(label(0xEF).find("Large Laser")!=std::string::npos);}
        if(family==SonicRomFamily::Sonic3 || family==SonicRomFamily::Sonic3AndKnuckles) assert(label(0x33).find("Ring")!=std::string::npos);
    }
}
