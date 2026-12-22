#include "hardware/sfx_dispatch.h"
#include <cassert>
int main(){
 using namespace mda;
 static_assert(sonic1SfxQueue!=sonic1MusicQueue);
 static_assert(sonic2SfxQueue!=sonic2MusicQueue);
 static_assert(sonic3SfxQueue!=sonic3MusicQueue);
 static_assert(isSfxId(SonicRomFamily::Sonic1,0xA0));
 static_assert(isSfxId(SonicRomFamily::Sonic1,0xB5));
 static_assert(!isSfxId(SonicRomFamily::Sonic1,0x81));
 static_assert(!isSfxId(SonicRomFamily::Sonic1,0xE0));
 static_assert(isSfxId(SonicRomFamily::Sonic2,0xA0));
 static_assert(isSfxId(SonicRomFamily::Sonic2,0xF0));
 static_assert(!isSfxId(SonicRomFamily::Sonic2,0xF9));
 static_assert(isSfxId(SonicRomFamily::Sonic3,0x32));
 static_assert(isSfxId(SonicRomFamily::Sonic3AndKnuckles,0x70));
 static_assert(!isSfxId(SonicRomFamily::Sonic3,0xE1));
 static_assert(z80SfxQueue(SonicRomFamily::Sonic2)==0x1B89);
 static_assert(z80SfxQueue(SonicRomFamily::Sonic3)==0x1C0B);
 assert(true);
}
