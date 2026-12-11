/* SPDX-License-Identifier: GPL-3.0-only */
/* (0.15.1) The master stage: per-scene level, clarity tilt and a clean peak limiter. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../firmware/src/dsp/amb.c"
void en_midi_out(uint32_t s, uint32_t a, uint32_t b) { (void)s; (void)a; (void)b; }

static double tone_gain_db(float hz, float amp, int limiter_only)
{
    dark_master_t m;
    memset(&m, 0, sizeof m);
    dark_master_scene(&m, -1, 1);
    double ein = 0, eout = 0;
    for (int i = 0; i < 4 * EN_SR; i++) {
        const float x = amp * sinf(6.2831853f * hz * (float)i / EN_SR);
        float l = x, r = x;
        if (limiter_only) dark_master_limit(&m, &l, &r);
        else dark_master_tick(&m, &l, &r);
        if (i > 2 * EN_SR) { ein += (double)x * x; eout += (double)l * l; }
    }
    return 10 * log10(eout / ein);
}

static void limiter_holds_the_ceiling(void)
{
    dark_master_t m;
    memset(&m, 0, sizeof m);
    dark_master_scene(&m, -1, 1);
    float worst = 0.0f;
    for (int i = 0; i < 2 * EN_SR; i++) {
        const float x = (i % 9000 < 40 ? 6.0f : 1.5f) * sinf(6.2831853f * 110.0f * (float)i / EN_SR);
        float l = x, r = -x;
        dark_master_limit(&m, &l, &r);
        worst = fmaxf(worst, fmaxf(fabsf(l), fabsf(r)));
    }
    if (worst > DARK_MASTER_CEILING * 1.0001f) { fprintf(stderr, "limiter peak %f > %f\n", worst, DARK_MASTER_CEILING); exit(1); }
    const double quiet = tone_gain_db(440.0f, .2f, 1);   /* below the ceiling: untouched */
    if (fabs(quiet) > .01) { fprintf(stderr, "limiter not transparent: %.3f dB\n", quiet); exit(1); }
}

static void tilt_opens_the_top_and_clears_the_mud(void)
{
    const double lo = tone_gain_db(50.0f, .05f, 0), mid = tone_gain_db(1000.0f, .05f, 0), hi = tone_gain_db(6000.0f, .05f, 0);
    printf("tilt: 50 Hz %+.2f dB, 1 kHz %+.2f dB, 6 kHz %+.2f dB\n", lo, mid, hi);
    if (!(lo < -1.5 && lo > -4.0)) { fprintf(stderr, "low shelf out of range\n"); exit(1); }
    if (fabs(mid) > 1.0) { fprintf(stderr, "mids moved\n"); exit(1); }
    if (!(hi > 2.0 && hi < 4.5)) { fprintf(stderr, "presence out of range\n"); exit(1); }
}

static void scene_level_glides(void)
{
    int lo = 0, hi = 0;
    for (int s = 0; s < EN_NPIECES; s++) {
        if (DARK_SCENE_LEVEL_DB[s] < DARK_SCENE_LEVEL_DB[lo]) lo = s;
        if (DARK_SCENE_LEVEL_DB[s] > DARK_SCENE_LEVEL_DB[hi]) hi = s;
    }
    dark_master_t m;
    memset(&m, 0, sizeof m);
    dark_master_scene(&m, lo, 1);
    assert(fabsf(m.gain - fm_exp2f(DARK_SCENE_LEVEL_DB[lo] * .16609640474f)) < 1e-4f);
    dark_master_scene(&m, hi, 0);
    float prev = m.gain;
    for (int b = 0; b < 2000; b++) {
        dark_master_block(&m, 128);
        if (fabsf(20.0f * log10f(m.gain / prev)) > .25f) { fprintf(stderr, "scene level jumped\n"); exit(1); }
        prev = m.gain;
    }
    const float want = fm_exp2f(DARK_SCENE_LEVEL_DB[hi] * .16609640474f);
    if (fabsf(m.gain / want - 1.0f) > .01f) { fprintf(stderr, "scene level never arrived\n"); exit(1); }
}

static void distance_opens_by_default(void)
{
    /* (0.15.3) Distance's low-pass on the whole mix: clear at the scenes' usual settings (0.5-0.75),
     * still dark at the top; it was 12.8 kHz falling straight to 2.2 kHz (5.5 kHz on average by default) */
    printf("distance: 0 %.0f Hz, 0.5 %.0f Hz, 0.7 %.0f Hz, 0.9 %.0f Hz, 1 %.0f Hz\n", dark_distance_cutoff(0.0f),
           dark_distance_cutoff(0.5f), dark_distance_cutoff(0.7f), dark_distance_cutoff(0.9f), dark_distance_cutoff(1.0f));
    if (dark_distance_cutoff(0.0f) < 17000.0f || dark_distance_cutoff(0.7f) < 11000.0f || dark_distance_cutoff(1.0f) > 4000.0f) {
        fprintf(stderr, "distance curve out of range\n"); exit(1);
    }
    for (float d = 0.0f; d < 1.0f; d += 0.01f)
        if (dark_distance_cutoff(d + 0.01f) > dark_distance_cutoff(d)) { fprintf(stderr, "distance not monotonic\n"); exit(1); }
}

int main(void)
{
    en_init();
    limiter_holds_the_ceiling();
    tilt_opens_the_top_and_clears_the_mud();
    scene_level_glides();
    distance_opens_by_default();
    puts("dark master: limiter, tilt and scene level pass");
    return 0;
}
