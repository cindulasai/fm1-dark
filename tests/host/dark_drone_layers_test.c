/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "../../firmware/src/dsp/amb.c"

void en_midi_out(uint32_t a, uint32_t b, uint32_t c) { (void)a; (void)b; (void)c; }

static double render(unsigned left)
{
    int32_t out[512];
    double peak = 0.0;
    while (left) {
        const unsigned n = left < 256 ? left : 256;
        en_render(out, n, 2048);
        for (unsigned j = 0; j < 2u*n; j++) {
            const double sample = fabs((double)out[j]) / 8300000.0;
            if (sample > peak) peak = sample;
        }
        left -= n;
    }
    return peak;
}

static void start(unsigned scene)
{
    int16_t values[P_NPARAMS];
    uint16_t scale;
    en_init();
    en_piece_variant((int)scene, 0, values, &scale);
    en_scene_restore((int)scene, 0, values, scale, NULL, EN_SCENE_GROW, -1);
    en_play(1);
    render(44100);
}

static double energy(const float *block)
{
    double sum = 0.0;
    for (unsigned j = 0; j < BLK; j++) sum += (double)block[j] * block[j];
    return sum;
}

static void isolate(unsigned scene, unsigned layer)
{
    start(scene);
    const unsigned count = en_drone_layer_count(scene);
    for (unsigned i = 0; i < count; i++)
        en_drone_layer_set(scene, i, EN_DRONE_LEVEL, i == layer ? 100 : 0);
    render(44100);
    assert(energy(drl) + energy(drr) > .000015);
    assert(energy(drone_layer_room) == 0);
    en_drone_layer_set(scene, layer, EN_DRONE_ROOM, 100);
    render(22016);
    assert(energy(drone_layer_room) > .000003);
    en_drone_layer_set(scene, layer, EN_DRONE_LEVEL, 0);
    render(44100);
    assert(energy(drl) + energy(drr) < .0000001);
    assert(energy(drone_layer_room) < .0000001);
    assert(en_playing);
}

static float halo_beat(unsigned scene, unsigned beat)
{
    start(scene);
    en_drone_layer_set(scene, 7, EN_DRONE_LEVEL, 85);
    en_drone_layer_set(scene, 7, EN_DRONE_MOTION, 0);
    en_drone_layer_set(scene, 7, EN_DRONE_BEAT, beat);
    render(16384);
    companion_t *halo = &companions[6];
    const float phase = halo->phase, partner = halo->partner, dull = halo->color;
    render(4096);
    const float rate = frac1((halo->partner - partner) - (halo->phase - phase));
    en_drone_layer_set(scene, 7, EN_DRONE_TONE, 100);
    render(16384);
    assert(halo->color > dull * 1.4f);
    const float calm = halo->amp;
    en_drone_layer_set(scene, 7, EN_DRONE_MOTION, 100);
    render(44100);
    assert(fm_fabsf(halo->amp - calm) > .0003f);
    return rate;
}

int main(void)
{
    for (unsigned i = 0; i < EN_NPIECES; i++) {
        assert(en_drone_layer_count(i) >= 3 && en_drone_layer_count(i) <= 8);
        for (unsigned k = 0; k < en_drone_layer_count(i); k++) assert(*en_drone_layer_name(i,k));
    }
    isolate(0, 0);
    isolate(0, 1);
    for (unsigned i = 0; i < 8; i++) isolate(EN_DEEP_FIRST, i);
    const float calm_beat = halo_beat(EN_DEEP_FIRST, 0);
    const float fast_beat = halo_beat(EN_DEEP_FIRST, 100);
    assert(fast_beat > calm_beat + .2f);

    const unsigned scene = EN_DEEP_FIRST;
    start(scene);
    en_journey_hold(1);                          /* (1.1: the layers' controls, measured with the Journey neutral) */
    const uint32_t clock = sixteenth;
    for (unsigned i = 0; i < 8; i++) {
        en_drone_layer_set(scene, i, EN_DRONE_LEVEL, 100);
        en_drone_layer_set(scene, i, EN_DRONE_ROOM, 100);
        en_drone_layer_set(scene, i, EN_DRONE_BEAT, 100);
        en_drone_layer_set(scene, i, EN_DRONE_MOTION, 100);
        en_drone_layer_set(scene, i, EN_DRONE_TONE, 100);
    }
    assert(en_drone_layer_get(scene + 1, 7, EN_DRONE_LEVEL) == 0);
    en_lead_key(2, 1);
    const double peak = render(8u * 44100u);
    assert(peak > .01 && peak < .94 && clock != sixteenth);
    assert(companions[5].amp > .015f && companions[6].amp > .014f);
    assert(energy(drone_layer_room) > 0.0);
    en_live_mix(1);
    render(8192);
    assert(energy(drl) == 0.0 && energy(drr) == 0.0 && energy(drone_layer_room) == 0.0);
    printf("Drone layers: 2 legacy paths, all 8 Solar layers, tone, motion, beat, room, mute and clock passed. Eight active peak %.3f\n",peak);
}
