#include "m68k_driver.h"
#include "sfx_dispatch.h"
#include "m68k.h"
#include <stdexcept>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#if defined(_WIN32) && defined(_MSC_VER)
#include <windows.h>
#endif

// Musashi's C global bus callbacks: one 68k instance is supported at a time.
static mda::M68KDriver* active68k=nullptr;
static uint32_t returnSentinel=0;
static bool subroutineReturned=false;
// Musashi calls this BEFORE executing the instruction at the given PC.
// Ending the timeslice prevents an RTS into our RAM sentinel from being
// interpreted as an illegal 68000 opcode before the host observes it.
static void sonic1InstructionHook(unsigned int pc) {
    if(returnSentinel && (pc & 0x00ffffffu)==returnSentinel) {
        subroutineReturned=true;
        m68k_end_timeslice();
    }
}
extern "C" {
unsigned int m68k_read_memory_8(unsigned int a) {return active68k?active68k->read8(a):0xff;}
unsigned int m68k_read_memory_16(unsigned int a) {return active68k?active68k->read16(a):0xffff;}
unsigned int m68k_read_memory_32(unsigned int a) {return (m68k_read_memory_16(a)<<16)|m68k_read_memory_16(a+2);}
void m68k_write_memory_8(unsigned int a,unsigned int v) {if(active68k)active68k->write8(a,uint8_t(v));}
void m68k_write_memory_16(unsigned int a,unsigned int v) {if(active68k)active68k->write16(a,uint16_t(v));}
void m68k_write_memory_32(unsigned int a,unsigned int v) {m68k_write_memory_16(a,v>>16);m68k_write_memory_16(a+2,v);}
}
// Optional, synchronous stage log for reproducing failures on Windows. The
// ROM itself is never written to disk and the trace is opt-in.
static void sonic1Stage(const char* stage) noexcept {
    const char* enable=std::getenv("MDA_SONIC1_TRACE");
    if(!enable || std::strcmp(enable,"1")!=0)return;
    if(FILE* f=std::fopen("Sonic1_68000_startup.log","a")){
        std::fprintf(f,"%s\n",stage);std::fflush(f);std::fclose(f);
    }
}

#if defined(_WIN32) && defined(_MSC_VER)
// Only the plain C calls are protected: no C++ object unwinding inside SEH.
// This converts an access violation in the experimental CPU core to a normal
// error, without pretending that an invalid CPU context is usable afterwards.
// Windows SEH gives us the faulting instruction pointer and the inaccessible
// address.  This is more useful than labelling every exception "init crash".
// This filter is called before the protected stack is unwound.
static int logMusashiException(EXCEPTION_POINTERS* ex, const char* stage) noexcept {
    if(ex && ex->ExceptionRecord) {
        const EXCEPTION_RECORD* e=ex->ExceptionRecord;
        if(FILE* f=std::fopen("Sonic1_68000_startup.log","a")) {
            std::fprintf(f,"SEH stage=%s code=0x%08lX instruction=%p flags=0x%08lX\n",
                stage,static_cast<unsigned long>(e->ExceptionCode),e->ExceptionAddress,
                static_cast<unsigned long>(e->ExceptionFlags));
            if(e->ExceptionCode==EXCEPTION_ACCESS_VIOLATION && e->NumberParameters>=2)
                std::fprintf(f,"SEH access=%s address=%p\n",
                    e->ExceptionInformation[0]==0 ? "read" :
                    e->ExceptionInformation[0]==1 ? "write" : "execute",
                    reinterpret_cast<const void*>(e->ExceptionInformation[1]));
            std::fflush(f);std::fclose(f);
        }
    }
    return EXCEPTION_EXECUTE_HANDLER;
}
static bool guardedInit() noexcept {
    sonic1Stage("Musashi m68k_init(): entering opcode table initialization");
    __try {m68k_init();}
    __except(logMusashiException(GetExceptionInformation(),"m68k_init")) {return false;}
    sonic1Stage("Musashi m68k_init(): completed");
    sonic1Stage("Musashi m68k_set_cpu_type(): entering");
    __try {m68k_set_cpu_type(M68K_CPU_TYPE_68000);}
    __except(logMusashiException(GetExceptionInformation(),"m68k_set_cpu_type")) {return false;}
    sonic1Stage("Musashi m68k_set_cpu_type(): completed");
    return true;
}
static bool guardedReset() noexcept {
    __try {m68k_pulse_reset();return true;}
    __except(logMusashiException(GetExceptionInformation(),"m68k_pulse_reset")){return false;}
}
static bool guardedExecute(int cycles, int* ran) noexcept {
    __try {*ran=m68k_execute(cycles);return true;}
    __except(logMusashiException(GetExceptionInformation(),"m68k_execute")){return false;}
}
#else
static bool guardedInit() {m68k_init();m68k_set_cpu_type(M68K_CPU_TYPE_68000);return true;}
static bool guardedReset() {m68k_pulse_reset();return true;}
static bool guardedExecute(int cycles,int* ran) {*ran=m68k_execute(cycles);return true;}
#endif

namespace mda {
M68KDriver::M68KDriver(SoundBus& bus):bus_(bus),memory_(bus) {
    if(active68k && active68k!=this) throw std::runtime_error("Only one Musashi 68000 instance supported");
    active68k=this;
    sonic1Stage("Musashi init: entering");
    if(!guardedInit()) {active68k=nullptr;throw std::runtime_error("Sonic 1 Musashi initialization crashed; see Sonic1_68000_startup.log");}
    sonic1Stage("Musashi init: completed");
    m68k_set_instr_hook_callback(sonic1InstructionHook);
    sonic1Stage("Musashi instruction hook: registered");
}
M68KDriver::~M68KDriver(){
    if(active68k==this){active68k=nullptr;returnSentinel=0;subroutineReturned=false;}
}
void M68KDriver::load(const uint8_t* data,size_t count) {
    sonic1Stage("Sonic1 ROM load: entering");
    memory_.setRom(data,count);reset();
    sonic1Stage("Sonic1 ROM load: completed");
}
void M68KDriver::reset() {
    memory_.reset();
    memory_.initializeSoundDriverIdle();
    cycles_=0;
    sonic1Stage("Musashi CPU reset: entering");
    if(!guardedReset())throw std::runtime_error("Sonic 1 Musashi CPU reset crashed; see Sonic1_68000_startup.log");
    sonic1Stage("Musashi CPU reset: completed");
}
int M68KDriver::runCycles(int count) {
    if(count<=0)return 0;
    int ran=0;
    if(!guardedExecute(count,&ran))throw std::runtime_error("Sonic 1 Musashi execution crashed; see Sonic1_68000_startup.log");
    if(ran>0)cycles_+=uint64_t(ran);
    return ran;
}
void M68KDriver::queueSound(uint8_t command) {
    if(command<0x80) throw std::invalid_argument("Sonic 1 sound IDs begin at $80");
    // $FFF00A: first sound queue slot in Sonic 1 68K SMPS RAM.
    memory_.write8(0xfff00a,command);
}
void M68KDriver::queueSfx(uint8_t command) {
    if(!isSfxId(SonicRomFamily::Sonic1,command))throw std::invalid_argument("Sonic 1 SFX command out of range");
    // $FFF00B: second SMPS command queue; retains music state in $FFF00A.
    memory_.write8(sonic1SfxQueue,command);
}
bool M68KDriver::callSubroutine(uint32_t entry,uint32_t cycleBudget) {
    if((entry&1) || entry<0x200 || entry>=memory_.romSize() || !cycleBudget)
        return false;
    // Trampoline return sentinel lies in RAM, not in cartridge ROM. Do not
    // jump to a guessed ROM routine: entry must be independently verified.
    constexpr uint32_t stackTop=0xffef00;
    constexpr uint32_t returned=0xffe000;
    const auto oldPC=m68k_get_reg(nullptr,M68K_REG_PC);
    const auto oldSP=m68k_get_reg(nullptr,M68K_REG_SP);
    // Subroutines may read their caller's registers, so preserve the current
    // CPU register file except PC/A7. Callers must establish sound driver RAM.
    memory_.write32(stackTop-4,returned);
    // Musashi may finish the instruction whose hook ended its timeslice;
    // leave an innocuous NOP at the sentinel rather than $0000/illegal data.
    memory_.write16(returned,0x4e71);
    m68k_set_reg(M68K_REG_SP,stackTop-4);
    m68k_set_reg(M68K_REG_PC,entry);
    // A single timeslice permits the ROM subroutine to run naturally. The
    // instruction hook catches the RTS return without executing RAM contents.
    returnSentinel=returned;
    subroutineReturned=false;
    sonic1Stage("Musashi UpdateMusic: entering");
    try {runCycles(int(cycleBudget));}
    catch (...) {returnSentinel=0;subroutineReturned=false;throw;}
    sonic1Stage("Musashi UpdateMusic: returned from execute");
    lastStopPc_=pc();
    const bool ok=subroutineReturned || lastStopPc_==returned;
    returnSentinel=0;
    subroutineReturned=false;
    // Restore entry context for deterministic tool-mode invocations.
    m68k_set_reg(M68K_REG_PC,oldPC);
    m68k_set_reg(M68K_REG_SP,oldSP);
    return ok;
}
uint32_t M68KDriver::pc() const {return m68k_get_reg(nullptr,M68K_REG_PC);}
uint8_t M68KDriver::read8(uint32_t a) const {return memory_.read8(a);}
uint16_t M68KDriver::read16(uint32_t a) const {return memory_.read16(a);}
void M68KDriver::write8(uint32_t a,uint8_t v) {memory_.write8(a,v);}
void M68KDriver::write16(uint32_t a,uint16_t v) {memory_.write16(a,v);}
}
