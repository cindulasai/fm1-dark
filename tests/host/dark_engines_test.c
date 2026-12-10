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

/* A chord like the scenes hand over: root pedal, fifth, minor third, octave, ninth. */
static void chord_ctx(dk_ctx_t *c, float root, float amp)
{
    static const float ratio[6] = {.5f, 1.0f, 1.498f, 1.189f, 2.0f, 2.245f};
    static const float pan[6] = {0, -.45f, .4f, -.15f, .2f, .6f};
    memset(c, 0, sizeof *c);
    c->n = 6;
    for (unsigned i = 0; i < 6; i++) c->v[i] = (dk_voice_t){root * ratio[i], amp, pan[i]};
    c->root_hz = root;
    c->grit = .4f; c->drift = .4f; c->tension = .5f; c->distance = .5f; c->activity = .5f;
    c->seed = 0x5eed;
}

typedef struct { double rms, peak, dc, side, low; int finite; } stats_t;

/* Render `seconds` of engine e at 44.1 kHz in 256-sample blocks. */
static stats_t engine_stats(unsigned e, const dk_ctx_t *c, float seconds, float *keep, unsigned keep_n)
{
    static float l[BLK], r[BLK];
    stats_t s = {0, 0, 0, 0, 0, 1};
    dark_engine_select(-1, 1);
    dark_engine_select((int)e, c->seed);
    const unsigned blocks = (unsigned)(seconds * EN_SR / 256.0f), skip = blocks / 4;
    double sum = 0, sq = 0, side = 0, low = 0; unsigned count = 0;
    float lp = 0;
    for (unsigned b = 0; b < blocks; b++) {
        dark_engine_render(c, l, r, 256);
        for (unsigned j = 0; j < 256; j++) {
            if (!isfinite(l[j]) || !isfinite(r[j])) s.finite = 0;
            if (b < skip) continue;
            const double m = .5 * (l[j] + r[j]);
            lp += .0071f * ((float)m - lp);                     /* ~50 Hz one-pole */
            sum += m; sq += .5 * (l[j] * l[j] + r[j] * r[j]); side += .25 * (l[j] - r[j]) * (l[j] - r[j]);
            low += lp * lp;
            s.peak = fmax(s.peak, fmax(fabs(l[j]), fabs(r[j])));
            if (keep && count < keep_n) keep[count] = (float)m;
            count++;
        }
    }
    s.rms = sqrt(sq / count); s.dc = fabs(sum / count); s.side = sqrt(side / count); s.low = sqrt(low / count);
    return s;
}

/* Every engine: finite, bounded, no DC, audible, and alive across registers and grit. */
static void engines_are_sane(unsigned upto)
{
    dk_ctx_t c;
    int bad = 0;
    const float roots[3] = {41.2f, 65.4f, 110.0f};
    for (unsigned e = 0; e < upto; e++) {
        for (unsigned k = 0; k < 3; k++) {
            chord_ctx(&c, roots[k], .5f);
            c.grit = k * .5f;
            stats_t s = engine_stats(e, &c, 6.0f, 0, 0);
            if (getenv("DK_VERBOSE") && k == 1) printf("engine %2u %-16s rms %.3f peak %.3f\n", e, dark_engine_name(e), s.rms, s.peak);
            if (!s.finite || s.peak > .95 || s.dc > .01 || s.rms < .02) {
                printf("engine %u (%s) root %.1f: finite %d peak %.3f dc %.4f rms %.4f\n",
                       e, dark_engine_name(e), roots[k], s.finite, s.peak, s.dc, s.rms);
                bad++;
            }
        }
        chord_ctx(&c, 55.0f, 0.0f);                       /* silence in, silence out (allow tails) */
        stats_t q = engine_stats(e, &c, 3.0f, 0, 0);
        if (!q.finite || q.peak >= .02) { printf("engine %u (%s): not silent, peak %.3f\n", e, dark_engine_name(e), q.peak); bad++; }
    }
    assert(!bad);
}

/* Character is level-independent: the same chord at the firmware's real drone levels
 * (~0.01) and at 0.5 renders the same shape, scaled (within 1.5 dB of 34 dB). */
static void engines_follow_level(unsigned upto)
{
    dk_ctx_t c;
    for (unsigned e = 0; e < upto; e++) {
        chord_ctx(&c, 55.0f, .5f);
        const stats_t loud = engine_stats(e, &c, 8.0f, 0, 0);
        chord_ctx(&c, 55.0f, .01f);
        const stats_t soft = engine_stats(e, &c, 8.0f, 0, 0);
        const double drop = 20 * log10(loud.rms / soft.rms);
        if (fabs(drop - 34.0) > 1.5) printf("engine %u (%s): level drop %.1f dB\n", e, dark_engine_name(e), drop);
        assert(fabs(drop - 34.0) <= 1.5);
    }
}

/* Room-filling: with a 65 Hz pedal, at least 15% of each engine's energy sits under 120 Hz. */
static void engines_fill_the_floor(unsigned upto)
{
    dk_ctx_t c;
    int bad = 0;
    for (unsigned e = 0; e < upto; e++) {
        chord_ctx(&c, 130.8f, .5f);
        const stats_t s = engine_stats(e, &c, 8.0f, 0, 0);
        const double share = (s.low * s.low) / (s.rms * s.rms);
        if (share < .15 || getenv("DK_VERBOSE")) printf("engine %u (%s): low share %.1f%%\n", e, dark_engine_name(e), 100 * share);
        bad += share < .15;
    }
    assert(!bad);
}

/* Same engine, same scene seed: identical audio, whatever ran before it. */
static void engines_are_deterministic(void)
{
    dk_ctx_t c;
    static float first[4096], again[4096];
    chord_ctx(&c, 55.0f, .5f);
    engine_stats(5, &c, 2.0f, first, 4096);
    engine_stats(20, &c, 2.0f, 0, 0);                   /* something else in between */
    engine_stats(5, &c, 2.0f, again, 4096);
    assert(!memcmp(first, again, sizeof first));
}

int main(int argc, char **argv)
{
    en_init();
    variants_wrap_to_64();
    const unsigned upto = argc > 1 ? (unsigned)atoi(argv[1]) : DK_ENGINES;   /* (a bank at a time while building) */
    engines_are_deterministic();
    engines_are_sane(upto);
    engines_follow_level(upto);
    engines_fill_the_floor(upto);
    puts("dark engines: variant range and names pass");
    return 0;
}
