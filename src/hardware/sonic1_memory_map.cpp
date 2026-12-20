#include "sonic1_memory_map.h"
#include <stdexcept>
namespace mda {
void Sonic1MemoryMap::setRom(const uint8_t* data,size_t count){
 if(!data && count)throw std::invalid_argument("Invalid 68000 ROM buffer");
 if(count)rom_.assign(data,data+count);else rom_.clear();
}
void Sonic1MemoryMap::reset(){
 mainRam_.fill(0);z80BusRequested_=false;z80ResetAsserted_=false;
}
void Sonic1MemoryMap::initializeSoundDriverIdle(){
 // Sonic 1's original 68000 FM writer polls YM2612 status bit 7
 // before it writes either FM port. YM register/address latches are NOT
 // readable status: reporting the last written register byte (often >=$80)
 // as the busy flag traps the SMPS driver in its polling loop.
 // This is a Sonic-1-specific SoundBus; no shared Z80-engine behavior changes.
 bus_.emulateYmStatusReads(true);
 // Sonic 1 SMPS RAM offset 9: v_sound_id.  The 68000 sound queue
 // checks this against $80 before accepting a new track.
 mainRam_[0xf009]=0x80;
 // The original Sonic 1 UpdateMusic at $071B4C contains:
 //   BTST #7,($A01FFD).L ; BEQ.S .driverinput
 // If bit 7 is CLEAR, the original 68000 driver advances to SMPS.
 // If bit 7 is SET, it releases Z80 and BRA.S UpdateMusic: an endless
 // retry loop when the DAC status never changes. Prior builds seeded
 // $80 here, erroneously forcing that loop at frame 0.
 // The stubbed audio-only Z80 RAM must indicate 'ready' (bit 7 clear).
 // The real Z80 DAC loader/PCM playback remains separate future work.
 bus_.m68kWrite8(0xa01ffd,0x00);
}
bool Sonic1MemoryMap::acknowledgeDacBetweenFrames(){
 // The original Z80 DAC player clears its busy flag as it consumes a
 // sample request. No Z80 runs yet in the Sonic 1 sound-only backend.
 // Leaving the flag set causes UpdateMusic to retry forever on the next
 // VBlank. Do not clear any other Z80 RAM bytes or sound commands.
 const uint8_t status=bus_.m68kRead8(0xa01ffd);
 if(!(status&0x80))return false;
 bus_.m68kWrite8(0xa01ffd,uint8_t(status&~0x80));
 return true;
}
uint8_t Sonic1MemoryMap::read8(uint32_t address) const {
 const uint32_t a=address&0xffffff;
 if(a<rom_.size())return rom_[a];
 // The Mega Drive mirrors 64 KiB of work RAM at $E00000-$FFFFFF.
 if(a>=0xe00000)return mainRam_[a&0xffff];
 if(a>=0xa00000 && a<=0xa01fff)return bus_.m68kRead8(a);
 if(a>=0xa04000 && a<=0xa04003)return bus_.m68kRead8(a);
 // The stock SMPS UpdateMusic routine waits until Z80 bus is granted.
 if(a==0xa11100 || a==0xa11101)return 0; // synchronous grant in audio-only mode
 if(a==0xa11200 || a==0xa11201)return z80ResetAsserted_?0:1;
 // A deterministic open-bus stand-in for VDP/control registers.
 return 0xff;
}
uint16_t Sonic1MemoryMap::read16(uint32_t address) const {
 return uint16_t((uint16_t(read8(address))<<8)|read8(address+1));
}
uint32_t Sonic1MemoryMap::read32(uint32_t address) const {
 return (uint32_t(read16(address))<<16)|read16(address+2);
}
void Sonic1MemoryMap::write8(uint32_t address,uint8_t value){
 const uint32_t a=address&0xffffff;
 if(a>=0xe00000){mainRam_[a&0xffff]=value;return;}
 if(a==0xa11100 || a==0xa11101){z80BusRequested_=(value&1)!=0;return;}
 if(a==0xa11200 || a==0xa11201){z80ResetAsserted_=(value&1)==0;return;}
 bus_.m68kWrite8(a,value);
}
void Sonic1MemoryMap::write16(uint32_t address,uint16_t value){
 const uint32_t a=address&0xffffff;
 if(a==0xa11100){z80BusRequested_=(value&0x100)!=0;return;}
 if(a==0xa11200){z80ResetAsserted_=(value&0x100)==0;return;}
 write8(a,uint8_t(value>>8));write8(a+1,uint8_t(value));
}
void Sonic1MemoryMap::write32(uint32_t address,uint32_t value){
 write16(address,uint16_t(value>>16));write16(address+2,uint16_t(value));
}
}
