/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include "../dsp/amb.h"

#define SCENE_PARAM_SCHEMA 2u
#define SCENE_PARAM_BYTES 121u
#define SCENE_V1_PARAM_BYTES 114u
#define SCENE_V1_PARAM_COUNT 149u

/* Schema 1 freezes IDs 0–148, LSB first. Narrow fields store value minus
 * minimum. The seven 16-bit masks store their exact two's-complement bits. */
static const struct {
    int16_t minimum;
    uint8_t span, width;
} scene_fields[] = {
    {0,100,7}, {0,100,7}, {0,100,7}, {0,100,7}, {0,100,7},
    {0,100,7}, {0,6,3}, {0,100,7}, {0,100,7}, {0,5,3},
    {0,100,7}, {0,100,7}, {0,100,7}, {0,100,7}, {0,100,7},
    {0,100,7}, {-50,100,7}, {0,1,1}, {60,100,7}, {0,11,4},
    {0,10,4}, {-2,4,3}, {0,6,3}, {-2,3,2}, {0,1,1},
    {0,2,2}, {0,5,3}, {0,100,7}, {3,13,4}, {0,100,7},
    {0,5,3}, {0,100,7}, {0,100,7}, {0,8,4}, {0,9,4},
    {0,10,4}, {0,100,7}, {-50,100,7}, {-50,100,7}, {0,100,7},
    {0,100,7}, {0,100,7}, {0,100,7}, {0,100,7}, {-2,3,2},
    {0,100,7}, {0,100,7}, {0,100,7}, {0,100,7}, {0,100,7},
    {0,100,7}, {0,100,7}, {0,100,7}, {0,100,7}, {0,100,7},
    {0,64,7}, {0,100,7}, {0,100,7}, {0,100,7}, {0,64,7},
    {0,100,7}, {0,100,7}, {0,100,7}, {0,100,7}, {0,11,4},
    {0,11,4}, {0,11,4}, {0,11,4}, {0,11,4}, {0,11,4},
    {0,11,4}, {0,11,4}, {0,6,3}, {0,6,3}, {0,6,3},
    {0,6,3}, {0,6,3}, {0,6,3}, {0,6,3}, {0,6,3},
    {0,6,3}, {0,6,3}, {0,6,3}, {0,6,3}, {0,6,3},
    {0,6,3}, {0,6,3}, {0,6,3}, {0,6,3}, {-32768,0,16},
    {-32768,0,16}, {-32768,0,16}, {-32768,0,16}, {-32768,0,16}, {-32768,0,16},
    {-32768,0,16}, {0,64,7}, {0,64,7}, {0,100,7}, {0,100,7},
    {0,100,7}, {0,64,7}, {0,100,7}, {0,100,7}, {0,100,7},
    {0,1,1}, {-50,100,7}, {-50,100,7}, {-50,100,7}, {-50,100,7},
    {0,8,4}, {0,100,7}, {0,100,7}, {0,100,7}, {0,100,7},
    {0,100,7}, {3,13,4}, {0,100,7}, {0,100,7}, {0,100,7},
    {0,100,7}, {0,100,7}, {0,100,7}, {0,100,7}, {0,100,7},
    {0,100,7}, {0,100,7}, {0,100,7}, {0,64,7}, {0,100,7},
    {0,100,7}, {0,100,7}, {0,33,6}, {0,100,7}, {0,100,7},
    {0,100,7}, {0,100,7}, {0,100,7}, {0,100,7}, {0,100,7},
    {0,100,7}, {0,100,7}, {0,100,7}, {0,4,3}, {0,3,2},
    {0,4,3}, {0,2,2}, {1,1,1}, {10,90,7},
    /* Schema 2 appends the lead and drone performance controls. */
    {0,2,2},
    {0,100,7}, {0,100,7}, {0,100,7}, {0,100,7},
    {0,100,7}, {0,100,7}, {0,100,7}, {0,100,7},
};
_Static_assert(sizeof scene_fields / sizeof scene_fields[0] == P_NPARAMS &&
               P_DGLIDE_MODE == SCENE_V1_PARAM_COUNT, "fixed scene parameter IDs");

static inline int16_t scene_signed16(uint32_t bits)
{
    return (int16_t)((int32_t)bits - ((bits & 0x8000u) ? 65536 : 0));
}

static inline int scene_params_encode_version(uint8_t *out, const int16_t *par, unsigned schema)
{
    uint8_t encoded[SCENE_PARAM_BYTES];
    uint32_t bits = 0;
    unsigned filled = 0, n = 0;
    const unsigned count = schema == 1u ? SCENE_V1_PARAM_COUNT : P_NPARAMS;
    for (unsigned p = 0; p < count; p++) {
        const unsigned width = scene_fields[p].width;
        uint32_t value = (uint32_t)((int32_t)par[p] - scene_fields[p].minimum);
        if (width == 16u)
            value = (uint16_t)par[p];
        else if (value > scene_fields[p].span)
            return -1;
        bits |= value << filled;
        filled += width;
        while (filled >= 8u) {
            encoded[n++] = (uint8_t)bits;
            bits >>= 8;
            filled -= 8u;
        }
    }
    encoded[n++] = (uint8_t)bits;
    for (unsigned i = 0; i < n; i++)
        out[i] = encoded[i];
    return 0;
}

static inline int scene_params_decode_version(int16_t *out, const uint8_t *in, unsigned schema)
{
    uint32_t bits = 0;
    unsigned available = 0, n = 0;
    const unsigned count = schema == 1u ? SCENE_V1_PARAM_COUNT : P_NPARAMS;
    for (unsigned p = 0; p < count; p++) {
        const unsigned width = scene_fields[p].width;
        while (available < width) {
            bits |= (uint32_t)in[n++] << available;
            available += 8u;
        }
        const uint32_t value = bits & ((1u << width) - 1u);
        if (width != 16u && value > scene_fields[p].span)
            return -1;
        if (out)
            out[p] = width == 16u ? scene_signed16(value) : (int16_t)((int32_t)value + scene_fields[p].minimum);
        bits >>= width;
        available -= width;
    }
    if (bits) return -1;
    if (out && schema == 1u) {
        for (unsigned p = count; p < P_NPARAMS; p++)
            out[p] = en_param_info((int)p)->def;
        out[P_DGLIDE_MODE] = EN_GLIDE_SCENE;
    }
    return 0;
}

static inline int scene_params_encode(uint8_t *out, const int16_t *par)
{
    return scene_params_encode_version(out, par, SCENE_PARAM_SCHEMA);
}

static inline int scene_params_decode(int16_t *out, const uint8_t *in)
{
    return scene_params_decode_version(out, in, SCENE_PARAM_SCHEMA);
}
