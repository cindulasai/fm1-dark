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

typedef struct { double rms, peak, dc, side, low, low_side, low_mid; int finite; } stats_t;

/* Render `seconds` of engine e at 44.1 kHz in 256-sample blocks. */
static stats_t engine_stats(unsigned e, const dk_ctx_t *c, float seconds, float *keep, unsigned keep_n)
{
    static float l[BLK], r[BLK];
    stats_t s = {0, 0, 0, 0, 0, 0, 0, 1};
    dark_engine_select(-1, 1);
    dark_engine_select((int)e, c->seed);
    const unsigned blocks = (unsigned)(seconds * EN_SR / 256.0f), skip = blocks / 4;
    double sum = 0, sq = 0, side = 0, low = 0, ls = 0, lm = 0; unsigned count = 0;
    float lp = 0;
    static float sbuf[16384], mbuf[16384];
    for (unsigned b = 0; b < blocks; b++) {
        dark_engine_render(c, l, r, 256);
        for (unsigned j = 0; j < 256; j++) {
            if (!isfinite(l[j]) || !isfinite(r[j])) s.finite = 0;
            if (b < skip) continue;
            const double m = .5 * (l[j] + r[j]);
            lp += .0071f * ((float)m - lp);                     /* ~50 Hz one-pole */
            sum += m; sq += .5 * (l[j] * l[j] + r[j] * r[j]); side += .25 * (l[j] - r[j]) * (l[j] - r[j]);
            low += lp * lp;
            if (count < 16384) { sbuf[count] = .5f * (l[j] - r[j]); mbuf[count] = .5f * (l[j] + r[j]); }
            s.peak = fmax(s.peak, fmax(fabs(l[j]), fabs(r[j])));
            if (keep && count < keep_n) keep[count] = (float)m;
            count++;
        }
    }
    /* Side and mid energy below 120 Hz, by windowed DFT (bins of 2.7 Hz). */
    if (count >= 16384) {
        for (int k = 1; k * (double)EN_SR / 16384 < 120.0; k++) {
            double sr = 0, si = 0, mr = 0, mi = 0;
            for (int i = 0; i < 16384; i++) {
                const double w = .5 - .5 * cos(2 * M_PI * i / 16383), a = 2 * M_PI * k * i / 16384;
                sr += sbuf[i] * w * cos(a); si -= sbuf[i] * w * sin(a);
                mr += mbuf[i] * w * cos(a); mi -= mbuf[i] * w * sin(a);
            }
            ls += sr * sr + si * si;
            lm += mr * mr + mi * mi;
        }
    }
    s.low_side = ls; s.low_mid = lm;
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
            const double t = DK_TABLE[e].trim;      /* (the bus ceiling is .93, then the level match) */
            if (!s.finite || s.peak > .95 * t || s.dc > .01 * t || s.rms < .02 * t) {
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
        const double mono = 10 * log10(s.low_side / (s.low_mid + 1e-30) + 1e-30);
        if (mono > -30) { printf("engine %u (%s): bass side/mid %.1f dB\n", e, dark_engine_name(e), mono); bad++; }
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

/* Below 30 Hz is pressure without pitch: no engine may put real energy there, even
 * on Solar's high-voiced chords (77.8 / 103.8 Hz) where dividers and FM loops reach down. */
static void engines_keep_out_of_the_subsonic(void)
{
    static float keep[8192];
    dk_ctx_t c;
    int bad = 0;
    for (unsigned e = 0; e < DK_ENGINES; e++) {
        chord_ctx(&c, 0, .5f);
        const float hz[6] = {77.8f, 116.5f, 138.6f, 155.6f, 103.8f, 233.1f};
        for (unsigned i = 0; i < 6; i++) c.v[i].hz = hz[i];
        c.root_hz = 77.8f;
        engine_stats(e, &c, 6.0f, keep, 8192);
        double total = 0, sub = 0;
        for (int k = 1; k < 4096; k++) {
            double re = 0, im = 0;
            if (k * (double)EN_SR / 8192 > 400) break;
            for (int i = 0; i < 8192; i++) {
                const double w = .5 - .5 * cos(2 * M_PI * i / 8191), a = 2 * M_PI * k * i / 8192;
                re += keep[i] * w * cos(a); im -= keep[i] * w * sin(a);
            }
            const double p = re * re + im * im, f = k * (double)EN_SR / 8192;
            total += p;
            if (f < 30) sub += p;
        }
        const double db = 10 * log10(sub / total + 1e-30);
        if (db > -20 || getenv("DK_VERBOSE")) printf("engine %u (%s): below 30 Hz %.1f dB of <400 Hz\n", e, dark_engine_name(e), db);
        bad += db > -20;
    }
    assert(!bad);
}

/* The engines share memory with the legacy Strings ensemble line: leaving an
 * engine must leave that line silent, or the Strings would replay engine bytes. */
static void leaving_an_engine_clears_the_shared_line(void)
{
    dk_ctx_t c;
    memset(&c, 0, sizeof c);
    c.n = 2; c.root_hz = 55.0f; c.grit = c.drift = c.tension = c.activity = .7f; c.seed = 7u;
    c.v[0] = (dk_voice_t){110.0f, .5f, 0.0f};
    c.v[1] = (dk_voice_t){165.0f, .5f, .3f};
    float l[BLK], r[BLK];
    for (int e = 0; e < DK_ENGINES; e++) {
        dark_engine_select(e, 99u);
        for (int b = 0; b < 40; b++) {
            c.v[0].amp = c.v[1].amp = .5f;
            dark_engine_render(&c, l, r, BLK);
        }
        dark_engine_select(-1, 99u);
        for (unsigned i = 0; i < ENS_N; i++)
            if (ens_buf[i] != 0) { fprintf(stderr, "engine %d left ens_buf[%u]=%d\n", e, i, ens_buf[i]); exit(1); }
        /* and the arena really is shared: an engine writes where the ensemble reads */
    }
    assert((void *)ens_buf == (void *)&dk_arena);
}

/* Engines enter at each scene's own loudness: the per-scene trim scales the output
 * exactly, and a change of scene glides there instead of jumping. */
static double steady_rms(int scene)
{
    dk_ctx_t c;
    chord_ctx(&c, 110.0f, .5f);
    dark_engine_select(-1, 1u);
    dark_engine_select(3, 5u);
    dark_engine_scene(scene, 1);
    float l[BLK], r[BLK];
    double e = 0;
    long cnt = 0;
    for (int b = 0; b < 400; b++) {
        chord_ctx(&c, 110.0f, .5f);
        dark_engine_render(&c, l, r, BLK);
        if (b >= 200) for (int j = 0; j < BLK; j++) { e += (double)l[j] * l[j]; cnt++; }
    }
    return sqrt(e / (double)cnt);
}

static void engines_follow_the_scene_level(void)
{
    int lo = 0, hi = 0;
    for (int s = 0; s < EN_NPIECES; s++) {
        if (DK_SCENE_TRIM_DB[s] < DK_SCENE_TRIM_DB[lo]) lo = s;
        if (DK_SCENE_TRIM_DB[s] > DK_SCENE_TRIM_DB[hi]) hi = s;
    }
    const double want = DK_SCENE_TRIM_DB[hi] - DK_SCENE_TRIM_DB[lo];
    const double got = 20 * log10(steady_rms(hi) / steady_rms(lo));
    if (fabs(got - want) > .05) { fprintf(stderr, "scene trim: got %.2f dB, want %.2f dB\n", got, want); exit(1); }
    /* A scene change while sounding (immediate = 0) glides: no block-to-block step over 0.5 dB. */
    dk_ctx_t c;
    float l[BLK], r[BLK];
    dark_engine_select(3, 5u);
    dark_engine_scene(lo, 1);
    for (int b = 0; b < 200; b++) { chord_ctx(&c, 110.0f, .5f); dark_engine_render(&c, l, r, BLK); }
    dark_engine_scene(hi, 0);
    float prev = dk_scene_gain;
    for (int b = 0; b < 200; b++) {
        chord_ctx(&c, 110.0f, .5f);
        dark_engine_render(&c, l, r, BLK);
        if (fabsf(20.0f * log10f(dk_scene_gain / prev)) > .5f) { fprintf(stderr, "scene trim jumped\n"); exit(1); }
        prev = dk_scene_gain;
    }
    dark_engine_scene(-1, 1);                            /* (neutral for the tests after) */
    dark_engine_select(-1, 1u);
}

int main(int argc, char **argv)
{
    en_init();
    variants_wrap_to_64();
    const unsigned upto = argc > 1 ? (unsigned)atoi(argv[1]) : DK_ENGINES;   /* (a bank at a time while building) */
    leaving_an_engine_clears_the_shared_line();
    engines_follow_the_scene_level();
    engines_are_deterministic();
    engines_are_sane(upto);
    engines_follow_level(upto);
    engines_fill_the_floor(upto);
    if (upto == DK_ENGINES) engines_keep_out_of_the_subsonic();
    puts("dark engines: variant range and names pass");
    return 0;
}
