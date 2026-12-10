/* SPDX-License-Identifier: GPL-3.0-only
 * FM1 Dark 0.15 analog toolkit. Original implementation of published techniques:
 * PolyBLEP oscillators, TPT/Zavalishin-style filters with saturating states,
 * a transistor-ladder approximation (tanh-like stages, bass compensation),
 * Korg35-style feedback, vactrol low-pass gate (292-style mapping), the Buchla 259
 * timbre circuit (Esqueda et al., DAFx-17, eqs. 13-18) with first-order ADAA,
 * Ornstein-Uhlenbeck drift and mono bass management.
 * Notes: docs/dark/research/analog-modeling.md. Sample rate DK_FS (half rate). */
#ifndef FM1_DARK_ENGINE_KIT_H
#define FM1_DARK_ENGINE_KIT_H
#include <stdint.h>
#include "fastmath.h"

#define DK_FS 22050.0f
#define DK_INV_FS (1.0f / DK_FS)

/* --- randomness and tolerance ------------------------------------------ */
static inline uint32_t dk_hash(uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
    return x;
}
static inline float dk_rand(uint32_t *s)          /* -1..1 */
{
    uint32_t x = *s ? *s : 0x9e3779b9u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5; *s = x;
    return (float)(int32_t)x * (1.0f / 2147483648.0f);
}
static inline float dk_unit(uint32_t *s) { return .5f + .5f * dk_rand(s); }
/* A fixed per-unit deviation in -1..1 for component k of this scene's instrument. */
static inline float dk_tol(uint32_t seed, uint32_t k)
{
    return (float)(int32_t)dk_hash(seed * 0x9e3779b1u + k * 0x85ebca77u) * (1.0f / 2147483648.0f);
}

/* Ornstein-Uhlenbeck wander: mean 0, standard deviation ~depth, time constant tau (s). */
typedef struct { float x; } dk_ou_t;
static inline float dk_ou_step(dk_ou_t *o, uint32_t *rng, float dt, float tau, float depth)
{
    const float a = fm_minf(dt / fm_maxf(tau, 1e-3f), 1.0f);
    o->x += -a * o->x + depth * fm_sqrtf(2.0f * a) * 1.732f * dk_rand(rng);
    return o->x;
}

/* --- waveshaping ---------------------------------------------------------- */
static inline float dk_sat(float x)               /* tanh-like, smooth, |y| <= 1 */
{
    if (x > 3.0f) return 1.0f;
    if (x < -3.0f) return -1.0f;
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}
static inline float dk_asym(float x)              /* diode-like: softer on one side */
{
    return x > 0.0f ? dk_sat(x) : dk_sat(1.4f * x) * .78f;
}

/* --- band-limited oscillators (phase in turns, dt = hz / DK_FS) -------- */
static inline float dk_blep(float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}
static inline float dk_saw(float ph, float dt) { return 2.0f * ph - 1.0f - dk_blep(ph, dt); }
static inline float dk_pulse(float ph, float dt, float w)
{
    float q = ph + 1.0f - w;
    if (q >= 1.0f) q -= 1.0f;
    return dk_saw(ph, dt) - dk_saw(q, dt) + 2.0f * w - 1.0f;   /* zero-mean for any width */
}
static inline float dk_tri(float ph)
{
    const float t = ph < .5f ? ph : 1.0f - ph;
    return 4.0f * t - 1.0f;
}
static inline float dk_wrap(float ph) { return ph - (float)(int)ph + (ph < 0.0f ? 1.0f : 0.0f); }
static inline float dk_dt(float hz) { return fm_clampf(hz * DK_INV_FS, 0.0f, .45f); }

/* --- filters --------------------------------------------------------------- */
/* One-pole TPT gain for cutoff hz. */
static inline float dk_onepole_g(float hz)
{
    const float g = fm_tanf(FM_PI * fm_clampf(hz, 5.0f, 10000.0f) * DK_INV_FS);
    return g / (1.0f + g);
}
typedef struct { float s; } dk_lp1_t;
static inline float dk_lp1(dk_lp1_t *f, float G, float x)
{
    const float v = (x - f->s) * G, y = v + f->s;
    f->s = y + v;
    return y;
}

/* State-variable filter with a saturating band state (self-limiting resonance). */
typedef struct { float g, k, a1, a2, a3; } dk_svfc_t;
typedef struct { float ic1, ic2; } dk_svf_t;
static inline void dk_svf_coef(dk_svfc_t *c, float hz, float q)
{
    c->g = fm_tanf(FM_PI * fm_clampf(hz, 10.0f, 10000.0f) * DK_INV_FS);
    c->k = 1.0f / fm_maxf(q, .3f);
    c->a1 = 1.0f / (1.0f + c->g * (c->g + c->k));
    c->a2 = c->g * c->a1;
    c->a3 = c->g * c->a2;
}
static inline float dk_svf(const dk_svfc_t *c, dk_svf_t *s, float x, float *bp, float *hp)
{
    const float v3 = x - s->ic2;
    const float v1 = c->a1 * s->ic1 + c->a2 * v3;
    const float v2 = s->ic2 + c->a2 * s->ic1 + c->a3 * v3;
    s->ic1 = dk_sat(.5f * (2.0f * v1 - s->ic1)) * 2.0f;
    s->ic2 = 2.0f * v2 - s->ic2;
    if (bp) *bp = v1;
    if (hp) *hp = x - c->k * v1 - v2;
    return v2;
}

/* Transistor-ladder approximation: four one-pole stages, saturating input and
 * feedback, unit-delay feedback with resonance k (4 ~ self-oscillation) and bass
 * compensation so resonance doesn't thin the low end. G from dk_onepole_g. */
typedef struct { float s[4], y; } dk_ladder_t;
static inline float dk_ladder(dk_ladder_t *f, float G, float k, float x)
{
    float u = dk_sat((1.0f + .45f * k) * x - k * f->y);
    for (int i = 0; i < 4; i++) {
        const float v = (u - f->s[i]) * G, y = v + f->s[i];
        f->s[i] = y + v;
        u = i == 1 ? dk_sat(y) : y;
    }
    f->y = u;
    return u;
}

/* Two-pole resonator, unity gain at its centre at any frequency: ringing modes and formants. */
typedef struct { float b0, a1, a2; } dk_resc_t;
typedef struct { float y1, y2; } dk_res_t;
static inline void dk_res_coef(dk_resc_t *c, float hz, float bw)
{
    const float r = fm_expf(-FM_PI * fm_maxf(bw, .05f) * DK_INV_FS);
    const float w = FM_TWO_PI * fm_clampf(hz, 10.0f, 10500.0f) * DK_INV_FS;
    c->a1 = 2.0f * r * fm_cosf(w);
    c->a2 = r * r;
    c->b0 = (1.0f - r) * fm_sqrtf(fm_maxf(1.0f - 2.0f * r * fm_cosf(2.0f * w) + r * r, 1e-12f));
}
static inline float dk_res(const dk_resc_t *c, dk_res_t *s, float x)
{
    const float y = c->b0 * x + c->a1 * s->y1 - c->a2 * s->y2;
    s->y2 = s->y1;
    s->y1 = y;
    return y;
}

/* Korg35-style 2-pole with diode-like nonlinear feedback (LP; HP via x - lp). */
typedef struct { float s1, s2, y; } dk_k35_t;
static inline float dk_k35(dk_k35_t *f, float G, float k, float x)
{
    const float u = x + dk_asym(k * (f->y - .5f * f->s1));
    float v = (u - f->s1) * G, y1 = v + f->s1;
    f->s1 = y1 + v;
    v = (y1 - f->s2) * G;
    const float y2 = v + f->s2;
    f->s2 = y2 + v;
    f->y = y2;
    return y2;
}

/* --- vactrol low-pass gate --------------------------------------------- */
typedef struct { float c; dk_svf_t f; } dk_lpg_t;
/* Follow a 0..1 drive like an LDR: quick rise, slow and nonlinear fall. dt in s. */
static inline float dk_vactrol(dk_lpg_t *g, float drive, float dt)
{
    const float rise = fm_minf(dt / .012f, 1.0f);
    const float fall = fm_minf(dt / (.12f + .9f * (1.0f - g->c)), 1.0f);
    g->c += (drive - g->c) * (drive > g->c ? rise : fall);
    return g->c;
}
/* 292-style: one conductance sets cutoff (about 70 Hz..7 kHz) and gain together. */
static inline void dk_lpg_coef(dk_svfc_t *c, float conductance, float q)
{
    dk_svf_coef(c, 70.0f * fm_exp2f(6.64f * fm_clampf(conductance, 0.0f, 1.0f)), q);
}
static inline float dk_lpg(const dk_svfc_t *c, dk_lpg_t *g, float x)
{
    const float gain = g->c * fm_sqrtf(g->c);
    return gain * dk_svf(c, &g->f, x, 0, 0);
}

/* --- Buchla 259 timbre circuit (DAFx-17) with first-order ADAA ---------- */
static inline float dk_fold259(float v)
{
    const float a = fm_fabsf(v), s = v < 0.0f ? -1.0f : 1.0f;
    float y = 5.0f * v;
    if (a > .6f) y += -12.000f * (.8333f * v - .5000f * s);
    if (a > 1.8f) y += 17.647f * (.5743f * v - 1.0338f * s);
    if (a > 2.994f) y += -27.777f * (.3768f * v - 1.1281f * s);
    if (a > 4.08f) y += 36.363f * (.2673f * v - 1.0907f * s);
    if (a > 5.46f) y += -21.428f * (.2829f * v - 1.5446f * s);
    return y;
}
/* Antiderivative of dk_fold259 (continuous: every branch is zero at its threshold). */
static inline float dk_fold259_F(float v)
{
    const float a = fm_fabsf(v);
    float F = 2.5f * v * v;
#define DK_BR(w, k, b, t) if (a > (t)) F += (w) * ((k) * .5f * (a * a - (t) * (t)) - (b) * (a - (t)))
    DK_BR(-12.000f, .8333f, .5000f, .6f);
    DK_BR(17.647f, .5743f, 1.0338f, 1.8f);
    DK_BR(-27.777f, .3768f, 1.1281f, 2.994f);
    DK_BR(36.363f, .2673f, 1.0907f, 4.08f);
    DK_BR(-21.428f, .2829f, 1.5446f, 5.46f);
#undef DK_BR
    return F;
}
typedef struct { float x1, F1; } dk_adaa_t;
static inline float dk_fold259_aa(dk_adaa_t *s, float x)
{
    const float F = dk_fold259_F(x), d = x - s->x1;
    const float y = fm_fabsf(d) > 1e-4f ? (F - s->F1) / d : dk_fold259(.5f * (x + s->x1));
    s->x1 = x;
    s->F1 = F;
    return y;
}

/* --- delay lines (int16 storage in the arena) --------------------------- */
static inline float dk_tap(const int16_t *b, uint32_t mask, uint32_t w, float d)
{
    const uint32_t i = (uint32_t)d;
    const float f = d - (float)i;
    const float a = (float)b[(w - i) & mask], c = (float)b[(w - i - 1u) & mask];
    return (a + f * (c - a)) * (1.0f / 8192.0f);
}
/* The same for a line of any length (w < len, d <= len - 2). */
static inline float dk_tap_n(const int16_t *b, uint32_t len, uint32_t w, float d)
{
    const uint32_t i = (uint32_t)d;
    const float f = d - (float)i;
    uint32_t p = w + len - i;
    if (p >= len) p -= len;
    const uint32_t q = p ? p - 1u : len - 1u;
    const float a = (float)b[p], c = (float)b[q];
    return (a + f * (c - a)) * (1.0f / 8192.0f);
}
static inline int16_t dk_q16(float x) { return (int16_t)(fm_clampf(x, -3.99f, 3.99f) * 8192.0f); }

/* --- output: mono bass, decorrelated tops ------------------------------ */
/* Mid/side with the side high-passed (4 one-pole stages at 120 Hz, -33 dB at 50 Hz):
 * the floor and sub stay centred in a room; width lives above the bass. */
typedef struct { dk_lp1_t s[4]; float G; } dk_bass_t;
static inline void dk_bass_mono(dk_bass_t *b, float *l, float *r)
{
    if (!b->G) b->G = dk_onepole_g(120.0f);
    const float m = .5f * (*l + *r);
    float side = .5f * (*l - *r);
    for (int i = 0; i < 4; i++) side -= dk_lp1(&b->s[i], b->G, side);
    *l = m + side;
    *r = m - side;
}

/* Smoothed per-slot gain: ramps toward the context's amp each block. */
static inline float dk_glide(float *now, float target, float rate)
{
    const float start = *now;
    *now += (target - *now) * rate;
    return start;
}
#endif
