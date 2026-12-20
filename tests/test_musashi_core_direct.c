/* Isolated native Musashi initialization with Windows crash report and minidump.
   No Sega ROM, player, sound bus or C++ code runs before m68k_init. */
#include "m68k.h"
#include <stdio.h>
#include <string.h>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dbghelp.h>
#pragma comment(lib, "dbghelp.lib")
static LONG WINAPI cpu_crash(EXCEPTION_POINTERS *ep) {
    FILE *f = fopen("musashi_windows_crash.txt", "w");
    if (!f) f = stderr;
    if (ep && ep->ExceptionRecord) {
        EXCEPTION_RECORD *e = ep->ExceptionRecord;
        fprintf(f, "exception_code=0x%08lX\nexception_address=%p\n", e->ExceptionCode, e->ExceptionAddress);
        if (e->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && e->NumberParameters >= 2)
            fprintf(f, "access_type=%s\nfault_address=0x%llX\n", e->ExceptionInformation[0] == 0 ? "read" : (e->ExceptionInformation[0] == 1 ? "write" : "execute"), (unsigned long long)e->ExceptionInformation[1]);
        if (e->ExceptionCode == EXCEPTION_STACK_OVERFLOW)
            fprintf(f, "stack_overflow=1\n");
        HANDLE p = GetCurrentProcess();
        SymSetOptions(SYMOPT_LOAD_LINES | SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS);
        if (SymInitialize(p, NULL, TRUE)) {
            char data[sizeof(SYMBOL_INFO) + MAX_SYM_NAME + 1];
            SYMBOL_INFO *s = (SYMBOL_INFO *)data;
            DWORD64 displacement=0;
            memset(data,0,sizeof(data));
            s->SizeOfStruct=sizeof(SYMBOL_INFO);s->MaxNameLen=MAX_SYM_NAME;
            if(SymFromAddr(p,(DWORD64)(ULONG_PTR)e->ExceptionAddress,&displacement,s))
                fprintf(f,"symbol=%s+0x%llX\n",s->Name,(unsigned long long)displacement);
            IMAGEHLP_LINE64 line={0};DWORD delta=0;line.SizeOfStruct=sizeof(line);
            if(SymGetLineFromAddr64(p,(DWORD64)(ULONG_PTR)e->ExceptionAddress,&delta,&line))
                fprintf(f,"source=%s:%lu\n",line.FileName,line.LineNumber);
            SymCleanup(p);
        }
        HANDLE h = CreateFileA("musashi_windows_crash.dmp",GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
        if(h != INVALID_HANDLE_VALUE) {
            MINIDUMP_EXCEPTION_INFORMATION info = {GetCurrentThreadId(), ep, FALSE};
            BOOL ok=MiniDumpWriteDump(p,GetCurrentProcessId(),h,MiniDumpWithDataSegs | MiniDumpWithThreadInfo,&info,NULL,NULL);
            fprintf(f,"minidump_written=%d\n",(int)ok);
            CloseHandle(h);
        }
    }
    fflush(f);if(f!=stderr)fclose(f);
    return EXCEPTION_EXECUTE_HANDLER;
}
#endif
int main(void) {
#if defined(_WIN32)
    SetUnhandledExceptionFilter(cpu_crash);
#endif
    fputs("[CORE] entering m68k_init\n",stderr);fflush(stderr);
    m68k_init();
    fputs("[CORE] m68k_init returned\n",stderr);fflush(stderr);
    m68k_set_cpu_type(M68K_CPU_TYPE_68000);
    fputs("[CORE] m68k_set_cpu_type returned\n",stderr);fflush(stderr);
    fputs("[CORE] PASS: native m68k_init + CPU type\n",stderr);fflush(stderr);
    return 0;
}
