#include "hardware/rom_engine_selector.h"
#include <cassert>
#include <cstring>
int main() {
    using namespace mda;
    assert(engineForFamily(SonicRomFamily::Sonic1)==RomEngineKind::Sonic1M68K);
    assert(engineForFamily(SonicRomFamily::Sonic2)==RomEngineKind::OriginalZ80);
    assert(engineForFamily(SonicRomFamily::Sonic3)==RomEngineKind::OriginalZ80);
    assert(engineForFamily(SonicRomFamily::Sonic3AndKnuckles)==RomEngineKind::OriginalZ80);
    assert(engineForFamily(SonicRomFamily::Unknown)==RomEngineKind::Unsupported);
    assert(std::strstr(engineKindName(RomEngineKind::Sonic1M68K),"68000")!=nullptr);
    assert(std::strstr(engineKindName(RomEngineKind::OriginalZ80),"Z80")!=nullptr);
}
