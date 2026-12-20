#include "sonic_driver_image.h"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace mda {
KosinskiResult decompressKosinski(const std::vector<uint8_t>& rom, size_t start, size_t limit) {
 KosinskiResult res;
 if (start >= rom.size() || limit == 0) { res.error="Invalid input"; return res; }
 size_t pos=start;
 uint16_t descriptor=0;
 unsigned bits=0;
 auto readByte=[&]() -> uint8_t { if(pos>=rom.size()) throw std::runtime_error("Truncated stream");return rom[pos++]; };
 auto refill=[&]() { uint8_t lo=readByte(),hi=readByte();descriptor=uint16_t(lo | (uint16_t(hi)<<8));bits=16; };
 // The 68k Kosinski routine prefetches a new 16-bit descriptor BEFORE the
 // literal/back-reference bytes of the 16th operation. Refill-on-next-bit is wrong.
 try {
  refill();
  auto nextBit=[&]() -> unsigned {
    unsigned v=descriptor&1;
    descriptor>>=1;
    if(--bits==0) refill();
    return v;
  };
  while(res.output.size()<limit) {
   if(nextBit()) {res.output.push_back(readByte());continue;}
   int distance=0; unsigned length=0;
   if(!nextBit()) {
    unsigned count=(nextBit()<<1)|nextBit();
    distance=int(readByte())-256;
    length=count+2;
   } else {
    uint8_t lo=readByte(),hi=readByte();
    distance=-8192+((hi&0xf8)<<5)+lo;
    unsigned n=hi&7;
    if(n) length=n+2;
    else {
     n=readByte();
     if(n==0){res.ok=true;res.bytesConsumed=pos-start;return res;}
     if(n==1) continue;
     length=n+1;
    }
   }
   if(distance>=0 || size_t(-distance)>res.output.size() || length>limit-res.output.size())
     throw std::runtime_error("Invalid Kosinski reference or output overflow");
   for(unsigned j=0;j<length;++j) res.output.push_back(res.output[res.output.size()+distance]);
  }
  throw std::runtime_error("Kosinski output exceeds Z80 RAM region");
 } catch(const std::exception& e) {res.error=e.what();res.output.clear();return res;}
}

static uint32_t be32(const std::vector<uint8_t>& b,size_t p) {
 return (uint32_t(b[p])<<24)|(uint32_t(b[p+1])<<16)|(uint32_t(b[p+2])<<8)|uint32_t(b[p+3]);
}
// Find LEA source,a0; LEA Z80 RAM address,a1 sequences in Sonic3K's
// 68000 SndDrvInit. Search actual ROM pointers, not a chance Z80 signature
// inside a compressed byte stream (the bug in v0.19).
static bool findCopy(const std::vector<uint8_t>& rom,uint32_t dest,uint32_t& source){
 if(rom.size()<16) return false;
 const size_t end=std::min<size_t>(rom.size()-12,0x20000);
 for(size_t i=0;i<end;++i) {
  if(rom[i]!=0x41 || rom[i+1]!=0xF9 || rom[i+6]!=0x43 || rom[i+7]!=0xF9) continue;
  if(be32(rom,i+8)!=0xA00000U+dest) continue;
  uint32_t ptr=be32(rom,i+2);
  if(ptr>=rom.size()) continue;
  source=ptr;return true;
 }
 return false;
}
SonicDriverImage findSonic3KZ80Bootstrap(const std::vector<uint8_t>& rom) {
 SonicDriverImage out;
 uint32_t code=0,data=0,defaults=0;
 if(!findCopy(rom,0x0000,code) || !findCopy(rom,0x1300,data) || !findCopy(rom,0x1C00,defaults)) {
  out.message="Sonic 3K 68000 sound-init pointers not identified; unsupported ROM revision";
  return out;
 }
 auto c=decompressKosinski(rom,code,0x1300);
 auto d=decompressKosinski(rom,data,0x900);
 if(!c.ok || !d.ok) {out.message="Kosinski decompression failed (driver: "+c.error+", data: "+d.error+")";return out;}
 if(c.output.size()<0x90 || c.output[0]!=0xf3 || c.output[1]!=0xf3 || c.output[2]!=0xed || c.output[3]!=0x56 || c.output[4]!=0xc3) {
  out.message="Decoded sound program does not have expected Z80 reset header";return out;
 }
 uint16_t entry=uint16_t(c.output[5]|(uint16_t(c.output[6])<<8));
 if(entry+3>c.output.size() || c.output[entry]!=0x31 || c.output[entry+1]!=0x00 || c.output[entry+2]!=0x20){
  out.message="Decoded Z80 entry does not start with LD SP,$2000";return out;
 }
 if(defaults+16>rom.size()) {out.message="Truncated ROM default variables";return out;}
 out.initialRam.assign(8192,0);
 std::copy(c.output.begin(),c.output.end(),out.initialRam.begin());
 std::copy(d.output.begin(),d.output.end(),out.initialRam.begin()+0x1300);
 // 68000 SndDrvInit copies 16 default bytes to zDataStart at $1C00.
 std::copy(rom.begin()+defaults,rom.begin()+defaults+16,out.initialRam.begin()+0x1c00);
 out.found=true;out.romOffset=code;out.dataRomOffset=data;
 out.message="Kosinski Z80 program and secondary sound tables decoded; game IRQ/music command still required";
 return out;
}
}

// Sonic 3 standalone (original cartridge): M68K sound initialization at $1574
// copies $1BFE bytes directly from ROM to Z80 RAM $0000, then copies 16
// variables from $15D2 into Z80 $1C00. Unlike S3K there is NO Kosinski
// compression or separate secondary-data block at $1300.
namespace mda {
SonicDriverImage findSonic3StandaloneZ80Bootstrap(const std::vector<uint8_t>& rom) {
 SonicDriverImage out;
 uint32_t program=0,defaults=0;
 if(!findCopy(rom,0x0000,program) || !findCopy(rom,0x1C00,defaults)) {
   out.message="Sonic 3 standalone sound initialization pointers not found";return out;
 }
 constexpr size_t copyBytes=0x1BFE;
 if(program+copyBytes>rom.size() || defaults+16>rom.size()){
   out.message="Truncated Sonic 3 driver or variable initialization";return out;
 }
 // This is a conservative structural check, not a game identity check.
 if(rom[program]!=0xF3 || rom[program+1]!=0xF3 || rom[program+2]!=0xED || rom[program+3]!=0x56 || rom[program+4]!=0xC3){
   out.message="Sonic 3 Z80 reset header not recognized";return out;
 }
 const unsigned entry=unsigned(rom[program+5])|(unsigned(rom[program+6])<<8);
 if(entry+3>copyBytes || rom[program+entry]!=0x31 || rom[program+entry+1]!=0x00 || rom[program+entry+2]!=0x20){
   out.message="Sonic 3 Z80 entry point check failed";return out;
 }
 out.initialRam.assign(8192,0);
 std::copy(rom.begin()+program,rom.begin()+program+copyBytes,out.initialRam.begin());
 std::copy(rom.begin()+defaults,rom.begin()+defaults+16,out.initialRam.begin()+0x1C00);
 out.found=true;out.romOffset=program;out.dataRomOffset=defaults;
 out.message="Original Sonic 3 uncompressed Z80 image and 16 default variables loaded";
 return out;
}
}


// Sonic 2 (1992) loads its original Z80 program with a 68000-side
// Saxman variant. Do NOT pass this through the S3K Kosinski decoder.
// This extracts only the driver. Playback requires Sonic 2's distinct
// mailbox ($1B88), sound banks and per-song Saxman decoding.
namespace mda {
SonicDriverImage findSonic2Z80Bootstrap(const std::vector<uint8_t>& rom) {
 SonicDriverImage result;
 if(rom.size()<0x200){result.message="Truncated ROM";return result;}
 // LEA Snd_Driver(pc),A6; MOVE.W #compressed_bytes,D7; MOVEQ #0,D6
 // Use the actual 68000 relative displacement instead of assuming $EC0E8.
 size_t pos=0, start=0, length=0;
 for(size_t p=0; p+10<rom.size(); p+=2){
  if(rom[p]!=0x4D || rom[p+1]!=0xFA || rom[p+4]!=0x3E || rom[p+5]!=0x3C ||
     rom[p+8]!=0x7C || rom[p+9]!=0x00)continue;
  const int16_t disp=int16_t((unsigned(rom[p+2])<<8)|rom[p+3]);
  const int64_t candidate=int64_t(p)+2+disp;
  const unsigned candidateLength=(unsigned(rom[p+6])<<8)|rom[p+7];
  if(candidate<0 || candidateLength<32 || candidateLength>8192 ||
     uint64_t(candidate)+candidateLength>rom.size())continue;
  pos=p;start=size_t(candidate);length=candidateLength;break;
 }
 if(!length){result.message="Sonic 2 Saxman sound-init pointers not found";return result;}
 std::vector<uint8_t> decoded;
 decoded.reserve(8192);
 size_t at=start; uint8_t flags=0;unsigned bits=0;
 try {
  while(at<start+length){
   if(!bits){flags=rom[at++];bits=8;}
   const bool literal=(flags&1)!=0;flags>>=1;--bits;
   if(literal){
     if(at>=start+length)break;
     if(decoded.size()>=8192)throw std::runtime_error("Decoded program exceeds Z80 RAM");
     decoded.push_back(rom[at++]);
   }else{
     if(at+2>start+length)break;
     const unsigned lo=rom[at++], hi=rom[at++];
     const unsigned count=(hi&0xf)+3;
     if(decoded.size()+count>8192)throw std::runtime_error("Decoded program exceeds Z80 RAM");
     const unsigned offset=(((hi&0xf0)<<4)|lo)+0x12;
     int64_t source=int64_t((decoded.size()&~size_t(0xfff))|(offset&0xfff));
     if(source>int64_t(decoded.size()))source-=0x1000;
     for(unsigned i=0;i<count;++i,++source){
       if(source>=int64_t(decoded.size()))throw std::runtime_error("Invalid Saxman backreference");
       decoded.push_back(source<0?0:decoded[size_t(source)]);
     }
   }
  }
 }catch(const std::exception& e){result.message=e.what();return result;}
 if(decoded.size()<64 || decoded[0]!=0xF3 || decoded[1]!=0x31){
   result.message="Decompressed data is not a recognized Sonic 2 Z80 program";return result;
 }
 result.initialRam.assign(8192,0);
 std::copy(decoded.begin(),decoded.end(),result.initialRam.begin());
 result.romOffset=uint32_t(start);result.dataRomOffset=uint32_t(pos);
 result.found=true;
 result.message="Sonic 2 Saxman Z80 driver extracted ("+std::to_string(decoded.size())+" bytes); original Sonic 2 Z80 image recognized";
 return result;
}
}

// Sonic 1 stores its Z80 DAC-only program as a Kosinski stream and boots it
// with LEA DACDriver,A0; LEA $A00000,A1; BSR KosDec. Unlike the 68000 SMPS,
// this code must run continuously to write original ROM PCM to YM2612 $2A.
namespace mda {
SonicDriverImage findSonic1DacZ80Bootstrap(const std::vector<uint8_t>& rom) {
    SonicDriverImage out;
    uint32_t source=0;
    if (!findCopy(rom,0x0000,source)) {
        out.message="Sonic 1 DAC loader source pointer not found";return out;
    }
    auto decompressed=decompressKosinski(rom,source,0x1ffc);
    if (!decompressed.ok || decompressed.output.size()<0x200 ||
        decompressed.output.size()>0x1ffc) {
        out.message="Invalid Sonic 1 compressed Z80 DAC driver: "+decompressed.error;
        return out;
    }
    const auto& b=decompressed.output;
    // Stock Sonic 1: DI, DI, DI, LD SP,$1FFC, LD HL,$4000.
    if (b[0]!=0xf3 || b[1]!=0xf3 || b[2]!=0xf3 ||
        b[3]!=0x31 || b[4]!=0xfc || b[5]!=0x1f ||
        b[6]!=0xdd || b[7]!=0x21 || b[8]!=0 || b[9]!=0x40) {
        out.message="Sonic 1 DAC program reset signature not recognized";
        return out;
    }
    out.initialRam.assign(8192,0);
    std::copy(b.begin(),b.end(),out.initialRam.begin());
    out.found=true;out.romOffset=source;
    out.message="Original compressed Sonic 1 Z80 DAC driver decoded from cartridge ROM";
    return out;
}
}
