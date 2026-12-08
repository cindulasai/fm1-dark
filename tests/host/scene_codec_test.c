/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../../firmware/src/app/scene_codec.h"

void en_midi_out(uint32_t a, uint32_t b, uint32_t c) { (void)a; (void)b; (void)c; }

/* Frozen schema 1 bytes for varied values at all 149 parameter IDs. */
static const uint8_t schema1_golden[] = {
    0xd4, 0xcc, 0x10, 0x21, 0xe3, 0x62, 0x09, 0x11, 0x39, 0x35, 0xc5, 0x08,
    0x0f, 0x31, 0x20, 0x35, 0xda, 0xcd, 0x30, 0xda, 0x26, 0x1d, 0x72, 0x12,
    0xb5, 0x00, 0x0b, 0xaf, 0xac, 0x07, 0xd9, 0x2d, 0x6c, 0x82, 0x56, 0x7e,
    0x04, 0x17, 0xb6, 0x23, 0x61, 0xd8, 0xc0, 0xaf, 0x27, 0xc5, 0x37, 0x08,
    0x58, 0x4d, 0x3c, 0x53, 0x43, 0xcc, 0x6a, 0x88, 0x59, 0x0d, 0xd5, 0xe6,
    0xf7, 0xa0, 0x1a, 0x5b, 0x3d, 0x15, 0x60, 0xcf, 0x82, 0x89, 0xa5, 0xc3,
    0xc9, 0xb3, 0x03, 0xa8, 0x76, 0x99, 0x21, 0x02, 0x37, 0xb4, 0x84, 0x00,
    0x39, 0x35, 0xc5, 0x08, 0x23, 0xb6, 0x05, 0x29, 0x1f, 0xb9, 0x31, 0x4a,
    0x7a, 0x09, 0x2e, 0x60, 0xda, 0x4f, 0xe7, 0xc0, 0x89, 0x4f, 0x51, 0x0b,
    0xb0, 0xf0, 0xca, 0xa6, 0xa1, 0x01,
};

int main(void)
{
    uint8_t guarded[SCENE_PARAM_BYTES + 2] = {0x5a}, *bits = guarded + 1;
    int16_t original[P_NPARAMS], decoded[P_NPARAMS];
    unsigned combinations = 0;
    guarded[SCENE_PARAM_BYTES + 1] = 0xa5;
    assert(SCENE_PARAM_BYTES == 121);
    for (int p = 0; p < P_NPARAMS; p++) original[p] = en_param_info(p)->def;
    for (int p = 0; p < P_NPARAMS; p++) {
        const en_param_t *m = en_param_info(p);
        for (int value = m->lo; value <= m->hi; value++) {
            original[p] = (int16_t)value;
            assert(!scene_params_encode(bits, original));
            assert(!scene_params_decode(decoded, bits));
            assert(!memcmp(original, decoded, sizeof original));
            assert(guarded[0] == 0x5a && guarded[SCENE_PARAM_BYTES + 1] == 0xa5);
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
    assert(!(bits[SCENE_PARAM_BYTES - 1] & 0xc0u));
    bits[SCENE_PARAM_BYTES - 1] |= 0x40;
    assert(scene_params_decode(decoded, bits));
    assert(sizeof schema1_golden == SCENE_V1_PARAM_BYTES);
    for (unsigned p = 0; p < P_NPARAMS; p++) {
        const en_param_t *m = en_param_info((int)p);
        const unsigned span = (unsigned)(m->hi - m->lo + 1);
        original[p] = (int16_t)(m->lo + (int)(((59u * p + 17u) * 1009u) % span));
    }
    assert(!scene_params_encode_version(bits, original, 1) && !memcmp(bits, schema1_golden, sizeof schema1_golden));
    assert(!scene_params_decode_version(decoded, schema1_golden, 1) && !memcmp(original, decoded, P_DGLIDE_MODE * sizeof *original));
    assert(decoded[P_DGLIDE_MODE] == EN_GLIDE_SCENE);
    for (int p = P_DGLIDE_MODE + 1; p < P_NPARAMS; p++) assert(decoded[p] == en_param_info(p)->def);
    printf("Schema 2: %u legal values round-trip, malformed ranges and padding rejected, golden vector matched\n", combinations);
    return 0;
}
