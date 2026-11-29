/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../../firmware/src/app/scene_codec.h"

void en_midi_out(uint32_t a, uint32_t b, uint32_t c) { (void)a; (void)b; (void)c; }

int main(void)
{
    uint8_t guarded[116] = {0x5a}, *bits = guarded + 1;
    int16_t original[P_NPARAMS], decoded[P_NPARAMS];
    unsigned combinations = 0;
    guarded[115] = 0xa5;
    assert(SCENE_PARAM_BYTES == 114);
    for (int p = 0; p < P_NPARAMS; p++) original[p] = en_param_info(p)->def;
    for (int p = 0; p < P_NPARAMS; p++) {
        const en_param_t *m = en_param_info(p);
        for (int value = m->lo; value <= m->hi; value++) {
            original[p] = (int16_t)value;
            assert(!scene_params_encode(bits, original));
            assert(!scene_params_decode(decoded, bits));
            assert(!memcmp(original, decoded, sizeof original));
            assert(guarded[0] == 0x5a && guarded[115] == 0xa5);
            combinations++;
        }
        original[p] = m->def;
    }
    original[P_CHORD] = 101;
    assert(scene_params_encode(bits, original));
    original[P_CHORD] = -1;
    assert(scene_params_encode(bits, original));
    original[P_CHORD] = 64;
    original[P_SGATE0] = -2;
    assert(!scene_params_encode(bits, original));
    assert((bits[0] & 127u) == 64u);
    assert((((uint32_t)bits[57] | (uint32_t)bits[58] << 8 | (uint32_t)bits[59] << 16) >> 6 & 0xffffu) == 0xfffeu);
    bits[0] |= 127u;
    assert(scene_params_decode(decoded, bits));
    assert(!scene_params_encode(bits, original));
    assert(!(bits[113] & 0xf0u));
    bits[113] |= 0x10;
    assert(scene_params_decode(decoded, bits));
    printf("Schema 1: %u legal values round-trip, malformed ranges and padding rejected\n", combinations);
    return 0;
}
