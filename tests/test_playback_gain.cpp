#include "engine.h"
#include <vector>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include <iostream>
static void p32(std::vector<uint8_t>& b,size_t p,uint32_t n){for(int i=0;i<4;i++)b[p+i]=uint8_t(n>>(8*i));}
int main(){
    std::vector<uint8_t> v(0x40);v[0]='V';v[1]='g';v[2]='m';v[3]=' ';
    p32(v,8,0x150);p32(v,0x34,0x0c);p32(v,0x0c,3579545);p32(v,0x2c,7670454);
    // Loud enough to measure, deliberately well below the 16-bit ceiling.
    v.insert(v.end(),{0x50,0x80,0x50,0x10,0x50,0x95,0x61,0x00,0x30,0x66});
    p32(v,4,uint32_t(v.size()-4));
    MegaDriveEngine plain,boosted,stemsPlain,stemsBoosted;
    std::string err;
    if(!plain.load(v,err)||!boosted.load(v,err)||!stemsPlain.load(v,err)||!stemsBoosted.load(v,err))return 1;
    for(auto* e:{&plain,&boosted,&stemsPlain,&stemsBoosted}) e->setVolumes(75,120,110,100);
    boosted.setPlaybackGainDb3(true);
    stemsBoosted.setPlaybackGainDb3(true);
    constexpr int frames=1600;
    std::vector<int16_t> a(frames*2),b(frames*2),stemsA(frames*14),stemsB(frames*14);
    plain.render(a.data(),frames);boosted.render(b.data(),frames);
    stemsPlain.renderStems(stemsA.data(),frames);stemsBoosted.renderStems(stemsB.data(),frames);
    if(stemsA!=stemsB){std::cerr<<"Offline stems changed by playback trim\n";return 2;}
    int counted=0;
    for(size_t i=0;i<a.size();i++){
        if(std::abs(int(a[i]))>40 && std::abs(int(a[i]))<10000){
            const int expected=std::lround(float(a[i])*1.4125375446f);
            if(std::abs(int(b[i])-expected)>2){std::cerr<<"Linear gain mismatch: "<<a[i]<<" -> "<<b[i]<<" expected "<<expected<<"\n";return 3;}
            counted++;
        }
    }
    if(counted<100){std::cerr<<"Insufficient test signal: "<<counted<<" samples\n";return 4;}
    std::cout<<"3 dB linear output gain verified for "<<counted<<" samples; all seven stems remain unchanged\n";
    return 0;
}
