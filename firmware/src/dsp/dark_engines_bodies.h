/* SPDX-License-Identifier: GPL-3.0-only
 * FM1 Dark 0.15 bank VII, "Resonant bodies, voiced through analog circuits"
 * (ALGORITHM 49-56). Original physical-modelling-flavoured implementations;
 * see docs/dark/research/acoustic-drones.md. */
#ifndef FM1_DARK_ENGINES_BODIES_H
#define FM1_DARK_ENGINES_BODIES_H

/* Sounding notes sorted low to high (unique within 1%). Returns the count. */
static unsigned dk_notes(const dk_ctx_t *c, float *out, float *amp)
{
    unsigned m = 0;
    for (unsigned i = 0; i < c->n && i < DK_VOICES; i++) {
        const float hz = c->v[i].hz;
        if (c->v[i].amp < 1e-4f || hz < 1.0f) continue;
        int dup = 0;
        for (unsigned k = 0; k < m; k++)
            if (fm_fabsf(out[k] - hz) < .01f * hz) { dup = 1; if (amp) amp[k] = fm_maxf(amp[k], c->v[i].amp); }
        if (dup) continue;
        unsigned k = m++;
        while (k && out[k - 1] > hz) { out[k] = out[k - 1]; if (amp) amp[k] = amp[k - 1]; k--; }
        out[k] = hz;
        if (amp) amp[k] = c->v[i].amp;
    }
    return m;
}
/* Fold a frequency by octaves into [lo, 2 lo). */
static inline float dk_octave_into(float hz, float lo)
{
    if (hz < 1.0f) hz = lo;
    while (hz < lo) hz *= 2.0f;
    while (hz >= 2.0f * lo) hz *= .5f;
    return hz;
}

/* ---- 49 Jawari: four plucked strings, amplitude-dependent bridge buzz ---- */
/* Sa folds into 118..236 Hz: Pa (.75) and the Sa pair fit 256 samples, low Sa (.5) needs 374 of its 384. */
static const uint32_t DK_STR_OFF[4] = {0, 256u, 512u, 768u};
static const uint32_t DK_STR_LEN[4] = {256u, 256u, 256u, 384u};
typedef struct {
    uint32_t rng; int init;
    int16_t str[1152];                       /* Pa, Sa, Sa (256 each), low Sa (384) */
    uint16_t w4[4];                          /* each string's own write position */
    uint32_t w;
    float lp[4], d[4], clock, since, level, burst[4];
    int next;
    dk_svf_t form[2];
    dk_ou_t ou;
} dk_jawari_t;
DK_FITS(dk_jawari_t);

static void dk_jawari(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_jawari_t *s = DK_STATE(dk_jawari_t);
    if (!s->init) { s->init = 1; s->rng = c->seed | 1u; s->since = 10.0f; }
    const int lo = dk_lowest(c);
    const float sa = dk_octave_into((lo >= 0 ? c->v[lo].hz : c->root_hz) * dk_wander(&s->ou, &s->rng, .5f * c->drift, n), 118.0f);
    /* Pa (a fourth under Sa), Sa, Sa, and Sa an octave down. */
    const float tune[4] = {sa * .75f, sa * (1.0f + .0007f * dk_tol(c->seed, 50)), sa * (1.0f - .0006f), sa * .5f};
    for (int k = 0; k < 4; k++) {
        const float want = fm_clampf(DK_FS / tune[k] - 1.5f, 8.0f, (float)DK_STR_LEN[k] - 4.0f);
        s->d[k] = s->d[k] < 1.0f ? want : s->d[k] + .02f * (want - s->d[k]);
    }
    float la, lda;
    dk_ramp(&s->level, dk_level(c), n, &la, &lda);
    /* A full cycle of four plucks every 4..9 s. */
    const float cycle = 9.0f - 5.0f * c->activity;
    s->clock += (float)n * DK_INV_FS * 4.0f / cycle;
    if (s->clock >= 1.0f && la > 1e-4f) {
        s->clock -= 1.0f;
        s->burst[s->next] = .006f * DK_FS * (1.0f + .3f * dk_unit(&s->rng));
        s->next = (s->next + 1) & 3;
        s->since = 0.0f;
    }
    s->since += (float)n * DK_INV_FS;
    /* The jawari formant creeps up after each pluck (3..10 s), then rests. */
    const float creep = fm_minf(s->since / (10.0f - 7.0f * c->tension), 1.0f);
    dk_svfc_t fc;
    dk_svf_coef(&fc, fm_clampf(700.0f * fm_exp2f(2.2f * creep + .6f * c->color), 200.0f, 6000.0f), 2.5f + 3.0f * c->tension);
    const float jaw = .6f + 2.8f * c->grit, damp = .35f + .25f * fm_maxf(c->color, -.8f);
    static const float PAN[4] = {-.45f, -.12f, .15f, .4f};
    float gl[4], gr[4];
    for (int k = 0; k < 4; k++) dk_pan(PAN[k], &gl[k], &gr[k]);
    for (uint32_t j = 0; j < n; j++, la += lda) {
        float yl = 0.0f, yr = 0.0f;
        for (int k = 0; k < 4; k++) {
            float x = dk_tap_n(s->str + DK_STR_OFF[k], DK_STR_LEN[k], s->w4[k], s->d[k]);
            /* Bridge: the string grazes a curved bridge - more amplitude, more buzz. */
            x += jaw * .25f * x * fm_fabsf(x);
            s->lp[k] += damp * (x - s->lp[k]);
            float in = .9965f * s->lp[k];
            if (s->burst[k] > 0.0f) { in += .5f * dk_rand(&s->rng); s->burst[k] -= 1.0f; }
            s->str[DK_STR_OFF[k] + s->w4[k]] = dk_q16(dk_sat(in));
            if (++s->w4[k] >= DK_STR_LEN[k]) s->w4[k] = 0;
            yl += gl[k] * x;
            yr += gr[k] * x;
        }
        s->w++;
        float bl, br;
        const float fl = dk_svf(&fc, &s->form[0], yl, &bl, 0), fr = dk_svf(&fc, &s->form[1], yr, &br, 0);
        (void)fl; (void)fr;
        l[j] = la * (.7f * yl + 1.1f * bl);
        r[j] = la * (.7f * yr + 1.1f * br);
    }
}

/* ---- 50 Bowl Beat: sparse beating partials, rubbed by a slow friction exciter ---- */
typedef struct {
    uint32_t rng; int init;
    float amp[DK_VOICES], rub[DK_VOICES], rot;
    dk_res_t res[DK_VOICES][6];
    dk_lp1_t ex[DK_VOICES];
    dk_ou_t ou[DK_VOICES];
} dk_bowl_t;
DK_FITS(dk_bowl_t);

static void dk_bowl(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_bowl_t *s = DK_STATE(dk_bowl_t);
    if (!s->init) {
        s->init = 1;
        s->rng = c->seed | 1u;
        for (int i = 0; i < DK_VOICES; i++) s->rub[i] = dk_unit(&s->rng);
    }
    static const float PART[3] = {1.0f, 2.76f, 5.40f}, LVL[3] = {1.0f, .55f, .3f};
    /* Rotation (Drift): the beating pairs swing across the stereo field. */
    s->rot += (float)n * DK_INV_FS * (.05f + .5f * c->drift);
    if (s->rot >= 1.0f) s->rot -= 1.0f;
    const float eg = dk_onepole_g(fm_clampf(300.0f * fm_exp2f(1.5f * c->color), 80.0f, 2500.0f));
    for (unsigned i = 0; i < c->n && i < DK_VOICES; i++) {
        float a, da;
        if (!dk_ramp(&s->amp[i], c->v[i].amp, n, &a, &da)) continue;
        const float hz = c->v[i].hz * dk_wander(&s->ou[i], &s->rng, .3f * c->drift, n);
        dk_resc_t rc[6];
        for (int k = 0; k < 3; k++) {
            const float f = hz * PART[k] * (1.0f + .004f * (float)k * dk_tol(c->seed, 160u + i * 3u + (uint32_t)k));
            const float beat = (.25f + 2.5f * c->tension) * (1.0f + .5f * (float)k) * (1.0f + .2f * dk_tol(c->seed, 170u + i));
            dk_res_coef(&rc[2 * k], f, .7f + .3f * (float)k);
            dk_res_coef(&rc[2 * k + 1], f + beat, .7f + .3f * (float)k);
        }
        s->rub[i] += (float)n * DK_INV_FS * (.07f + .12f * c->activity);
        if (s->rub[i] >= 1.0f) s->rub[i] -= 1.0f;
        const float press = .55f + .45f * fm_sin_turns(s->rub[i]);   /* the mallet circling the rim */
        const float swing = .7f * fm_sin_turns(s->rot + .37f * (float)i);
        float gl0, gr0, gl1, gr1;
        dk_pan(c->v[i].pan + swing, &gl0, &gr0);
        dk_pan(c->v[i].pan - swing, &gl1, &gr1);
        for (uint32_t j = 0; j < n; j++, a += da) {
            const float e = dk_lp1(&s->ex[i], eg, dk_rand(&s->rng)) * press * a;
            float y0 = 0.0f, y1 = 0.0f;
            for (int k = 0; k < 3; k++) {
                y0 += LVL[k] * dk_res(&rc[2 * k], &s->res[i][2 * k], e);
                y1 += LVL[k] * dk_res(&rc[2 * k + 1], &s->res[i][2 * k + 1], e);
            }
            y0 *= 26.0f;
            y1 *= 26.0f;
            l[j] += gl0 * y0 + gl1 * y1;
            r[j] += gr0 * y0 + gr1 * y1;
        }
    }
}

/* ---- 51 Tam-tam Bloom: dense inharmonic bank swelled by slow noise ---- */
#define DK_TT_MODES 12
typedef struct {
    uint32_t rng; int init;
    float bloom, level, rumble;
    dk_res_t res[DK_TT_MODES];
    dk_lp1_t ex, sub;
    dk_ou_t ou;
} dk_tamtam_t;
DK_FITS(dk_tamtam_t);

static void dk_tamtam(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_tamtam_t *s = DK_STATE(dk_tamtam_t);
    if (!s->init) { s->init = 1; s->rng = c->seed | 1u; s->bloom = dk_unit(&s->rng); }
    const int lo = dk_lowest(c);
    const float f0 = dk_octave_into((lo >= 0 ? c->v[lo].hz : c->root_hz) * dk_wander(&s->ou, &s->rng, .3f * c->drift, n), 45.0f);
    float la, lda;
    dk_ramp(&s->level, dk_level(c), n, &la, &lda);
    /* The bow primes the plate slowly: a swell every 12..30 s, then it rings down. */
    s->bloom += (float)n * DK_INV_FS / (30.0f - 18.0f * c->activity);
    if (s->bloom >= 1.0f) s->bloom -= 1.0f;
    const float b = s->bloom, swell = b < .6f ? b / .6f : (1.0f - b) / .4f, sw = swell * swell;
    dk_resc_t rc[DK_TT_MODES];
    for (int k = 0; k < DK_TT_MODES; k++) {
        /* Mode ratios grow like k^1.45 with fixed per-unit scatter: metallic, inharmonic. */
        const float ratio = fm_powf((float)(k + 1), 1.45f) * (1.0f + .03f * dk_tol(c->seed, 200u + (uint32_t)k));
        dk_res_coef(&rc[k], fm_clampf(f0 * ratio * fm_exp2f(.4f * c->color), 30.0f, 6000.0f), 1.2f + .25f * (float)k);
    }
    const float eg = dk_onepole_g(fm_clampf(500.0f + 2500.0f * sw * fm_exp2f(c->color), 200.0f, 6000.0f));
    const float sg = dk_onepole_g(55.0f), drive = .35f + .65f * sw;
    for (uint32_t j = 0; j < n; j++, la += lda) {
        const float noise = dk_rand(&s->rng);
        const float e = dk_lp1(&s->ex, eg, noise) * la * drive;
        float yl = 0.0f, yr = 0.0f;
        for (int k = 0; k < DK_TT_MODES; k++) {
            const float y = dk_res(&rc[k], &s->res[k], e) * (1.0f / (1.0f + .15f * (float)k));
            if (k & 1) yr += y; else yl += y;
            if (k % 3 == 0) { yl += .4f * y; yr += .4f * y; }
        }
        const float rumble = dk_lp1(&s->sub, sg, noise) * la * (.4f + .8f * c->grit) * drive;
        l[j] = .8f * dk_sat(40.0f * yl) + 2.5f * rumble;
        r[j] = .8f * dk_sat(40.0f * yr) + 2.5f * rumble;
    }
}

/* ---- 52 Ash Organ: divide-down ranks, wind and chiff, tape-valve scorch, surges ---- */
typedef struct {
    uint32_t rng; int init;
    float amp[DK_VOICES], ph[DK_VOICES], chiff[DK_VOICES], surge;
    dk_svf_t wind[2];
    dk_lp1_t tone[2], head[2];
    dk_ou_t ou[DK_VOICES];
} dk_organ_t;
DK_FITS(dk_organ_t);

static void dk_organ(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_organ_t *s = DK_STATE(dk_organ_t);
    if (!s->init) {
        s->init = 1;
        s->rng = c->seed | 1u;
        for (int i = 0; i < DK_VOICES; i++) s->ph[i] = dk_unit(&s->rng);
    }
    /* 8', 4', 2 2/3', 2' and a broken mixture (12th + 15th, breaking back over 600 Hz). */
    const float mix = .15f + .45f * c->grit;
    s->surge += (float)n * DK_INV_FS * (.04f + .12f * c->activity);
    if (s->surge >= 1.0f) s->surge -= 1.0f;
    const float swell = 1.0f + .18f * fm_sin_turns(s->surge) + .07f * fm_sin_turns(2.7f * s->surge);
    float level = 0.0f;
    for (unsigned i = 0; i < c->n && i < DK_VOICES; i++) {
        float a, da;
        const float before = s->amp[i];
        if (!dk_ramp(&s->amp[i], c->v[i].amp, n, &a, &da)) continue;
        level = fm_maxf(level, c->v[i].amp);
        if (c->v[i].amp > before + .02f) s->chiff[i] = fm_minf(1.0f, s->chiff[i] + 4.0f * (c->v[i].amp - before));
        const float hz = c->v[i].hz * dk_wander(&s->ou[i], &s->rng, .5f * c->drift, n);
        const float dt = dk_dt(hz);
        const float br = hz * 4.0f > 600.0f ? .5f : 1.0f;
        float gl, gr;
        dk_pan(c->v[i].pan, &gl, &gr);
        for (uint32_t j = 0; j < n; j++, a += da) {
            float ph = s->ph[i] + dt;
            if (ph >= 1.0f) ph -= 1.0f;
            s->ph[i] = ph;
            /* Divide-down: every rank is phase-locked to the top generator. */
            /* The ranks are exact harmonics of one phase: sin k.th by the Chebyshev recurrence
             * (two sine evaluations instead of seven, the same partials). */
            const float s1 = fm_sin_turns(ph), c2 = 2.0f * fm_sin_turns(dk_wrap(ph + .25f));
            const float s2 = c2 * s1, s3 = c2 * s2 - s1, s4 = c2 * s3 - s2, s5 = c2 * s4 - s3;
            const float s6 = c2 * s5 - s4, s7 = c2 * s6 - s5, s8 = c2 * s7 - s6;
            const float p2 = dk_wrap(2.0f * ph);
            float y = s1 + .25f * dk_tri(ph) + .55f * s2 + .38f * s3 + .3f * s4;
            y += mix * (br < 1.0f ? s3 + .8f * s4 : s6 + .8f * s8);
            y += .2f * dk_pulse(p2, fm_minf(2.0f * dt, .45f), .5f);   /* the divider's square edge */
            s->chiff[i] *= .9993f;
            y += s->chiff[i] * .6f * dk_rand(&s->rng);
            y *= .22f * a * swell;
            l[j] += gl * y;
            r[j] += gr * y;
        }
    }
    dk_svfc_t wc;
    dk_svf_coef(&wc, 1900.0f * fm_exp2f(.5f * c->color), 1.5f);
    const float wind = level * (.02f + .07f * c->grit), drive = 1.4f + 2.0f * c->grit;
    const float tg = dk_onepole_g(fm_clampf(3200.0f * fm_exp2f(c->color - .6f * c->distance), 900.0f, 9000.0f)), hg = dk_onepole_g(110.0f);
    for (uint32_t j = 0; j < n; j++) {
        float bl, brr;
        dk_svf(&wc, &s->wind[0], dk_rand(&s->rng), &bl, 0);
        dk_svf(&wc, &s->wind[1], dk_rand(&s->rng), &brr, 0);
        float x[2] = {l[j] + wind * bl, r[j] + wind * brr};
        for (int k = 0; k < 2; k++) {
            /* Tape/valve: head bump, asymmetric drive, then the top rolled off. */
            x[k] += .5f * dk_lp1(&s->head[k], hg, x[k]);
            x[k] = dk_lp1(&s->tone[k], tg, dk_asym(drive * x[k]) / drive);
        }
        l[j] = x[0];
        r[j] = x[1];
    }
}

/* ---- 53 Kargyraa: period-doubled glottal chant, vowels, stepping whistle ---- */
typedef struct {
    uint32_t rng; int init;
    float amp[DK_VOICES], ph[DK_VOICES], vowel, whistle, wh_target, wh_clock;
    unsigned cyc[DK_VOICES];
    dk_svf_t f1[2], f2[2], f3[2], wh;
    dk_lp1_t glot[DK_VOICES];
    dk_ou_t ou[DK_VOICES];
} dk_kargyraa_t;
DK_FITS(dk_kargyraa_t);

static void dk_kargyraa(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_kargyraa_t *s = DK_STATE(dk_kargyraa_t);
    if (!s->init) {
        s->init = 1;
        s->rng = c->seed | 1u;
        s->whistle = s->wh_target = 8.0f;
        for (int i = 0; i < DK_VOICES; i++) s->ph[i] = dk_unit(&s->rng);
    }
    const int lo = dk_lowest(c);
    const float chant = lo >= 0 ? dk_octave_into(c->v[lo].hz, 55.0f) : 55.0f;
    const float undertone = .25f + .65f * c->tension;           /* period-doubling depth */
    const float gg = dk_onepole_g(1400.0f);
    for (unsigned i = 0; i < c->n && i < DK_VOICES; i++) {
        float a, da;
        if (!dk_ramp(&s->amp[i], c->v[i].amp, n, &a, &da)) continue;
        /* The lowest voice is the chant; others sing an octave-folded unison or fifth. */
        const float base = (int)i == lo ? chant : dk_octave_into(c->v[i].hz, 80.0f);
        const float hz = base * dk_wander(&s->ou[i], &s->rng, c->drift, n), dt = dk_dt(hz);
        const float lvl = (int)i == lo ? 1.0f : .35f;
        float gl, gr;
        dk_pan(c->v[i].pan * .6f, &gl, &gr);
        for (uint32_t j = 0; j < n; j++, a += da) {
            float ph = s->ph[i] + dt;
            if (ph >= 1.0f) { ph -= 1.0f; s->cyc[i]++; }
            s->ph[i] = ph;
            /* Glottal pulse: a narrow band-limited pulse, softened; every other one weaker. */
            const float pulse = dk_pulse(ph, dt, .28f) + .3f * dk_saw(ph, dt);
            const float alt = (s->cyc[i] & 1u) ? 1.0f - undertone : 1.0f;
            const float y = dk_lp1(&s->glot[i], gg, pulse) * alt * a * lvl * .55f;
            l[j] += gl * y;
            r[j] += gr * y;
        }
    }
    /* Vowels drift o -> a -> u over ~20..50 s. */
    s->vowel += (float)n * DK_INV_FS / (50.0f - 30.0f * c->activity);
    if (s->vowel >= 1.0f) s->vowel -= 1.0f;
    const float v = .5f + .5f * fm_sin_turns(s->vowel), u = .5f + .5f * fm_sin_turns(s->vowel * 2.0f + .3f);
    const float sh = fm_exp2f(.35f * c->color);
    const float F1 = (330.0f + 380.0f * v) * sh, F2 = (650.0f + 600.0f * u) * sh, F3 = 2450.0f * sh;
    /* The whistle steps through harmonics 6..13 of the chant, gliding between them. */
    s->wh_clock += (float)n * DK_INV_FS / (4.0f - 2.5f * c->activity);
    if (s->wh_clock >= 1.0f) {
        s->wh_clock -= 1.0f;
        s->wh_target = (float)(6 + (dk_hash(s->rng++) % 8u));
    }
    s->whistle += (s->wh_target - s->whistle) * fm_minf((float)n * DK_INV_FS * 6.0f, 1.0f);
    dk_svfc_t c1[2], c2[2], c3, cw;
    for (int k = 0; k < 2; k++) {
        const float t = 1.0f + .03f * dk_tol(c->seed, 210u + (uint32_t)k);
        dk_svf_coef(&c1[k], F1 * t, 5.0f);
        dk_svf_coef(&c2[k], F2 * t, 7.0f);
    }
    dk_svf_coef(&c3, F3, 8.0f);
    dk_svf_coef(&cw, fm_clampf(chant * s->whistle, 200.0f, 5000.0f), 30.0f + 50.0f * c->grit);
    for (uint32_t j = 0; j < n; j++) {
        float b1, b2, b3, bw;
        const float m = .5f * (l[j] + r[j]);
        dk_svf(&cw, &s->wh, m, &bw, 0);
        float out[2];
        for (int k = 0; k < 2; k++) {
            const float x = k ? r[j] : l[j];
            dk_svf(&c1[k], &s->f1[k], x, &b1, 0);
            dk_svf(&c2[k], &s->f2[k], x, &b2, 0);
            dk_svf(&c3, &s->f3[k], x, &b3, 0);
            out[k] = .5f * (1.5f * b1 + 1.1f * b2 + .5f * b3 + .9f * x + 2.2f * bw);
        }
        l[j] = out[0];
        r[j] = out[1];
    }
}

/* ---- 54 Earth Pipe: lip buzz into odd tube resonances, vowel sweeps, breath cycle ---- */
typedef struct {
    uint32_t rng; int init;
    float ph, level, mouth, breath, toot;
    dk_res_t tube[4];
    dk_svf_t vow[2];
    dk_lp1_t lip;
    dk_ou_t ou;
} dk_pipe_t;
DK_FITS(dk_pipe_t);

static void dk_pipe(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_pipe_t *s = DK_STATE(dk_pipe_t);
    if (!s->init) { s->init = 1; s->rng = c->seed | 1u; s->ph = dk_unit(&s->rng); }
    const int lo = dk_lowest(c);
    const float f0 = dk_octave_into(lo >= 0 ? c->v[lo].hz : c->root_hz, 55.0f) * dk_wander(&s->ou, &s->rng, .6f * c->drift, n);
    float la, lda;
    dk_ramp(&s->level, dk_level(c), n, &la, &lda);
    /* Circular breathing: every 6..11 s the cheeks refill - a dip, then a push. */
    s->breath += (float)n * DK_INV_FS / (11.0f - 5.0f * c->activity);
    if (s->breath >= 1.0f) s->breath -= 1.0f;
    const float bp = s->breath, push = bp < .08f ? 1.0f - 6.0f * bp : bp < .16f ? .52f + 6.0f * (bp - .08f) : 1.0f;
    /* The mouth shapes a vowel at 0.25..1.2 Hz: the didgeridoo's "talking". */
    s->mouth += (float)n * DK_INV_FS * (.25f + .95f * c->activity);
    if (s->mouth >= 1.0f) s->mouth -= 1.0f;
    const float mo = .5f + .5f * fm_sin_turns(s->mouth) * fm_sin_turns(.37f * s->mouth + .2f);
    dk_resc_t tc[4];
    for (int k = 0; k < 4; k++)
        dk_res_coef(&tc[k], f0 * (float)(2 * k + 1) * (1.0f + .012f * (float)k), 9.0f + 6.0f * (float)k);
    dk_svfc_t vc;
    dk_svf_coef(&vc, fm_clampf((380.0f + 1300.0f * mo) * fm_exp2f(.5f * c->color), 200.0f, 3500.0f), 3.0f + 4.0f * c->tension);
    const float dt = dk_dt(f0), buzz = .5f + .9f * c->grit, lg = dk_onepole_g(2200.0f);
    for (uint32_t j = 0; j < n; j++, la += lda) {
        s->ph += dt * (1.0f + .004f * dk_rand(&s->rng));
        if (s->ph >= 1.0f) s->ph -= 1.0f;
        /* Lips: a buzzing, slightly noisy narrow pulse. */
        const float lip = dk_lp1(&s->lip, lg, dk_pulse(s->ph, dt, .18f) + buzz * .12f * dk_rand(&s->rng));
        const float x = lip * la * push;
        float tube = 0.0f;
        for (int k = 0; k < 4; k++) tube += dk_res(&tc[k], &s->tube[k], x) * (1.0f - .18f * (float)k);
        tube *= 9.0f;
        float bl, br;
        dk_svf(&vc, &s->vow[0], tube, &bl, 0);
        dk_svf(&vc, &s->vow[1], tube + .1f * x, &br, 0);
        l[j] = .28f * (.6f * tube + .9f * bl + .25f * x);
        r[j] = .28f * (.6f * tube + .9f * br + .25f * x);
    }
}

/* ---- 55 Spectral Bank: six scale-tuned resonant bands with a rotating spotlight ---- */
typedef struct {
    uint32_t rng; int init;
    float amp[DK_VOICES], ph[DK_VOICES], spot, level, hz[6];
    dk_svf_t band[6];
    dk_ou_t ou;
} dk_spectral_t;
DK_FITS(dk_spectral_t);

static void dk_spectral(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_spectral_t *s = DK_STATE(dk_spectral_t);
    if (!s->init) {
        s->init = 1;
        s->rng = c->seed | 1u;
        s->spot = dk_unit(&s->rng);
        for (int i = 0; i < DK_VOICES; i++) s->ph[i] = dk_unit(&s->rng);
    }
    float notes[DK_VOICES];
    const unsigned m = dk_notes(c, notes, 0);
    /* Bands on the chord's notes, climbing an octave each time the notes run out. */
    for (int k = 0; k < 6; k++) {
        float hz = m ? notes[k % (int)m] * fm_exp2f((float)(k / (int)m + 1)) : c->root_hz * (float)(k + 2);
        while (hz > 3600.0f) hz *= .5f;
        while (hz < 140.0f) hz *= 2.0f;
        s->hz[k] = s->hz[k] < 1.0f ? hz : s->hz[k] + .05f * (hz - s->hz[k]);
    }
    float la, lda;
    dk_ramp(&s->level, dk_level(c), n, &la, &lda);
    s->spot += (float)n * DK_INV_FS / (60.0f - 42.0f * c->activity);
    if (s->spot >= 1.0f) s->spot -= 1.0f;
    const float q = 18.0f + 60.0f * c->tension, sharp = 1.5f + 3.0f * c->color * c->color;
    dk_svfc_t bc[6];
    float g[6];
    for (int k = 0; k < 6; k++) {
        dk_svf_coef(&bc[k], s->hz[k] * (1.0f + .002f * dk_tol(c->seed, 220u + (uint32_t)k)), q);
        const float x = .5f + .5f * fm_cosf(FM_TWO_PI * (s->spot - (float)k / 6.0f));
        g[k] = .15f + .85f * fm_powf(x, sharp);
    }
    /* Excitation: the drone's own voices (dark saws) plus noise. */
    float ex[DK_HALF];
    const float noise = .25f + .5f * c->grit;
    for (uint32_t j = 0; j < n; j++) ex[j] = noise * dk_rand(&s->rng);
    for (unsigned i = 0; i < c->n && i < DK_VOICES; i++) {
        float a, da;
        if (!dk_ramp(&s->amp[i], c->v[i].amp, n, &a, &da)) continue;
        const float dt = dk_dt(c->v[i].hz);
        for (uint32_t j = 0; j < n; j++, a += da) {
            s->ph[i] += dt;
            if (s->ph[i] >= 1.0f) s->ph[i] -= 1.0f;
            ex[j] += .7f * a * dk_saw(s->ph[i], dt);
        }
    }
    for (uint32_t j = 0; j < n; j++, la += lda) {
        float yl = 0.0f, yr = 0.0f;
        for (int k = 0; k < 6; k++) {
            float bp;
            dk_svf(&bc[k], &s->band[k], ex[j] * (k < 3 || m ? 1.0f : .5f), &bp, 0);
            const float y = g[k] * bp;
            if (k & 1) { yr += y; yl += .3f * y; } else { yl += y; yr += .3f * y; }
        }
        l[j] = la * (1.0f * yl + .03f * ex[j]);
        r[j] = la * (1.0f * yr + .03f * ex[j]);
    }
}

/* ---- 56 Sympathetic: comb strings on the chord and its undertone, bleed-excited ---- */
#define DK_SYM_N 6
#define DK_SYM_LEN 128u                 /* power of two: the read mask needs it */
typedef struct {
    uint32_t rng; int init;
    int16_t comb[DK_SYM_N][DK_SYM_LEN];
    uint32_t w;
    float d[DK_SYM_N], lp[DK_SYM_N], amp[DK_VOICES], ph[DK_VOICES], level, shimmer;
} dk_sympa_t;
DK_FITS(dk_sympa_t);

static void dk_sympa(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_sympa_t *s = DK_STATE(dk_sympa_t);
    if (!s->init) { s->init = 1; s->rng = c->seed | 1u; }
    float notes[DK_VOICES];
    const unsigned m = dk_notes(c, notes, 0);
    for (int k = 0; k < DK_SYM_N; k++) {
        float hz;
        if (k == DK_SYM_N - 1) hz = (m ? notes[0] : c->root_hz) * (2.0f / 3.0f);   /* the undertone */
        else hz = m ? notes[k % (int)m] * (k >= (int)m ? 2.0f : 1.0f) : c->root_hz;
        hz = dk_octave_into(hz, 180.0f);              /* tarab strings sit high, as on the sitar */
        if (k >= (int)m && k != DK_SYM_N - 1) hz *= 2.0f;
        const float want = fm_clampf(DK_FS / hz - 1.5f, 8.0f, (float)DK_SYM_LEN - 4.0f);
        s->d[k] = s->d[k] < 1.0f ? want : s->d[k] + .03f * (want - s->d[k]);
    }
    float la, lda;
    dk_ramp(&s->level, dk_level(c), n, &la, &lda);
    s->shimmer += (float)n * DK_INV_FS * .07f;
    if (s->shimmer >= 1.0f) s->shimmer -= 1.0f;
    /* Bleed: the bed's voices, very faint, plus its noise floor - nothing plucks these strings. */
    float ex[DK_HALF];
    for (uint32_t j = 0; j < n; j++) ex[j] = 0.0f;
    for (unsigned i = 0; i < c->n && i < DK_VOICES; i++) {
        float a, da;
        if (!dk_ramp(&s->amp[i], c->v[i].amp, n, &a, &da)) continue;
        const float dt = dk_dt(c->v[i].hz);
        for (uint32_t j = 0; j < n; j++, a += da) {
            s->ph[i] += dt;
            if (s->ph[i] >= 1.0f) s->ph[i] -= 1.0f;
            ex[j] += .06f * a * dk_saw(s->ph[i], dt);
        }
    }
    const float fb = .985f + .011f * c->tension, damp = .3f + .3f * (.5f + .5f * c->color);
    const float noise = .02f + .06f * c->grit;
    for (uint32_t j = 0; j < n; j++, la += lda) {
        const float e = ex[j] + la * noise * dk_rand(&s->rng);
        float yl = 0.0f, yr = 0.0f;
        for (int k = 0; k < DK_SYM_N; k++) {
            const float sway = 1.0f + .002f * fm_sin_turns(s->shimmer + (float)k * .17f);
            const float y = dk_tap(s->comb[k], DK_SYM_LEN - 1u, s->w, s->d[k] * sway);
            s->lp[k] += damp * (y - s->lp[k]);
            s->comb[k][s->w & (DK_SYM_LEN - 1u)] = dk_q16(dk_sat(fb * s->lp[k] + e));
            if (k & 1) { yr += y; yl += .35f * y; } else { yl += y; yr += .35f * y; }
        }
        s->w++;
        l[j] = .5f * yl + .5f * ex[j];
        r[j] = .5f * yr + .5f * ex[j];
    }
}

#define DK_BODY_ENGINES \
    {dk_jawari, 1.649f, 1.0f, .9f, .4f}, {dk_bowl, 1.469f, 1.2f, 1.0f, .4f}, {dk_tamtam, 0.552f, 1.1f, .8f, .2f}, \
    {dk_organ, 1.168f, 1.3f, .8f, .3f}, {dk_kargyraa, 0.177f, 1.2f, .9f, .75f}, {dk_pipe, 0.543f, 1.0f, .9f, .2f}, \
    {dk_spectral, 0.373f, 1.1f, 1.0f, .9f}, {dk_sympa, 0.781f, 1.1f, 1.1f, .95f},
#endif
