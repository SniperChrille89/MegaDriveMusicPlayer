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
            assert(e.command>=0x33 && e.command<=0xDF);
            assert(e.command!=0xE1); // never dispatch native fade command
            assert(!e.label.empty());
        }
    }
}
