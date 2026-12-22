#include "rom_audio.h"
#include "m68k_driver.h"
#include "sonic1_sound_entry.h"
#include "audio_bus.h"
#include "sonic_driver_image.h"
#include "sfx_dispatch.h"
#include "z80_driver.h"
#include <algorithm>
#include <atomic>
#include <stdexcept>
#include <string>
#include <sstream>
#include <iomanip>

namespace mda {
struct Sonic1MusicStream::Impl {
    SoundBus bus;
    M68KDriver cpu;
    Z80Driver dacZ80;
    bool originalDac=false;
    uint64_t dacClock=3579545u;
    uint64_t dacFrameRemainder=0;
    uint64_t dacFrameBase=0;
    uint64_t dacCpuBase=0;
    uint32_t update=0;
    uint32_t clock=7670454;
    int hz=60;
    uint64_t frames=0;
    uint64_t samples=0;
    uint64_t events=0;
    uint64_t cycleTimeline=0;
    uint64_t fractionalFrameCycles=0;
    bool first=true;
    bool fadeActive=false;
    bool fadeFinished=false;
    int addr[2]={-1,-1};
    std::atomic<int> targetHz{0};
    std::atomic<int> fadeSeconds{0};
    std::atomic<uint8_t> nextMusic{0};
    std::atomic<uint8_t> command{0};
    std::atomic<uint8_t> sfxCommand{0};
    unsigned fadeElapsed=0;
    unsigned fadeFrames=0;

    Impl(const std::vector<uint8_t>& rom,uint8_t id,int region):cpu(bus),dacZ80(bus) {
        if(region!=50 && region!=60)throw std::invalid_argument("Sonic 1 requires 50 or 60 Hz");
        const auto entry=locateSonic1SoundEntry(rom);
        if(!entry.found)throw std::runtime_error("Unsupported Sonic 1 ROM sound routine: "+entry.explanation);
        update=entry.update;
        hz=region;
        clock=hz==50?7600489u:7670454u;
        bus.loadRom(rom.data(),rom.size());
        cpu.load(rom.data(),rom.size());
        const auto dacImage=findSonic1DacZ80Bootstrap(rom);
        if(dacImage.found){
            // Same ROM and SoundBus as the 68000: Z80 DAC requests written to
            // $A01FFF are consumed by the real original Z80 machine code.
            dacZ80.load(dacImage.initialRam.data(),dacImage.initialRam.size());
            bus.emulateYmStatusReads(true);
            dacClock=hz==50?3546895u:3579545u;
            dacZ80.setSoundCycleMapper([this](uint64_t t)->uint64_t {
                return dacFrameBase + (t>=dacCpuBase ?
                   ((t-dacCpuBase)*uint64_t(clock))/dacClock : 0u);
            });
            // Boot the driver through its DI/LD SP/bank-load sequence before
            // the first 68000 UpdateMusic request. No synthetic DAC audio.
            dacZ80.runCycles(1024);
            bus.clearTrace();
            originalDac=true;
        }
        cpu.queueSound(id);
    }
    static void put32(std::vector<uint8_t>& v,size_t at,uint32_t x){
        for(int i=0;i<4;i++)v[at+i]=uint8_t(x>>(i*8));
    }
    static void wait(std::vector<uint8_t>& v,uint64_t delta){
        while(delta){
            unsigned n=unsigned(std::min<uint64_t>(delta,65535));
            v.push_back(0x61);v.push_back(uint8_t(n));v.push_back(uint8_t(n>>8));
            delta-=n;
        }
    }
    RomAudioChunk advance(unsigned count){
        RomAudioChunk out;
        if(count==0 || count>3600){out.error="Invalid Sonic 1 frame count";return out;}
        auto& v=out.vgm;
        if(first){
            v.assign(0x40,0);v[0]='V';v[1]='g';v[2]='m';v[3]=' ';
            put32(v,8,0x150);put32(v,0x0c,3579545u);
            put32(v,0x2c,7670454u);put32(v,0x34,12u);
            put32(v,0x24,uint32_t(hz));
        }
        uint64_t at=samples;
        for(unsigned f=0;f<count;f++){
            const int r=targetHz.exchange(0);
            if((r==50 || r==60) && r!=hz){
                hz=r; // preserve the VGM timeline clock across a region switch
                dacClock=hz==50?3546895u:3579545u;
                fractionalFrameCycles=0;dacFrameRemainder=0;
            }
            const int seconds=fadeSeconds.exchange(0);
            if(seconds>0){
                // The original SMPS fade command is performed by the 68000
                // driver, not by resampling any prerecorded song.
                fadeActive=true;fadeFinished=false;fadeElapsed=0;
                fadeFrames=unsigned(seconds*hz);
                command.store(0xe0);
            }
            const uint8_t cmd=command.exchange(0);
            if(cmd){
                cpu.queueSound(cmd);
                if(cmd>=0x81 && cmd<=0x93){
                    out.songSwitched=true;out.switchedMusicId=cmd;
                    fadeActive=false;fadeFinished=false;
                }
            }
            // SFX use the game's second SMPS sound queue, not the BGM slot.
            // Original 68000 driver handles priority and channel override.
            if(const auto sfx=sfxCommand.exchange(0))
                cpu.queueSfx(sfx);
            // Start the sound co-processor's frame at the same emulated time
            // as 68000 VBlank. Real hardware runs both CPUs simultaneously.
            // If the original DAC writer happens to hold its brief busy flag
            // at this boundary, step the real Z80 until it releases the flag
            // before running 68000 UpdateMusic. Without this handoff, the
            // single-threaded emulator could block on a busy flag forever.
            if(originalDac){
                dacFrameBase=cycleTimeline;
                dacCpuBase=dacZ80.cycles();
                unsigned spins=0;
                while((bus.z80RamRead(0x1ffd)&0x80) && spins++<1000)
                    dacZ80.runCycles(8);
            }else if(frames>0){
                cpu.acknowledgeDacBetweenFrames();
            }
            // The SMPS writes occur just after a completed Z80 handshake.
            bus.setCycle(cycleTimeline + (originalDac ?
                (dacZ80.cycles()-dacCpuBase)*uint64_t(clock)/dacClock : 0u));
            if(!cpu.callSubroutine(update,300000)){
                std::ostringstream error;
                error<<"Sonic 1 original UpdateMusic failed to return at frame "<<frames
                     <<" (PC=$"<<std::hex<<std::uppercase<<cpu.lastStopPc()
                     <<", DAC=$"<<std::setw(2)<<std::setfill('0')<<unsigned(cpu.read8(0xa01ffd))
                     <<std::dec<<")";
                out.error=error.str();
                return out;
            }
            if(originalDac){
                // The Z80 does not use VBlank interrupts for Sonic 1 DAC.
                // Run continuously at the console Z80 clock for one frame.
                dacFrameRemainder+=dacClock;
                const uint64_t frameCycles=dacFrameRemainder/unsigned(hz);
                dacFrameRemainder%=unsigned(hz);
                const uint64_t consumed=dacZ80.cycles()-dacCpuBase;
                if(frameCycles>consumed)dacZ80.runCycles(frameCycles-consumed);
            }
            ++frames;
            ++events;
            fractionalFrameCycles+=clock;
            cycleTimeline+=fractionalFrameCycles/unsigned(hz);
            fractionalFrameCycles%=unsigned(hz);
            if(fadeActive){
                ++fadeElapsed;
                if(fadeElapsed>=fadeFrames){
                    if(uint8_t next=nextMusic.exchange(0)){
                        command.store(next);
                        fadeActive=false;
                    } else {fadeFinished=true;}
                }
            }
        }
        // Convert traced raw YM2612 address/data pairs and PSG writes to
        // appendable VGM commands. No PCM/audio rendering is hardcoded.
        for(const auto& w:bus.trace()){
            const uint64_t time=(w.z80Cycle*44100ull)/uint64_t(clock);
            if(time>at){wait(v,time-at);at=time;}
            if(w.chip==Chip::PSG){v.push_back(0x50);v.push_back(w.value);continue;}
            const unsigned port=w.port&3;
            const unsigned side=port>>1;
            if(!(port&1))addr[side]=w.value;
            else if(addr[side]>=0){
                v.push_back(side?0x53:0x52);
                v.push_back(uint8_t(addr[side]));v.push_back(w.value);
            }
        }
        bus.clearTrace();
        const uint64_t end=(cycleTimeline*44100ull)/uint64_t(clock);
        // Region changes are relative to timeline, not to the total number
        // of old 50/60Hz frames. Always produce exactly one frame of PCM time.
        const uint64_t endSample=end;
        if(endSample>at){wait(v,endSample-at);at=endSample;}
        samples=at;
        v.push_back(0x66);
        if(first){
            put32(v,4,uint32_t(v.size()-4));
            put32(v,0x18,uint32_t(samples));
            first=false;
        }
        out.totalSamples=samples;
        out.fadeFinished=fadeFinished;
        return out;
    }
};
Sonic1MusicStream::Sonic1MusicStream(const std::vector<uint8_t>& rom,uint8_t id,int region)
  :impl_(std::make_unique<Impl>(rom,id,region)){}
Sonic1MusicStream::~Sonic1MusicStream()=default;
RomAudioChunk Sonic1MusicStream::advanceFrames(unsigned count){return impl_->advance(count);}
void Sonic1MusicStream::sendCommand(uint8_t id){impl_->command.store(id);}
void Sonic1MusicStream::sendSfx(uint8_t id){if(isSfxId(SonicRomFamily::Sonic1,id))impl_->sfxCommand.store(id);}
void Sonic1MusicStream::beginFade(unsigned seconds){if(seconds)impl_->fadeSeconds.store(int(seconds));}
void Sonic1MusicStream::queueSongAfterFade(uint8_t id){impl_->nextMusic.store(id);}
void Sonic1MusicStream::cancelQueuedSong(){impl_->nextMusic.store(0);}
void Sonic1MusicStream::requestRegion(int hz){if(hz==50||hz==60)impl_->targetHz.store(hz);}
RomTimingDiagnostics Sonic1MusicStream::timingDiagnostics() const {
    RomTimingDiagnostics d;
    d.region=impl_->hz;d.generatedFrames=impl_->frames;d.totalSamples=impl_->samples;
    return d;
}
}
