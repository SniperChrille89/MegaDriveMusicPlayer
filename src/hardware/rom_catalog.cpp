#include "rom_catalog.h"
#include <algorithm>
#include <cctype>
namespace mda {
static std::string header(const std::vector<uint8_t>& d,size_t pos,size_t count){
    if(pos+count>d.size())return {};
    std::string v; v.reserve(count);
    for(size_t i=0;i<count;++i){unsigned char c=d[pos+i];v.push_back(c>=32&&c<127?char(c):' ');}
    while(!v.empty()&&v.back()==' ')v.pop_back();
    auto p=v.find_first_not_of(' ');if(p==std::string::npos)return {};
    return v.substr(p);
}
static std::string compactUpper(const std::string& value){
    std::string result;
    for(unsigned char c:value) if(std::isalnum(c)) result.push_back(char(std::toupper(c)));
    return result;
}
static bool contains(std::string s,std::string sub){
    std::transform(s.begin(),s.end(),s.begin(),[](unsigned char c){return char(std::toupper(c));});
    return s.find(sub)!=std::string::npos;
}
// Stage music mappings are actual ROM bytes, not Sound Test labels.
// This fixed offset is documented for the original standalone Sonic 3 ROM;
// it must be validated against each revision or modified cartridge.
static bool discoverS3StageMusic(const std::vector<uint8_t>& data, RomCatalog& out){
    constexpr size_t offset=0x4680;
    constexpr size_t entries=0x30; // 24 stage/act pairs in this verified original S3 ROM; NOT the complete soundtrack
    if(data.size()<offset+entries){
        out.discoveryMessage="ROM too small for Sonic 3 stage music table at $4680";
        return false;
    }
    const uint8_t* bytes=data.data()+offset;
    // Reject blank/uninitialized or impossible tables. A music command here
    // must be a nonzero byte in the original driver's low command range.
    unsigned plausible=0;
    bool seen[256]{};
    unsigned unique=0;
    for(size_t i=0;i<entries;++i){
        const uint8_t x=bytes[i];
        if(x>0 && x<=0x70){
            ++plausible;
            if(!seen[x]){seen[x]=true;++unique;}
        }
    }
    if(plausible<20 || unique<8){
        out.discoveryMessage="Stage music table at $4680 failed sanity checks; no invented track list";
        return false;
    }
    // These are zone/act SLOT labels, not titles read from text graphics.
    // A ROM hack may alter their meaning. The IDs are always taken from ROM.
    static const char* const kSlotNames[]={
        "Angel Island - Act 1","Angel Island - Act 2",
        "Hydrocity - Act 1","Hydrocity - Act 2",
        "Marble Garden - Act 1","Marble Garden - Act 2",
        "Carnival Night - Act 1","Carnival Night - Act 2",
        "Flying Battery - Act 1","Flying Battery - Act 2",
        "IceCap - Act 1","IceCap - Act 2",
        "Launch Base - Act 1","Launch Base - Act 2"
    };
    const char* hex="0123456789ABCDEF";
    bool added[256]{};
    for(size_t i=0;i<entries;++i){
        const uint8_t command=bytes[i];
        if(command==0 || command>0x70 || added[command])continue;
        added[command]=true;
        std::string label;
        if(i<sizeof(kSlotNames)/sizeof(kSlotNames[0]))label=kSlotNames[i];
        else label="Level/bonus slot "+std::to_string(i)+" (unverified)";
        label+=" [$";
        label+=hex[command>>4];
        label+=hex[command&15];
        label+="]";
        out.tracks.push_back({command,std::move(label)});
    }
    out.discoveredFromRom=!out.tracks.empty();
    out.discoveryMessage="Read stage-to-music command IDs from ROM offset $4680 (48 slots). "
       "Title/bonus/boss music and other unmapped songs require separate analysis; "
       "slot names are provisional, and no Sound Test IDs were assumed.";
    return out.discoveredFromRom;
}
RomCatalog inspectRom(const std::vector<uint8_t>& data){
    RomCatalog r;
    if(data.size()<0x200 || data.size()>32u*1024u*1024u){r.error="Not a plausible Mega Drive ROM size";return r;}
    r.platform=header(data,0x100,16);
    if(!contains(r.platform,"SEGA")){r.error="SEGA cartridge header missing at 0x100 (SMD/interleaved ROMs are not supported)";return r;}
    r.valid=true;
    r.domesticTitle=header(data,0x120,48);
    r.overseasTitle=header(data,0x150,48);
    r.productCode=header(data,0x180,14);
    r.region=header(data,0x1f0,16);
    std::string combined=r.domesticTitle+" "+r.overseasTitle;
    // Distinguish the cartridges before installing any sound-test profile.
    // Sonic 3 standalone uses the Z80 family, but its driver/program and
    // exact song mapping require verification with that cartridge.
    // Normalise separator differences: SONIC3, SONIC-3, SONIC 3, etc.
    // Do not infer identity solely from a filename or ROM size.
    const std::string normal=compactUpper(combined);
    const bool sonicTitle=normal.find("SONIC")!=std::string::npos;
    const bool sonic3=sonicTitle && (normal.find("SONIC3")!=std::string::npos ||
                                    normal.find("SONICTHEHEDGEHOG3")!=std::string::npos ||
                                    normal.find("SONICIII")!=std::string::npos);
    const bool knuckles=sonicTitle && normal.find("KNUCKLES")!=std::string::npos;
    if(sonic3 && !knuckles){
        r.family=SonicRomFamily::Sonic3;
        r.profile="Sonic 3 standalone (experimental Z80 adapter)";
    } else if(sonicTitle && knuckles){
        r.family=SonicRomFamily::Sonic3AndKnuckles;
        r.profile="Sonic 3 & Knuckles (verified catalog)";
    } else if(sonicTitle && (normal.find("SONIC2")!=std::string::npos || normal.find("SONICTHEHEDGEHOG2")!=std::string::npos)){
        r.family=SonicRomFamily::Sonic2;
        r.profile="Sonic 2 (68000 driver; not implemented)";
    } else if(sonicTitle && (normal.find("SONICTHEHEDGEHOG")!=std::string::npos || normal.find("SONIC1")!=std::string::npos)){
        r.family=SonicRomFamily::Sonic1;
        r.profile="Sonic 1 (68000 driver; not implemented)";
    } else {
        r.profile="Unknown sound driver (no song catalog)";
    }
    if(r.family==SonicRomFamily::Sonic3){
        // Dynamically read music commands from THIS ROM, not the S3K list.
        r.hasSoundTestProfile=discoverS3StageMusic(data,r);
        return r;
    }
    if(r.family==SonicRomFamily::Sonic3AndKnuckles){
        r.hasSoundTestProfile=true;
        // Names correspond to the original Sonic 3 & Knuckles Sound Test ID
        // constants (sonicretro/skdisasm/sonic3k.constants.asm). IDs remain
        // visible for debugging; the labels do NOT change sound commands.
        static const char* const kTrackNames[] = {
            "Angel Island Zone - Act 1", // $01
            "Angel Island Zone - Act 2", // $02
            "Hydrocity Zone - Act 1", // $03
            "Hydrocity Zone - Act 2", // $04
            "Marble Garden Zone - Act 1", // $05
            "Marble Garden Zone - Act 2", // $06
            "Carnival Night Zone - Act 1", // $07
            "Carnival Night Zone - Act 2", // $08
            "Flying Battery Zone - Act 1", // $09
            "Flying Battery Zone - Act 2", // $0A
            "IceCap Zone - Act 1", // $0B
            "IceCap Zone - Act 2", // $0C
            "Launch Base Zone - Act 1", // $0D
            "Launch Base Zone - Act 2", // $0E
            "Mushroom Hill Zone - Act 1", // $0F
            "Mushroom Hill Zone - Act 2", // $10
            "Sandopolis Zone - Act 1", // $11
            "Sandopolis Zone - Act 2", // $12
            "Lava Reef Zone - Act 1", // $13
            "Lava Reef Zone - Act 2 / Hidden Palace", // $14
            "Sky Sanctuary Zone", // $15
            "Death Egg Zone - Act 1", // $16
            "Death Egg Zone - Act 2", // $17
            "Miniboss - Sonic & Knuckles", // $18
            "End Boss / Big Arms", // $19
            "The Doomsday Zone", // $1A
            "Pachinko Bonus Stage", // $1B
            "Special Stage", // $1C
            "Slot Machine Bonus Stage", // $1D
            "Gumball Bonus Stage", // $1E
            "Knuckles Theme", // $1F
            "Azure Lake Zone", // $20
            "Balloon Park Zone", // $21
            "Desert Palace Zone", // $22
            "Chrome Gadget Zone", // $23
            "Endless Mine Zone", // $24
            "Title Screen", // $25
            "Sonic 3 Credits", // $26
            "Game Over", // $27
            "Continue", // $28
            "Act Clear", // $29
            "Extra Life", // $2A
            "Chaos Emerald", // $2B
            "Invincibility", // $2C
            "Competition Menu", // $2D
            "Miniboss - Robotnik", // $2E
            "Data Select", // $2F
            "Final Boss", // $30
            "Drowning", // $31
            "Ending", // $32
        };
        static_assert(sizeof(kTrackNames)/sizeof(kTrackNames[0]) == 0x32,
                      "Sonic 3K Sound Test catalog must have $01 through $32");
        const char hex[]="0123456789ABCDEF";
        for(int i=1;i<=0x32;++i){
            std::string label=kTrackNames[i-1];
            label += " [$";
            label += hex[(i>>4)&15];
            label += hex[i&15];
            label += ']';
            r.tracks.push_back({uint8_t(i),label});
        }
        if(r.family==SonicRomFamily::Sonic3AndKnuckles)
            r.tracks.push_back({0xDC,"Sonic & Knuckles Credits [$DC]"});
    }
    return r;
}
}
