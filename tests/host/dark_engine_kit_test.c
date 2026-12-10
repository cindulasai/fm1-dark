/* SPDX-License-Identifier: GPL-3.0-only
 * The 0.15 analog toolkit: band limits, folder constants, bounded resonance, drift, bass. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../firmware/src/dsp/amb.c"
void en_midi_out(uint32_t s,uint32_t a,uint32_t b){(void)s;(void)a;(void)b;}

#define N 22050
static float buf[N];

/* Energy outside harmonics of f0 below `below` Hz, relative to total, by direct DFT. */
static double alias_ratio(const float *x, int n, double f0, double below)
{
    double total = 0, harm = 0;
    for (int k = 1; k < n / 2; k++) {
        double re = 0, im = 0, w = 2 * M_PI * k / n;
        for (int i = 0; i < n; i++) { re += x[i] * cos(w * i); im -= x[i] * sin(w * i); }
        double p = re * re + im * im, f = (double)k * DK_FS / n, h = f / f0;
        total += p;
        if (fabs(h - floor(h + .5)) * f0 < 1.0 || f >= below) harm += p;
    }
    return (total - harm) / total;
}

/* Drone register (441 Hz on the half-rate clock). PolyBLEP folds its residue to just
 * under Nyquist; every engine darkens its sources, so the gate is the band below 5 kHz. */
static void saw_is_band_limited(void)
{
    double ph = 0, f = 82.0 * DK_FS / 4096.0, dt = f / DK_FS;
    for (int i = 0; i < 4096; i++) { buf[i] = dk_saw((float)ph, (float)dt); ph += dt; if (ph >= 1) ph -= 1; }
    double r = alias_ratio(buf, 4096, f, 5000.0);
    printf("saw alias below 5 kHz at 441 Hz %.1f dB\n", 10 * log10(r));
    assert(10 * log10(r) < -50.0);
}

static void fold259_matches_paper(void)
{
    /* Direct evaluation of DAFx-17 eq. (13)-(18). */
    const float pts[] = {-6, -4, -2, -.5f, 0, .5f, 2, 4, 6};
    for (unsigned i = 0; i < sizeof pts / sizeof *pts; i++) {
        float v = pts[i], s = v < 0 ? -1.0f : 1.0f, a = fabsf(v);
        float v1 = a > .6f ? .8333f * v - .5f * s : 0, v2 = a > 2.994f ? .3768f * v - 1.1281f * s : 0;
        float v3 = a > 5.46f ? .2829f * v - 1.5446f * s : 0, v4 = a > 1.8f ? .5743f * v - 1.0338f * s : 0;
        float v5 = a > 4.08f ? .2673f * v - 1.0907f * s : 0;
        float want = -12.0f * v1 - 27.777f * v2 - 21.428f * v3 + 17.647f * v4 + 36.363f * v5 + 5.0f * v;
        assert(fabsf(dk_fold259(v) - want) < 1e-3f);
    }
}

/* ADAA needs F' == fold259 everywhere, including across every breakpoint. */
static void fold259_antiderivative_is_exact(void)
{
    for (float v = -7.0f; v <= 7.0f; v += .013f) {
        const float h = 1e-3f, d = (dk_fold259_F(v + h) - dk_fold259_F(v - h)) / (2 * h);
        assert(fabsf(d - dk_fold259(v)) < .05f);
    }
    dk_adaa_t a = {0};
    float peak = 0;
    for (int i = 0; i < N; i++) peak = fmaxf(peak, fabsf(dk_fold259_aa(&a, 6.0f * sinf(i * .02f))));
    assert(peak < 8.0f);
}

static void ladder_self_oscillation_is_bounded(void)
{
    dk_ladder_t s = {0};
    float peak = 0;
    for (int i = 0; i < N; i++) {
        float y = dk_ladder(&s, dk_onepole_g(800.0f), 4.2f, i < 10 ? .5f : 0.0f);
        if (i > N / 2) peak = fmaxf(peak, fabsf(y));
    }
    printf("ladder self-oscillation peak %.3f\n", peak);
    assert(peak > .05f && peak < 2.0f);
}

/* Resonators ring at unity gain at their centre, low or high. */
static void resonator_has_unity_peak(void)
{
    const float freqs[3] = {45.0f, 400.0f, 4000.0f};
    for (int k = 0; k < 3; k++) {
        dk_resc_t c; dk_res_t s = {0};
        dk_res_coef(&c, freqs[k], 2.0f);
        float peak = 0;
        for (int i = 0; i < 4 * N; i++) {
            const float y = dk_res(&c, &s, sinf(2 * (float)M_PI * freqs[k] * i / DK_FS));
            if (i > 3 * N) peak = fmaxf(peak, fabsf(y));
        }
        printf("resonator %.0f Hz peak gain %.3f\n", freqs[k], peak);
        assert(peak > .9f && peak < 1.1f);
    }
}

static void drift_has_requested_depth(void)
{
    dk_ou_t o = {0};
    uint32_t rng = 12345;
    double sum = 0, sq = 0;
    const int steps = 600 * 86;              /* 600 s of 256-sample blocks */
    for (int i = 0; i < steps; i++) {
        float x = dk_ou_step(&o, &rng, 256.0f / EN_SR, 4.0f, .5f);
        sum += x; sq += x * x;
    }
    double sd = sqrt(sq / steps - (sum / steps) * (sum / steps));
    printf("drift sd %.3f (want .5)\n", sd);
    assert(sd > .4 && sd < .6);
}

static void bass_is_mono(void)
{
    dk_bass_t b = {0};
    double side = 0, mid = 0;
    for (int i = 0; i < N; i++) {
        float l = sinf(2 * (float)M_PI * 50.0f * i / DK_FS), r = -l * .3f + .2f * l;
        dk_bass_mono(&b, &l, &r);
        if (i > 4000) { side += (l - r) * (l - r); mid += (l + r) * (l + r); }
    }
    printf("bass side/mid %.1f dB\n", 10 * log10(side / mid));
    assert(10 * log10(side / mid) < -30.0);
}

/* A delay of any length: the sample written d ago, between two for fractional d. */
static void tap_any_length(void)
{
    static int16_t b[384];
    uint32_t w = 0;
    for (int t = 0; t < 1000; t++) {
        b[w] = dk_q16((float)(t % 97) * .01f);
        if (++w >= 384u) w = 0;
        if (t > 400) {
            const float want = (float)((t - 9) % 97) * .01f, got = dk_tap_n(b, 384u, w, 10.0f);
            if (fabsf(got - want) > 2e-3f) { fprintf(stderr, "tap_n t=%d got %f want %f\n", t, got, want); exit(1); }
            const float half = dk_tap_n(b, 384u, w, 380.5f), lo = (float)((t - 379) % 97) * .01f, hi = (float)((t - 380) % 97) * .01f;
            if (fabsf(half - .5f * (lo + hi)) > 2e-3f) { fprintf(stderr, "tap_n frac t=%d\n", t); exit(1); }
        }
    }
}

int main(void)
{
    tap_any_length();
    en_init();
    saw_is_band_limited();
    fold259_matches_paper();
    fold259_antiderivative_is_exact();
    ladder_self_oscillation_is_bounded();
    resonator_has_unity_peak();
    drift_has_requested_depth();
    bass_is_mono();
    puts("dark engine kit passes");
    return 0;
}
