#include "hardware/rom_catalog.h"
#include "hardware/sonic1_sound_entry.h"
#include "hardware/m68k_driver.h"
#include "hardware/vgm_trace.h"
#include "hardware/wav_render.h"
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <vector>
// Experimental bare-M68K execution of the actual ROM UpdateMusic subroutine.
// This diagnostic is deliberately separate from the stable GUI: Sonic 1 DAC
// Z80 decompression and full sound RAM bootstrap are not emulated yet.
int main(int argc,char** argv){
 if(argc<3 || argc>6){
   std::cerr<<"Usage: mda_sonic1_68k_live_probe <Sonic1.bin> <output.vgm> [music_id_hex=81] [seconds=5] [50|60]\n";
   return 2;
 }
 std::ifstream in(argv[1],std::ios::binary);
 if(!in){std::cerr<<"Cannot open user ROM\n";return 2;}
 std::vector<uint8_t> rom{std::istreambuf_iterator<char>(in),{}};
 const auto info=mda::inspectRom(rom);
 if(!info.valid || info.family!=mda::SonicRomFamily::Sonic1){
   std::cerr<<"Not a recognized Sonic 1 ROM\n";return 3;
 }
 const auto entry=mda::locateSonic1SoundEntry(rom);
 if(!entry.found){std::cerr<<entry.explanation<<"\n";return 4;}
 unsigned id=0x81,seconds=5,hz=60;
 try {
   if(argc>=4)id=std::stoul(argv[3],nullptr,16);
   if(argc>=5)seconds=std::stoul(argv[4]);
   if(argc>=6)hz=std::stoul(argv[5]);
 } catch (...) {std::cerr<<"Invalid parameter\n";return 2;}
 if(id<0x81 || id>0x93 || seconds<1 || seconds>30 || (hz!=50 && hz!=60)){
   std::cerr<<"Specify original music ID 81..93, seconds 1..30 and region 50/60\n";return 2;
 }
 std::cout<<"Verified ROM UpdateMusic $"<<std::hex<<entry.update<<std::dec
    <<" referenced by "<<entry.callSites<<" JSR instructions\n";
 mda::SoundBus bus;
 bus.loadRom(rom.data(),rom.size());
 mda::M68KDriver cpu(bus);
 cpu.load(rom.data(),rom.size());
 // The stock driver needs an idle DAC status ($A01FFD bit 7 clear).
 // Memory is otherwise reset, as in the early sound-driver bootstrap.
 // At reset, $FFF009 has to be $80 (empty sound ID); previous
 // versions left it zero, so CycleSoundQueue would reject every new song.
 if(cpu.memory().read8(0xfff009)!=0x80){
   std::cerr<<"Sonic 1 sound RAM bootstrap failed (sound ID not $80)\n";
   return 5;
 }
 cpu.queueSound(uint8_t(id));
 std::cout<<"SMPS initial sound ID $80 and queued music $"<<std::hex<<id<<std::dec<<"\n";
 constexpr uint64_t ntsc68k=7670454, pal68k=7600489;
 const uint64_t clk=hz==50?pal68k:ntsc68k;
 unsigned completed=0,failed=0;
 for(unsigned frame=0;frame<seconds*hz;++frame){
   // Timestamp writes at each frame boundary (in 68000 cycles), retaining
   // their order within the frame. Detailed cycle timing remains approximate.
   bus.setCycle((uint64_t(frame)*clk)/hz);
   if(cpu.callSubroutine(entry.update,300000))++completed;
   else {++failed;std::cerr<<"68000 routine did not return at frame "<<frame
     <<" (PC=$"<<std::hex<<cpu.pc()<<std::dec<<")\n";break;}
 }
 unsigned fm=0,psg=0;
 for(const auto& w:bus.trace())(w.chip==mda::Chip::YM2612?fm:psg)++;
 std::cout<<"After execution: sound ID $"<<std::hex<<unsigned(cpu.memory().read8(0xfff009))
          <<", queue $"<<unsigned(cpu.memory().read8(0xfff00a))<<std::dec<<"\n";
 std::cout<<"Frames completed "<<completed<<", failures "<<failed
          <<", YM bus writes "<<fm<<", PSG writes "<<psg<<"\n";
 if(!fm && !psg){std::cerr<<"No chip writes: driver initialization is incomplete\n";return 5;}
 auto vgm=mda::traceToVgm(bus.trace(),uint64_t(completed)*clk/hz,
   uint32_t(clk),uint32_t(clk),uint32_t(clk/2));
 if(!mda::writeVgm(argv[2],vgm)){std::cerr<<"Cannot save VGM\n";return 6;}
 std::cout<<"Saved experimental ROM-driven VGM "<<argv[2]<<"\n"
   <<"WARNING: full DAC playback and chip-accurate event times are NOT verified.\n";
 return failed?5:0;
}
