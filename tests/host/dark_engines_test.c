/* SPDX-License-Identifier: GPL-3.0-only
 * 0.15 drone engines: ALGORITHM 33-64 (variants 32-63). */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../firmware/src/dsp/amb.c"
void en_midi_out(uint32_t s,uint32_t a,uint32_t b){(void)s;(void)a;(void)b;}

static void variants_wrap_to_64(void)
{
    assert(!strcmp(en_variant_name(5, 31), "Halo Veil") || dark_voicing_index(5, 31) != 31);
    assert(!strcmp(en_variant_name(5, 32), "Negistor Choir"));
    assert(!strcmp(en_variant_name(5, 63), "Seismic"));
    assert(dark_engine_of(31) == -1 && dark_engine_of(32) == 0 && dark_engine_of(63) == 31);
    for (unsigned v = 0; v < 32; v++) assert(dark_voicing_index(40, v + 32) < 32);
    for (unsigned a = 0; a < DK_ENGINES; a++)
        for (unsigned b = 0; b < a; b++) assert(strcmp(dark_engine_name(a), dark_engine_name(b)));
}

int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    en_init();
    variants_wrap_to_64();
    puts("dark engines: variant range and names pass");
    return 0;
}
