#include "engine.h"
#include <array>
#include <cstdint>
#include <vector>
#include <string>
#include <iostream>
#include <cmath>
static void write32(std::vector<uint8_t>& v,size_t n,uint32_t x){for(int i=0;i<4;i++)v[n+i]=uint8_t(x>>(8*i));}
int main(){
    std::vector<uint8_t> v(0x40);v[0]='V';v[1]='g';v[2]='m';v[3]=' ';
    write32(v,8,0x150);write32(v,0x34,0x0c);
    write32(v,0x0c,3579545);write32(v,0x2c,7670454);
    // PSG tone and amplitude: audible continuous reference.
    v.insert(v.end(),{0x50,0x80,0x50,0x10,0x50,0x90,0x61,0x00,0x60,0x66});
    write32(v,4,uint32_t(v.size()-4));
    MegaDriveEngine a,b,c;
    std::string err;
    if(!a.load(v,err)||!b.load(v,err)||!c.load(v,err))return 1;
    for(auto* e:{&a,&b,&c}){e->setVolumes(75,120,110,100);e->setPlaybackGainDb3(true);}
    b.setChannelPercents({100,100,100,100,100,100,100});
    c.setChannelPercents({100,100,100,100,100,100,0});
    constexpr int frames=1600;
    std::vector<int16_t> aa(frames*2),bb(frames*2),cc(frames*2);
    a.render(aa.data(),frames); b.render(bb.data(),frames); c.render(cc.data(),frames);
    if(aa!=bb){std::cerr<<"100% relative trims changed the reference PCM\n";return 2;}
    int audible=0;
    long long regularEnergy=0, mutedEnergy=0;
    for(size_t i=0;i<aa.size();i++){
        if(std::abs(int(aa[i]))>20)++audible;
        regularEnergy+=std::abs(int(aa[i]));
        mutedEnergy+=std::abs(int(cc[i]));
    }
    // YM2612's zero-input analog ladder may have a small DC baseline even
    // when the music is PSG-only. Muting PSG must remove the audible content.
    if(audible<100 || mutedEnergy*2>=regularEnergy){
        std::cerr<<"PSG trim did not attenuate the tone: "<<regularEnergy<<" vs "<<mutedEnergy<<"\n";return 3;
    }
    std::cout<<"100% is bit-identical; PSG 0% removes the PSG reference\n";
    return 0;
}
