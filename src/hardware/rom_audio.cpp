#include "rom_audio.h"
#include "sonic_driver_image.h"
#include "rom_catalog.h"
#include "sfx_dispatch.h"
#include "fade_transition.h"
#include "original_fade_clock.h"
#include "sonic2_fade_clock.h"
#include <atomic>
#include "z80_driver.h"
#include "vgm_trace.h"
#include <algorithm>
#include <exception>
#include <atomic>
namespace mda {
RomAudioResult renderSonic3KRom(const std::vector<uint8_t>& rom, uint8_t musicId,
                                unsigned seconds, int region) {
    RomAudioResult result;
    if (rom.empty() || seconds==0 || seconds>300 || (region!=50 && region!=60)) {
        result.error="Invalid ROM, duration, or region"; return result;
    }
    const auto family=inspectRom(rom).family;
    auto image=(family==SonicRomFamily::Sonic2 ? findSonic2Z80Bootstrap(rom) :
                family==SonicRomFamily::Sonic3 ? findSonic3StandaloneZ80Bootstrap(rom) : findSonic3KZ80Bootstrap(rom));
    if(!image.found) {result.error="No supported Sonic 3K sound driver found: "+image.message;return result;}
    try {
        SoundBus bus;
        Z80Driver cpu(bus);
        cpu.load(image.initialRam.data(),image.initialRam.size());
        bus.emulateYmStatusReads(family==SonicRomFamily::Sonic2);
        bus.loadRom(rom.data(),rom.size());
        cpu.runCycles(500000);
        bus.z80Write(family==SonicRomFamily::Sonic2?0x1b88:0x1c0a,musicId);
        bus.z80Write(family==SonicRomFamily::Sonic2?0x1b97:0x1c02,region==50?1:0);
        // 3,546,895 Hz nominal PAL clock; NTSC clock approx. 3,579,545 Hz.
        const uint32_t cpuClock=region==50?3546895u:3579545u;
        const uint32_t ymClock=region==50?7600489u:7670454u;
        const unsigned frames=seconds*unsigned(region);
        for(unsigned frame=0;frame<frames;++frame) {
            cpu.requestInterrupt();
            // Carry fractional cycles across frames instead of discarding remainder.
            const uint64_t target=(uint64_t(frame+1)*cpuClock)/unsigned(region);
            if(cpu.cycles()<target+500000ull) cpu.runCycles(target+500000ull-cpu.cycles());
        }
        for(const auto& w: bus.trace())
            (w.chip==Chip::YM2612?result.ymWrites:result.psgWrites)++;
        if(result.ymWrites==0 && result.psgWrites==0) {
            result.error="Driver did not emit sound chip writes"; return result;
        }
        result.vgm=traceToVgm(bus.trace(),cpu.cycles(),cpuClock,ymClock,cpuClock);
    } catch(const std::exception& ex) {result.error=ex.what();}
    return result;
}
}

#include <memory>
#include <stdexcept>
namespace mda {
struct Sonic3KStream::Impl {
    SoundBus bus;
    Z80Driver cpu;
    uint32_t clock;
    uint32_t ymClock;
    int hz;
    // Region commands arrive on the UI/audio thread and are applied solely by
    // the frame-rendering worker. No concurrent access to SoundBus/Z80.
    std::atomic<int> requestedRegion{0};
    uint64_t regionAnchorFrame=0;
    uint64_t regionAnchorCycle=500000;
    uint64_t completedFrames=0;
    uint64_t previousSample=0;
    int lastAddress[2]={-1,-1};
    bool first=true;
    std::atomic<uint8_t> queuedCommand{0};
    std::atomic<uint8_t> queuedSfx{0};
    std::atomic<uint8_t> nextMusic{0};
    bool fadeStarted=false;
    bool fadeCountObserved=false;
    bool fadeEnded=false;
    OriginalFadeClock fadeClock;
    Sonic2FadeClock sonic2FadeClock;
    bool sonic2=false;
    std::atomic<uint64_t> diagnosticFrames{0};
    std::atomic<uint64_t> diagnosticPendingBefore{0};
    std::atomic<uint64_t> diagnosticPendingAfter{0};
    std::atomic<uint64_t> diagnosticSamples{0};
    std::atomic<int> diagnosticTempoTimeout{0}, diagnosticCurrentTempo{0}, diagnosticPalFlag{0};
    std::atomic<unsigned> requestedFadeFrames{0};
    explicit Impl(const std::vector<uint8_t>& rom, uint8_t id, int region)
      : cpu(bus),clock(region==50?3546895u:3579545u),
        ymClock(region==50?7600489u:7670454u),hz(region) {
        if(hz!=50 && hz!=60) throw std::invalid_argument("Bad region");
        const auto family=inspectRom(rom).family;
        sonic2=(family==SonicRomFamily::Sonic2);
        const auto image=(sonic2 ? findSonic2Z80Bootstrap(rom) :
                          family==SonicRomFamily::Sonic3 ? findSonic3StandaloneZ80Bootstrap(rom) : findSonic3KZ80Bootstrap(rom));
        if(!image.found) throw std::runtime_error(image.message);
        cpu.load(image.initialRam.data(),image.initialRam.size());
        bus.emulateYmStatusReads(sonic2);
        bus.loadRom(rom.data(),rom.size());
        cpu.runCycles(500000);
        bus.z80Write(sonic2?0x1b88:0x1c0a,id);
        if(sonic2){
            // Sonic 2 enables PAL double music updates only when BOTH the
            // RAM IsPalFlag ($1B97) and the Z80 program byte ($0007) are set.
            // The stock driver image has $0007=0, so setting IsPalFlag alone
            // silently disabled PAL compensation and music ran ~5/6 speed.
            // Seed the PAL update countdown at $12FE to avoid the zero -> 255
            // underflow delaying the first compensated frame.
            bus.z80Write(0x0007,hz==50?1:0);
            bus.z80Write(0x12fe,5);
            bus.z80Write(0x1b97,hz==50?1:0);
        }else{
            bus.z80Write(0x1c02,hz==50?1:0);
        }
    }
    uint64_t sampleAt(uint64_t cycles) const {
        return (cycles*44100ULL+clock/2)/clock;
    }
    static void wait(std::vector<uint8_t>& out,uint64_t count) {
        while(count) {
            const auto n=static_cast<unsigned>(std::min<uint64_t>(count,65535));
            out.push_back(0x61);out.push_back(uint8_t(n));out.push_back(uint8_t(n>>8));
            count-=n;
        }
    }
    static void put32(std::vector<uint8_t>& v,size_t p,uint32_t val) {
        for(int i=0;i<4;i++)v[p+i]=uint8_t(val>>(8*i));
    }
    RomAudioChunk advanceFrames(unsigned frames) {
        RomAudioChunk result;
        if(frames==0 || frames>unsigned(hz)*60){result.error="Bad frame count";return result;}
        for(unsigned f=0;f<frames;f++) {
            // Live region transitions MUST NOT reset CPU/RAM, sound chips,
            // fade state or the appendable PCM/VGM sample timeline.
            // A fresh epoch for the frame scheduler prevents old PAL/NTSC
            // cumulative rounding from contaminating the new rate.
            const int newRegion=requestedRegion.exchange(0, std::memory_order_acq_rel);
            if((newRegion==50 || newRegion==60) && newRegion!=hz){
                hz=newRegion;
                regionAnchorFrame=completedFrames;
                regionAnchorCycle=cpu.cycles();
                if(sonic2){
                    // Change the driver compensation at the frame boundary,
                    // without resetting its song, envelope, chip or fade state.
                    bus.z80Write(0x0007,hz==50?1:0);
                    bus.z80Write(0x1b97,hz==50?1:0);
                    if(hz==50)bus.z80Write(0x12fe,5);
                }else{
                    bus.z80Write(0x1c02,hz==50?1:0);
                }
            }
            bool switchedOnThisFrame=false;
            // Write to the actual 68K->Z80 music command mailbox.
            // Only the worker advancing this CPU ever touches bus RAM.
            const unsigned fadeRequest=requestedFadeFrames.exchange(0);
            if(fadeRequest){
                if(sonic2)sonic2FadeClock.begin(fadeRequest);
                else fadeClock.begin(fadeRequest);
                fadeStarted=true;fadeCountObserved=false;fadeEnded=false;
                queuedCommand.store(sonic2?0xF9:0xE1);
            }
            const uint8_t command=queuedCommand.exchange(0);
            if(command){
                bus.z80Write(sonic2?0x1b88:0x1c0a,command);
                if(command==(sonic2?0xF9:0xE1) || (!sonic2 && command==0xE5)){
                    fadeStarted=true;fadeCountObserved=false;fadeEnded=false;
                    if(sonic2){if(!sonic2FadeClock.active())sonic2FadeClock.begin(unsigned(hz)*5);}
                    else if(!fadeClock.active()) fadeClock.begin(unsigned(hz)*5);
                } else if(sonic2 || (command != 0xE2 && command != 0xE3)) {
                    // This command starts a new song in the SAME Z80 instance.
                    fadeStarted=false;fadeCountObserved=false;fadeEnded=false;
                    fadeClock.cancel();sonic2FadeClock.cancel();
                    switchedOnThisFrame=true;
                }
            }
            // Each original Z80 driver has a separate SFX input mailbox.
            // Never route SFX via queuedCommand: that path cancels fades and
            // tells the player it switched music.
            if(const uint8_t sfx=queuedSfx.exchange(0)){
                const uint16_t sfxMailbox=sonic2?sonic2SfxQueue:sonic3SfxQueue;
                bus.z80Write(sfxMailbox,sfx);
            }
            if(switchedOnThisFrame){result.songSwitched=true;result.switchedMusicId=command;}
            if(sonic2)sonic2FadeClock.prepare(bus);
            else fadeClock.prepare(bus);
            // Detect delayed/unserviced Z80 VBlank interrupts without altering
            // their timing or the CPU instruction stream.
            if(sonic2 && cpu.interruptPending())diagnosticPendingBefore.fetch_add(1,std::memory_order_relaxed);
            cpu.requestInterrupt();
            ++completedFrames;
            const uint64_t target=regionAnchorCycle+
                ((completedFrames-regionAnchorFrame)*uint64_t(clock))/unsigned(hz);
            if(cpu.cycles()<target)cpu.runCycles(target-cpu.cycles());
            if(sonic2){
                diagnosticFrames.store(completedFrames,std::memory_order_relaxed);
                if(cpu.interruptPending())diagnosticPendingAfter.fetch_add(1,std::memory_order_relaxed);
                diagnosticTempoTimeout.store(bus.z80RamRead(0x1B81),std::memory_order_relaxed);
                diagnosticCurrentTempo.store(bus.z80RamRead(0x1B82),std::memory_order_relaxed);
                diagnosticPalFlag.store(bus.z80RamRead(0x1B97),std::memory_order_relaxed);
            }
            if(fadeStarted){
                if(sonic2)sonic2FadeClock.observe(bus);
                else fadeClock.observe(bus);
                const uint8_t remaining=bus.z80RamRead(sonic2?0x1b84:0x1c0d);
                if(remaining)fadeCountObserved=true;
                // Trigger the new music while the old song still has two fade
                // steps left. The next frame executes the normal Sonic 3K
                // music mailbox command; no audio device or FM/PSG reset.
                if(shouldQueueNextSong(fadeStarted,fadeCountObserved,remaining,nextMusic.load())
                   && (sonic2 ? sonic2FadeClock.elapsedFrames()+3>=sonic2FadeClock.totalFrames() :
                       fadeClock.elapsedFrames()+3>=fadeClock.totalFrames())) {
                    const uint8_t next=nextMusic.exchange(0);
                    if(next)queuedCommand.store(next);
                }
                if((sonic2?sonic2FadeClock.finished():fadeClock.finished()) && queuedCommand.load()==0)fadeEnded=true;
            }
        }
        result.fadeFinished=fadeEnded;
        auto &out=result.vgm;
        if(first) {
            out.assign(0x40,0);
            out[0]='V';out[1]='g';out[2]='m';out[3]=' ';
            put32(out,8,0x150);put32(out,0x0c,clock);put32(out,0x24,uint32_t(hz));
            put32(out,0x2c,ymClock);put32(out,0x34,0x0c);
        }
        for(const auto& w:bus.trace()) {
            const uint64_t at=sampleAt(w.z80Cycle);
            if(at>previousSample){wait(out,at-previousSample);previousSample=at;}
            if(w.chip==Chip::PSG){out.push_back(0x50);out.push_back(w.value);continue;}
            const unsigned port=w.port&3,side=port/2;
            if((port&1)==0)lastAddress[side]=w.value;
            else if(lastAddress[side]>=0){
                out.push_back(side?0x53:0x52);
                out.push_back(uint8_t(lastAddress[side]));out.push_back(w.value);
            }
        }
        bus.clearTrace();
        const uint64_t end=sampleAt(cpu.cycles());
        if(end>previousSample){wait(out,end-previousSample);previousSample=end;}
        out.push_back(0x66); // appendable stream terminator
        result.totalSamples=previousSample;
        if(sonic2)diagnosticSamples.store(previousSample,std::memory_order_relaxed);
        if(first){
            put32(out,4,uint32_t(out.size()-4));
            put32(out,0x18,uint32_t(result.totalSamples));
            first=false;
        }
        return result;
    }
};
Sonic3KStream::Sonic3KStream(const std::vector<uint8_t>& rom,uint8_t id,int hz)
:impl_(std::make_unique<Impl>(rom,id,hz)){}
Sonic3KStream::~Sonic3KStream()=default;
RomAudioChunk Sonic3KStream::advance(unsigned seconds){
    if(seconds==0 || seconds>60){RomAudioChunk r;r.error="Bad chunk duration";return r;}
    return impl_->advanceFrames(seconds*unsigned(impl_->hz));
}
RomAudioChunk Sonic3KStream::advanceFrames(unsigned frames){return impl_->advanceFrames(frames);}
void Sonic3KStream::sendCommand(uint8_t command){
    // An immediate song selection must also cancel an unconsumed fade
    // request, otherwise the worker could overwrite this music command with $E1.
    if(command!=0xE1 && command!=0xE5 && command!=0xE2 && command!=0xE3 && command!=0xF9)
        impl_->requestedFadeFrames.store(0);
    impl_->queuedCommand.store(command);
}
void Sonic3KStream::sendSfx(uint8_t id){
    if(isSfxId(impl_->sonic2?SonicRomFamily::Sonic2:SonicRomFamily::Sonic3,id))impl_->queuedSfx.store(id);
}
void Sonic3KStream::queueSongAfterFade(uint8_t id){impl_->nextMusic.store(id);}
void Sonic3KStream::cancelQueuedSong(){impl_->nextMusic.store(0);}
void Sonic3KStream::requestRegion(int hz){
    if(hz==50 || hz==60)impl_->requestedRegion.store(hz,std::memory_order_release);
}
void Sonic3KStream::beginFade(unsigned seconds){
    if(seconds==0 || seconds>60) return;
    impl_->requestedFadeFrames.store(unsigned(impl_->hz)*seconds);
}
}

namespace mda {
RomTimingDiagnostics Sonic3KStream::timingDiagnostics() const {
    RomTimingDiagnostics d;
    d.region=impl_->hz;
    d.tempoTimeout=impl_->diagnosticTempoTimeout.load(std::memory_order_relaxed);
    d.currentTempo=impl_->diagnosticCurrentTempo.load(std::memory_order_relaxed);
    d.palFlag=impl_->diagnosticPalFlag.load(std::memory_order_relaxed);
    d.generatedFrames=impl_->diagnosticFrames.load(std::memory_order_relaxed);
    d.pendingBeforeVblank=impl_->diagnosticPendingBefore.load(std::memory_order_relaxed);
    d.pendingAfterVblank=impl_->diagnosticPendingAfter.load(std::memory_order_relaxed);
    d.totalSamples=impl_->diagnosticSamples.load(std::memory_order_relaxed);
    return d;
}
}
