/* SPDX-License-Identifier: GPL-3.0-only
 * Print the ALGORITHM names of a scene: one per line, positions 1-64. */
#include <stdio.h>
#include <stdlib.h>
#include "amb.h"
void en_midi_out(uint32_t s, uint32_t a, uint32_t b) { (void)s; (void)a; (void)b; }
int main(int argc, char **argv)
{
    const int scene = argc > 1 ? atoi(argv[1]) : 0;
    en_init();
    for (uint32_t v = 0; v < 64; v++) printf("%s\n", en_variant_name(scene, v));
    return 0;
}
