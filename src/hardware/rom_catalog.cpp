#include "rom_catalog.h"
#include "sonic1_driver_probe.h"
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
    // 48 level-music table entries (24 zone/act pairs). The slot identities
    // below are taken from Sonic Retro's S3 disassembly, LevelMusic_Playlist
    // (s3.asm), and correspond to the same $4680 table in the original ROM.
    // These are reference labels, NOT character strings extracted from ROM.
    // The sound command for each slot always comes from imported ROM bytes.
    // S&K-only stage placeholders do NOT imply their music data can be played
    // in the standalone Sonic 3 cartridge.
    static const char* const kStageSlotNames[48]={
        "Angel Island Zone - Act 1", "Angel Island Zone - Act 2",
        "Hydrocity Zone - Act 1", "Hydrocity Zone - Act 2",
        "Marble Garden Zone - Act 1", "Marble Garden Zone - Act 2",
        "Carnival Night Zone - Act 1", "Carnival Night Zone - Act 2",
        "Flying Battery Zone - Act 1", "Flying Battery Zone - Act 2",
        "IceCap Zone - Act 1", "IceCap Zone - Act 2",
        "Launch Base Zone - Act 1", "Launch Base Zone - Act 2",
        "Mushroom Hill Zone - Act 1 (S&K reserved)", "Mushroom Hill Zone - Act 2 (S&K reserved)",
        "Sandopolis Zone - Act 1 (S&K reserved)", "Sandopolis Zone - Act 2 (S&K reserved)",
        "Lava Reef Zone - Act 1 (S&K reserved)", "Lava Reef Zone - Act 2 (S&K reserved)",
        "Sky Sanctuary Zone (S&K reserved)", "Death Egg Zone - Act 1 (S&K reserved)",
        "Death Egg Zone - Act 2 (S&K reserved)", "Death Egg Zone - Act 2 (S&K reserved)",
        "Doomsday Zone (S&K reserved)", "Doomsday Zone (S&K reserved)",
        "Special Stage (AIZ intro/ending table slot)", "Special Stage (AIZ intro/ending table slot)",
        "Azure Lake Zone", "Azure Lake Zone",
        "Balloon Park Zone", "Balloon Park Zone",
        "Desert Palace Zone", "Desert Palace Zone",
        "Chrome Gadget Zone", "Chrome Gadget Zone",
        "Endless Mine Zone", "Endless Mine Zone",
        "Gumball Bonus Stage", "Gumball Bonus Stage",
        "Slot Machine Bonus Stage", "Slot Machine Bonus Stage",
        "Gumball Bonus Stage", "Gumball Bonus Stage",
        "Special Stage (reserved LRZ/HPZ slot)", "Special Stage (reserved LRZ/HPZ slot)",
        "Special Stage (reserved final boss/hub slot)", "Special Stage (reserved final boss/hub slot)"
    };
    struct MusicReference {uint8_t command;std::vector<size_t> slots;};
    std::vector<MusicReference> groups;
    for(size_t i=0;i<entries;++i){
        const uint8_t command=bytes[i];
        if(command==0 || command>0x70)continue;
        auto existing=std::find_if(groups.begin(),groups.end(),[command](const MusicReference& r){return r.command==command;});
        if(existing==groups.end())groups.push_back({command,{i}});
        else existing->slots.push_back(i);
    }
    const char* hex="0123456789ABCDEF";
    auto hexId=[hex](uint8_t command){
        std::string id="[$";
        id+=hex[command>>4];id+=hex[command&15];id+="]";
        return id;
    };
    // Each distinct command appears once; the label comes from its first
    // level-table reference. All additional slot references are counted,
    // including the reserved / duplicated slots in the standalone ROM.
    for(const auto& group:groups){
        const size_t firstSlot=group.slots.front();
        std::string label=kStageSlotNames[firstSlot];
        label+=" "+hexId(group.command);
        if(group.slots.size()>1){
            label+=" (ROM slots ";
            for(size_t i=0;i<group.slots.size();++i){
                if(i)label+=", ";
                label+=std::to_string(group.slots[i]);
            }
            label+=")";
        }
        out.tracks.push_back({group.command,std::move(label)});
    }
    // Music command positions not referenced by LevelMusic_Playlist. These
    // are the named order in the Sonic 3 SMPS/Z80 music-pointer table (not
    // strings stored inside the ROM). Their playability is tested with the
    // original driver, not inferred from stage-table presence.
    static const struct {uint8_t command;const char* title;} kOtherMusic[]={
        {0x18,"Miniboss"}, {0x19,"Boss"}, {0x1B,"Glowing Spheres Bonus Stage"},
        {0x1F,"Knuckles Theme"}, {0x25,"Title Screen"},
        {0x26,"Credits (Sonic 3)"}, {0x27,"Time Over / Game Over"},
        {0x28,"Continue"}, {0x29,"Act Clear / Results"},
        {0x2A,"Extra Life"}, {0x2B,"Chaos Emerald"},
        {0x2C,"Invincibility"}, {0x2D,"Competition Menu"},
        {0x2E,"Super Sonic Theme"}, {0x2F,"Data Select"},
        {0x30,"Final Boss"}, {0x31,"Drowning / Panic"}
    };
    for(const auto& item:kOtherMusic){
        const auto existing=std::find_if(out.tracks.begin(),out.tracks.end(),
          [&item](const RomTrack& track){return track.command==item.command;});
        if(existing==out.tracks.end())
            out.tracks.push_back({item.command,std::string(item.title)+" "+hexId(item.command)+" (sound-driver ID)"});
    }
    out.discoveredFromRom=!out.tracks.empty();
    out.discoveryMessage="Read 48 ROM stage-music slots at $4680; duplicate commands grouped. "
        "Names mapped to table slot roles from Sonic Retro S3 disassembly, "
        "not extracted as text from ROM. S&K-only stage slots are reserved "
        "in standalone Sonic 3 and do not guarantee playable music. "
        "Additional non-stage music IDs labelled using the documented sound-driver table; "
        "titles are reference metadata, not strings read from ROM.";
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
        r.profile="Sonic 2 (original Z80 driver, experimental playback)";
    } else if(sonicTitle && (normal.find("SONICTHEHEDGEHOG")!=std::string::npos || normal.find("SONIC1")!=std::string::npos)){
        r.family=SonicRomFamily::Sonic1;
        r.profile="Sonic 1 (original 68000 SMPS driver; ROM analysis)";
    } else {
        r.profile="Unknown sound driver (no song catalog)";
    }
    if(r.family==SonicRomFamily::Sonic1){
        // Sonic 1 US/JP/EU stock SMPS BGM command table $81..$93.
        // The labels come from the original disassembly, not embedded ROM text.
        // A catalog is exposed for analysis EVEN WHEN the 68k driver cannot
        // execute yet; never mark these entries as playable in the UI.
        static const char* const names[]={
            "Green Hill Zone", "Labyrinth Zone", "Marble Zone",
            "Star Light Zone", "Spring Yard Zone", "Scrap Brain Zone",
            "Invincibility", "Extra Life", "Special Stage",
            "Title Screen", "Ending", "Boss", "Final Zone",
            "Act Clear", "Game Over", "Continue", "Credits",
            "Drowning", "Chaos Emerald"
        };
        for(unsigned i=0;i<19;++i){
            const uint8_t id=uint8_t(0x81+i);
            const char* h="0123456789ABCDEF";
            std::string label=names[i];label+=" [$";
            label+=h[id>>4];label+=h[id&15];label+="]";
            r.tracks.push_back({id,std::move(label)});
        }
        const auto probe=probeSonic1MusicTable(data);
        r.discoveredFromRom=probe.found;
        r.hasSoundTestProfile=true; // catalog available; GUI still scan-only
        r.discoveryMessage=probe.message;
        return r;
    }
    if(r.family==SonicRomFamily::Sonic2){
        // Canonical sound command IDs from Sonic Retro s2disasm/s2.constants.asm.
        // These are reference labels, not strings read from the user's ROM.
        // Only enable this profile if the ROM's original Saxman bootstrap is
        // recognized by the player. The game code itself is never distributed.
        static const char* const names[] = {
            "2 Player Results", "Emerald Hill Zone", "Mystic Cave Zone - 2P",
            "Oil Ocean Zone", "Metropolis Zone", "Hill Top Zone",
            "Aquatic Ruin Zone", "Casino Night Zone - 2P",
            "Casino Night Zone", "Death Egg Zone", "Mystic Cave Zone",
            "Emerald Hill Zone - 2P", "Sky Chase Zone", "Chemical Plant Zone",
            "Wing Fortress Zone", "Hidden Palace Zone (unused)", "Options",
            "Special Stage", "Boss", "Final Boss", "Ending",
            "Super Sonic", "Invincibility", "Extra Life", "Title Screen",
            "Act Clear", "Game Over", "Continue", "Chaos Emerald",
            "Credits", "Drowning Countdown"
        };
        for(unsigned i=0;i<sizeof(names)/sizeof(names[0]);++i){
            const uint8_t id=uint8_t(0x81+i);
            const char* digits="0123456789ABCDEF";
            std::string label=names[i];
            label+=" [$";label+=digits[id>>4];label+=digits[id&15];label+="]";
            r.tracks.push_back({id,std::move(label)});
        }
        r.hasSoundTestProfile=true;
        r.discoveryMessage="31 sound IDs mapped from Sonic 2 disassembly; playback unverified";
        return r;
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
