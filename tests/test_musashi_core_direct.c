/* Minimal Musashi C-only entrypoint: deliberately no Sonic ROM, no audio UI. */
#include "m68k.h"
#include <stdio.h>
int main(void) {
    fputs("[CORE] entering m68k_init\n",stderr);fflush(stderr);
    m68k_init();
    fputs("[CORE] m68k_init returned\n",stderr);fflush(stderr);
    m68k_set_cpu_type(M68K_CPU_TYPE_68000);
    fputs("[CORE] m68k_set_cpu_type returned\n",stderr);fflush(stderr);
    return 0;
}
