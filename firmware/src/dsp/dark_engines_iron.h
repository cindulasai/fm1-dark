/* SPDX-License-Identifier: GPL-3.0-only
 * FM1 Dark 0.15 bank V, "Soviet iron" (ALGORITHM 33-40). Original implementations
 * inspired by published descriptions of the instruments named in
 * docs/dark/research/ (solar-42f.md, lyra-8.md, dark-instruments.md).
 * All engines run at DK_FS; n <= 130 samples per call. */
#ifndef FM1_DARK_ENGINES_IRON_H
#define FM1_DARK_ENGINES_IRON_H

/* ---- 33 Negistor Choir: five relaxation saws per voice, VOLT cross-FM ---- */
typedef struct {
    uint32_t rng; int init;
    float amp[DK_VOICES], ph[DK_VOICES][5], jit[DK_VOICES][5], last[DK_VOICES][5];
    dk_ou_t ou[DK_VOICES], cut[2];
    dk_ladder_t f[2];
} dk_choir_t;
DK_FITS(dk_choir_t);

/* A negistor-style relaxation ramp: concave charge, hard reset (band-limited). */
static inline float dk_relax(float ph, float dt, float curve)
{
    return dk_saw(ph, dt) + curve * (2.0f * ph * (1.0f - ph) - (1.0f / 3.0f));
}

static void dk_choir(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_choir_t *s = DK_STATE(dk_choir_t);
    if (!s->init) {
        s->init = 1;
        s->rng = c->seed | 1u;
        for (int i = 0; i < DK_VOICES; i++)
            for (int k = 0; k < 5; k++) { s->ph[i][k] = dk_unit(&s->rng); s->jit[i][k] = 1.0f; }
    }
    static const float OCT[5] = {.5f, .5f, 1.0f, 2.0f, 2.0f}, LVL[5] = {.8f, .8f, 1.0f, .3f, .3f};
    static const float SIDE[5] = {-1.0f, .8f, 0.0f, -1.2f, 1.0f};
    const float t = c->tension, volt = fm_maxf(0.0f, 2.0f * t - 1.0f);
    /* Below half: the cluster opens; past half (VOLT) it falls back together and cross-FMs. */
    const float spread_cents = (4.0f + 26.0f * fm_minf(2.0f * t, 1.0f)) * (1.0f - .7f * volt);
    const float fm = .55f * volt * volt, curve = .25f + .25f * c->grit;
    for (int side = 0; side < 2; side++) dk_ou_step(&s->cut[side], &s->rng, (float)n * DK_INV_FS, 9.0f, .25f);
    const float cut = fm_clampf(520.0f * fm_exp2f(2.2f * c->color + 1.6f * c->grit - .9f * c->distance), 90.0f, 7000.0f);
    const float G[2] = {dk_onepole_g(cut * fm_exp2f(s->cut[0].x) * (1.0f + .04f * dk_tol(c->seed, 1))),
                        dk_onepole_g(cut * fm_exp2f(s->cut[1].x) * (1.0f + .04f * dk_tol(c->seed, 2)))};
    const float k = 1.1f + 1.6f * t;
    for (unsigned i = 0; i < c->n && i < DK_VOICES; i++) {
        float a, da;
        if (!dk_ramp(&s->amp[i], c->v[i].amp, n, &a, &da)) continue;
        const float w = dk_wander(&s->ou[i], &s->rng, c->drift, n), hz = c->v[i].hz * w;
        float gl, gr, dt[5];
        dk_pan(c->v[i].pan, &gl, &gr);
        for (int q = 0; q < 5; q++) {
            const float cents = SIDE[q] * spread_cents + 3.0f * dk_tol(c->seed, 16u + i * 5u + (uint32_t)q);
            dt[q] = dk_dt(hz * OCT[q] * fm_exp2f(cents * (1.0f / 1200.0f)));
        }
        for (uint32_t j = 0; j < n; j++, a += da) {
            float sum = 0.0f;
            for (int q = 0; q < 5; q++) {
                /* VOLT: each saw bends the next (the ring closes on itself); off below half Tension. */
                const float d = fm > 0.0f ? fm_clampf(dt[q] * s->jit[i][q] * (1.0f + fm * s->last[i][q ? q - 1 : 4]), 0.0f, .45f)
                                          : dt[q] * s->jit[i][q];
                float ph = s->ph[i][q] + d;
                if (ph >= 1.0f) {
                    ph -= 1.0f;
                    s->jit[i][q] = 1.0f + (.002f + .006f * c->grit) * dk_rand(&s->rng);   /* period jitter */
                }
                s->ph[i][q] = ph;
                const float y = dk_relax(ph, d, curve);
                s->last[i][q] = y;
                sum += LVL[q] * y;
            }
            sum *= .32f * a;
            l[j] += gl * sum;
            r[j] += gr * sum;
        }
    }
    for (uint32_t j = 0; j < n; j++) {
        l[j] = 1.4f * dk_ladder(&s->f[0], G[0], k, l[j]);
        r[j] = 1.4f * dk_ladder(&s->f[1], G[1], k, r[j]);
    }
}

/* ---- 34 Srapa Siren: Schmitt modulator + tone, cycling mod modes ------------- */
typedef struct {
    uint32_t rng; int init;
    float amp[DK_VOICES], mph[DK_VOICES], tph[DK_VOICES], sq[DK_VOICES], mode;
    dk_svf_t bp[2];
    dk_lp1_t air[2];
    dk_ou_t ou[DK_VOICES], centre;
} dk_srapa_t;
DK_FITS(dk_srapa_t);

static void dk_srapa(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_srapa_t *s = DK_STATE(dk_srapa_t);
    if (!s->init) {
        s->init = 1;
        s->rng = c->seed | 1u;
        s->mode = 4.0f * dk_unit(&s->rng);
        for (int i = 0; i < DK_VOICES; i++) { s->mph[i] = dk_unit(&s->rng); s->tph[i] = dk_unit(&s->rng); }
    }
    /* continuous, FM, AM, AM+FM: the modes glide into each other over ~25 s. */
    static const float FMW[4] = {0, 1, 0, 1}, AMW[4] = {0, 0, 1, 1};
    s->mode += (float)n * DK_INV_FS / (18.0f + 14.0f * (1.0f - c->activity));
    if (s->mode >= 4.0f) s->mode -= 4.0f;
    const float wail = 3.0f + 5.0f * c->tension;                 /* semitones of siren sweep: it must wail */
    const float centre = fm_clampf(700.0f * fm_exp2f(1.3f * c->color - .8f * c->distance +
                                   dk_ou_step(&s->centre, &s->rng, (float)n * DK_INV_FS, 6.0f, .35f)), 150.0f, 5000.0f);
    dk_svfc_t bc[2];
    dk_svf_coef(&bc[0], centre * (1.0f + .05f * dk_tol(c->seed, 3)), 1.2f + 3.0f * c->tension);
    dk_svf_coef(&bc[1], centre * 1.12f * (1.0f + .05f * dk_tol(c->seed, 4)), 1.2f + 3.0f * c->tension);
    const float air_g = dk_onepole_g(2400.0f), noise_level = .05f + .35f * c->grit;
    for (unsigned i = 0; i < c->n && i < DK_VOICES; i++) {
        float a, da;
        if (!dk_ramp(&s->amp[i], c->v[i].amp, n, &a, &da)) continue;
        float pos = s->mode + (float)i * .9f;
        while (pos >= 4.0f) pos -= 4.0f;
        const int m0 = (int)pos, m1 = (m0 + 1) & 3;
        const float f = pos - (float)m0, sm = f * f * (3.0f - 2.0f * f);
        const float fmw = FMW[m0] + (FMW[m1] - FMW[m0]) * sm, amw = AMW[m0] + (AMW[m1] - AMW[m0]) * sm;
        const float rate = .09f * fm_exp2f(4.5f * c->activity + .5f * dk_tol(c->seed, 40u + i));
        const float mdt = rate * DK_INV_FS, hz = c->v[i].hz * dk_wander(&s->ou[i], &s->rng, c->drift, n);
        const float duty = .5f + .06f * dk_tol(c->seed, 60u + i);
        float gl, gr;
        dk_pan(c->v[i].pan, &gl, &gr);
        for (uint32_t j = 0; j < n; j++, a += da) {
            float mph = s->mph[i] + mdt;
            if (mph >= 1.0f) mph -= 1.0f;
            s->mph[i] = mph;
            const float tri = dk_tri(mph);
            s->sq[i] += .004f * ((tri > 0.0f ? 1.0f : -1.0f) - s->sq[i]);   /* slow Schmitt edge */
            const float th = hz * fm_exp2f(fmw * wail * tri * (1.0f / 12.0f));
            const float dt = dk_dt(th);
            float tph = s->tph[i] + dt;
            if (tph >= 1.0f) tph -= 1.0f;
            s->tph[i] = tph;
            const float tone = dk_pulse(tph, dt, duty);
            const float gate = 1.0f - amw * .8f * (.5f - .5f * s->sq[i]);
            const float y = a * gate * (.5f * tone + noise_level * dk_rand(&s->rng) * (.6f + .4f * tri));
            l[j] += gl * y;
            r[j] += gr * y;
        }
    }
    for (uint32_t j = 0; j < n; j++) {
        float bpl, bpr;
        const float ll = dk_svf(&bc[0], &s->bp[0], l[j], &bpl, 0), rl = dk_svf(&bc[1], &s->bp[1], r[j], &bpr, 0);
        l[j] = dk_lp1(&s->air[0], air_g, .45f * ll + 1.1f * dk_sat(1.5f * bpl));
        r[j] = dk_lp1(&s->air[1], air_g, .45f * rl + 1.1f * dk_sat(1.5f * bpr));
    }
}

/* ---- 35 Organism: paired organ voices in a closed, envelope-scaled FM loop ---- */
typedef struct {
    uint32_t rng; int init;
    float amp[DK_VOICES], ph[DK_VOICES][2], vib[DK_VOICES][2], out[DK_VOICES];
    dk_ou_t ou[DK_VOICES];
    dk_lp1_t lp[2];
} dk_organism_t;
DK_FITS(dk_organism_t);

static void dk_organism(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_organism_t *s = DK_STATE(dk_organism_t);
    if (!s->init) {
        s->init = 1;
        s->rng = c->seed | 1u;
        for (int i = 0; i < DK_VOICES; i++)
            for (int k = 0; k < 2; k++) { s->ph[i][k] = dk_unit(&s->rng); s->vib[i][k] = dk_unit(&s->rng); }
    }
    unsigned act[DK_VOICES], m = 0;
    float level = 1e-6f;
    for (unsigned i = 0; i < c->n && i < DK_VOICES; i++) {
        if (s->amp[i] > 1e-5f || c->v[i].amp > 1e-5f) act[m++] = i;
        level = fm_maxf(level, c->v[i].amp);
    }
    const float sharp = 1.0f + 5.0f * c->grit, norm = 1.0f / dk_sat(sharp);
    const float depth = .03f + .42f * c->tension, lg = dk_onepole_g(fm_clampf(2500.0f * fm_exp2f(c->color), 600.0f, 8000.0f));
    for (unsigned q = 0; q < m; q++) {
        const unsigned i = act[q], src = act[(q + 1) % m];          /* 34 -> 56 -> 78 -> 12 */
        float a, da;
        dk_ramp(&s->amp[i], c->v[i].amp, n, &a, &da);
        const float hz = c->v[i].hz * dk_wander(&s->ou[i], &s->rng, c->drift, n);
        const float sens = fm_clampf(180.0f / (hz + 40.0f), .35f, 1.6f);   /* low voices answer more */
        float gl, gr, dt[2], vdt[2];
        dk_pan(c->v[i].pan, &gl, &gr);
        for (int k = 0; k < 2; k++) {
            const float fine = k ? (4.0f + 5.0f * dk_tol(c->seed, 80u + i)) : 0.0f;
            dt[k] = dk_dt(hz * fm_exp2f(fine * (1.0f / 1200.0f)));
            vdt[k] = .11f * fm_exp2f(.45f * (float)(2 * i + k) * .5f) * DK_INV_FS;   /* eight vibrato rates */
        }
        const float vdepth = .0015f + .006f * c->drift;
        for (uint32_t j = 0; j < n; j++, a += da) {
            const float env = a / level, mod = depth * sens * env * s->out[src];
            float y = 0.0f;
            for (int k = 0; k < 2; k++) {
                s->vib[i][k] += vdt[k];
                if (s->vib[i][k] >= 1.0f) s->vib[i][k] -= 1.0f;
                float ph = s->ph[i][k] + dt[k] * (1.0f + vdepth * dk_tri(s->vib[i][k]));
                if (ph >= 1.0f) ph -= 1.0f;
                s->ph[i][k] = ph;
                y += norm * dk_sat(sharp * dk_tri(dk_wrap(ph + mod)));
            }
            s->out[i] = .5f * y;
            y *= .42f * a;
            l[j] += gl * y;
            r[j] += gr * y;
        }
    }
    for (uint32_t j = 0; j < n; j++) {
        l[j] = dk_lp1(&s->lp[0], lg, l[j]);
        r[j] = dk_lp1(&s->lp[1], lg, r[j]);
    }
}

/* ---- 36 Standing Wave: two cross-fed delay lines held at self-oscillation ---- */
#define DK_SW_LEN 512u
typedef struct {
    uint32_t rng; int init;
    int16_t buf[2][DK_SW_LEN];
    uint32_t w;
    float d[2], y[2], amp[DK_VOICES], ph[DK_VOICES], level;
    dk_lp1_t loop[2], ex;
    dk_ou_t self;
} dk_standing_t;
DK_FITS(dk_standing_t);

static inline float dk_period(float hz)
{
    while (hz < 48.0f) hz *= 2.0f;                 /* (an octave up is still the note's own harmonic) */
    return fm_clampf(DK_FS / hz, 8.0f, (float)DK_SW_LEN - 4.0f);
}

static void dk_standing(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_standing_t *s = DK_STATE(dk_standing_t);
    if (!s->init) { s->init = 1; s->rng = c->seed | 1u; }
    /* The two lowest sounding notes tune the two lines. */
    int lo = dk_lowest(c), nx = -1;
    for (unsigned i = 0; i < c->n; i++)
        if ((int)i != lo && c->v[i].amp > 1e-4f && (nx < 0 || c->v[i].hz < c->v[nx].hz) &&
            lo >= 0 && c->v[i].hz > c->v[lo].hz * 1.05f) nx = (int)i;
    const float fa = lo >= 0 ? c->v[lo].hz : c->root_hz, fb = nx >= 0 ? c->v[nx].hz : fa * 1.5f;
    /* Loop delay = line + one sample + the damping pole's delay (~1/(2 pi fc)). */
    const float fcl = fm_clampf(1800.0f * fm_exp2f(1.3f * c->color), 500.0f, 6000.0f);
    const float lag = 1.0f + DK_FS / (FM_TWO_PI * fcl);
    const float target[2] = {fm_maxf(dk_period(fa) - lag, 4.0f), fm_maxf(dk_period(fb) - lag, 4.0f)};
    if (s->d[0] < 1.0f) { s->d[0] = target[0]; s->d[1] = target[1]; }
    float level_a, level_da;
    dk_ramp(&s->level, dk_level(c), n, &level_a, &level_da);
    /* At the edge: loop gain crosses unity past mid Tension (saturation holds it),
     * and falls back below it as the scene goes quiet so the wave dies away. */
    const float edge = .965f + .07f * c->tension, cross = .18f + .2f * c->activity;
    const float lg = dk_onepole_g(fcl);
    const float self_depth = (2.0f + 10.0f * c->drift), hiss = .002f + .01f * c->grit;
    const float exg = dk_onepole_g(900.0f);
    float dd[2];
    for (int k = 0; k < 2; k++) dd[k] = (target[k] - s->d[k]) / (float)n * .05f;
    dk_ou_step(&s->self, &s->rng, (float)n * DK_INV_FS, 3.0f, 1.0f);
    for (uint32_t j = 0; j < n; j++, level_a += level_da) {
        /* Soft excitation: the voices themselves (tri) and a breath of noise, low-passed. */
        float ex = 0.0f;
        for (unsigned i = 0; i < c->n && i < DK_VOICES; i++) {
            if (c->v[i].amp < 1e-5f && s->amp[i] < 1e-5f) continue;
            s->amp[i] += .002f * (c->v[i].amp - s->amp[i]);
            s->ph[i] += dk_dt(c->v[i].hz);
            if (s->ph[i] >= 1.0f) s->ph[i] -= 1.0f;
            ex += s->amp[i] * dk_tri(s->ph[i]);
        }
        ex = dk_lp1(&s->ex, exg, .12f * ex + level_a * (.02f + .05f * c->grit) * dk_rand(&s->rng));
        float out[2];
        for (int k = 0; k < 2; k++) {
            s->d[k] += dd[k];
            const float off = self_depth * (.6f * s->y[k] + .4f * s->self.x);
            out[k] = dk_tap(s->buf[k], DK_SW_LEN - 1u, s->w, fm_clampf(s->d[k] + off, 2.0f, (float)DK_SW_LEN - 3.0f));
        }
        for (int k = 0; k < 2; k++) {
            const float fbk = dk_lp1(&s->loop[k], lg, (1.0f - cross) * out[k] + cross * out[k ^ 1]);
            const float hold = fm_minf(1.0f, level_a * (1.0f / DK_WORK_LEVEL));
            const float in = dk_sat(edge * (.86f + .14f * hold) * fbk + ex + level_a * hiss * dk_rand(&s->rng));
            s->buf[k][s->w & (DK_SW_LEN - 1u)] = dk_q16(in);
            s->y[k] = out[k];
        }
        s->w++;
        l[j] = .55f * out[0] + .2f * out[1];
        r[j] = .55f * out[1] + .2f * out[0];
    }
}

/* ---- 37 Iron Throat: clipping, slewing integrator filter that breathes ---- */
typedef struct {
    uint32_t rng; int init;
    float amp[DK_VOICES], ph[DK_VOICES][2], lp[2], bp[2], breath, bass[2];
    dk_ou_t ou[DK_VOICES];
} dk_throat_t;
DK_FITS(dk_throat_t);

static inline float dk_slew(float d, float limit) { return fm_clampf(d, -limit, limit); }

static void dk_throat(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_throat_t *s = DK_STATE(dk_throat_t);
    if (!s->init) {
        s->init = 1;
        s->rng = c->seed | 1u;
        for (int i = 0; i < DK_VOICES; i++) { s->ph[i][0] = dk_unit(&s->rng); s->ph[i][1] = dk_unit(&s->rng); }
    }
    const float pw = .5f - .3f * c->grit, sub = .55f + .45f * c->grit;   /* the pulse an octave down: the throat's chest */
    for (unsigned i = 0; i < c->n && i < DK_VOICES; i++) {
        float a, da;
        if (!dk_ramp(&s->amp[i], c->v[i].amp, n, &a, &da)) continue;
        const float hz = c->v[i].hz * dk_wander(&s->ou[i], &s->rng, c->drift, n);
        const float d0 = dk_dt(hz), d1 = dk_dt(hz * .5f * (1.0f + .002f * dk_tol(c->seed, 90u + i)));
        float gl, gr;
        dk_pan(c->v[i].pan, &gl, &gr);
        for (uint32_t j = 0; j < n; j++, a += da) {
            float p0 = s->ph[i][0] + d0, p1 = s->ph[i][1] + d1;
            if (p0 >= 1.0f) p0 -= 1.0f;
            if (p1 >= 1.0f) p1 -= 1.0f;
            s->ph[i][0] = p0;
            s->ph[i][1] = p1;
            const float y = .4f * a * (dk_saw(p0, d0) + sub * dk_pulse(p1, d1, pw));
            l[j] += gl * y;
            r[j] += gr * y;
        }
    }
    /* Looped attack/decay "breath": 3..9 s, opening the throat. */
    s->breath += (float)n * DK_INV_FS / (9.0f - 6.0f * c->activity);
    if (s->breath >= 1.0f) s->breath -= 1.0f;
    const float morph = .5f + .5f * c->color;                    /* BP (dark) .. LP (full) */
    const float q = 2.0f - 1.85f * c->tension, slew = .05f + .25f * (1.0f - c->grit);
    const float bassg = dk_onepole_g(160.0f);
    for (int k = 0; k < 2; k++) {
        float br = s->breath + (k ? .07f : 0.0f);
        if (br >= 1.0f) br -= 1.0f;
        const float env = br < .35f ? br / .35f : (1.0f - br) / .65f, env2 = env * env * (3.0f - 2.0f * env);
        const float fc = fm_clampf(120.0f * fm_exp2f(1.3f * c->color + 2.0f * env2 - .7f * c->distance) *
                                   (1.0f + .05f * dk_tol(c->seed, 5u + (uint32_t)k)), 60.0f, 3400.0f);
        const float g = 2.0f * fm_sinf(FM_PI * fc * DK_INV_FS);
        float *x = k ? r : l;
        for (uint32_t j = 0; j < n; j++) {
            const float in = x[j];
            const float hp = in - q * s->bp[k] - s->lp[k];
            s->bp[k] = 1.3f * dk_sat(.77f * (s->bp[k] + dk_slew(g * hp, slew)));
            s->lp[k] = 1.3f * dk_sat(.77f * (s->lp[k] + dk_slew(g * s->bp[k], slew)));
            s->bass[k] = s->bass[k] + bassg * (in - s->bass[k]);
            x[j] = (1.0f - morph) * 1.4f * s->bp[k] + morph * s->lp[k] + .45f * s->bass[k];
        }
    }
}

/* ---- 38 Rungler: shift-register chaos stepping through the chord ---- */
typedef struct {
    uint32_t rng; int init;
    uint8_t reg;
    float pa, pb, ped, hz_b, env, level, dac;
    dk_svf_t f[2];
    dk_ladder_t pedal;
    dk_ou_t ou;
} dk_rungler_t;
DK_FITS(dk_rungler_t);

static void dk_rungler(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_rungler_t *s = DK_STATE(dk_rungler_t);
    if (!s->init) {
        s->init = 1;
        s->rng = c->seed | 1u;
        s->reg = (uint8_t)(dk_hash(c->seed) | 0x21u);
        s->hz_b = c->root_hz;
    }
    /* Sounding notes, low to high: the quantised rungler picks among them. */
    float notes[DK_VOICES];
    unsigned m = 0;
    for (unsigned i = 0; i < c->n && i < DK_VOICES; i++)
        if (c->v[i].amp > 1e-4f && c->v[i].hz > 1.0f) {
            unsigned k = m++;
            while (k && notes[k - 1] > c->v[i].hz) { notes[k] = notes[k - 1]; k--; }
            notes[k] = c->v[i].hz;
        }
    float la, lda;
    dk_ramp(&s->level, dk_level(c), n, &la, &lda);
    const int lo = dk_lowest(c);
    const float ped_hz = lo >= 0 ? c->v[lo].hz : c->root_hz, pdt = dk_dt(ped_hz);
    const float clock = .55f * fm_exp2f(3.2f * c->activity) * fm_exp2f(.35f * c->drift * (s->dac - 3.5f) / 3.5f);
    const float adt = clock * DK_INV_FS, inject = .1f + .75f * c->drift;
    const float pg = dk_onepole_g(fm_clampf(ped_hz * 3.0f, 80.0f, 900.0f));
    const float decay = fm_expf(-1.0f / (DK_FS * (.12f + .7f * (1.0f - c->activity))));
    const float base = c->root_hz * 2.0f;
    for (uint32_t j = 0; j < n; j++, la += lda) {
        s->pa += adt;
        if (s->pa >= 1.0f) {                          /* clock edge: shift */
            s->pa -= 1.0f;
            const uint8_t last = (uint8_t)(s->reg >> 7 & 1u);
            const uint8_t b = (uint8_t)(dk_tri(s->pb) > 0.0f);
            const uint8_t data = dk_unit(&s->rng) < inject ? (uint8_t)(b ^ last) : last;
            s->reg = (uint8_t)(s->reg << 1 | data);
            s->dac = (float)((s->reg >> 5 & 1u) * 4u + (s->reg >> 6 & 1u) * 2u + (s->reg >> 7 & 1u));
            s->env = 1.0f;
            const unsigned d = (unsigned)s->dac;
            if (c->tension < .5f && m) s->hz_b = notes[d % m] * (d >= m ? 2.0f : 1.0f);
            else s->hz_b = base * fm_exp2f(s->dac * (1.6f / 7.0f));
        }
        s->env *= decay;
        const float hb = s->hz_b, bdt = dk_dt(hb);
        s->pb += bdt;
        if (s->pb >= 1.0f) s->pb -= 1.0f;
        const float width = .5f + .38f * dk_tri(s->pa);
        const float voice = .55f * dk_pulse(s->pb, bdt, width) + .45f * dk_tri(s->pb);
        s->ped += pdt;
        if (s->ped >= 1.0f) s->ped -= 1.0f;
        const float pedal = dk_ladder(&s->pedal, pg, 1.2f, .5f * dk_saw(s->ped, pdt));
        const float acc = la * (.45f + .55f * s->env);
        const float pan = (s->dac - 3.5f) * (.5f / 3.5f);
        l[j] = acc * voice * (.5f - .5f * pan) + la * .9f * pedal;
        r[j] = acc * voice * (.5f + .5f * pan) + la * .9f * pedal;
    }
    const float fc = fm_clampf(260.0f * fm_exp2f(s->dac * (2.4f / 7.0f) + 1.3f * c->color), 80.0f, 6000.0f);
    dk_svfc_t fcoef;
    dk_svf_coef(&fcoef, fc, 1.0f + 5.0f * c->tension);
    for (uint32_t j = 0; j < n; j++) {
        float bl, br;
        const float a = dk_svf(&fcoef, &s->f[0], l[j], &bl, 0), b = dk_svf(&fcoef, &s->f[1], r[j], &br, 0);
        l[j] = .8f * a + .5f * bl;
        r[j] = .8f * b + .5f * br;
    }
}

/* ---- 39 Twin Scream: ring-modulated pulse into two diode-fed peaks ---- */
typedef struct {
    uint32_t rng; int init;
    float amp[DK_VOICES], ph[DK_VOICES][2], ped, ped_amp;
    dk_k35_t hp[2], lp[2];
    dk_lp1_t sub;
    dk_ou_t ou[DK_VOICES], peak[4];
} dk_scream_t;
DK_FITS(dk_scream_t);

static void dk_scream(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_scream_t *s = DK_STATE(dk_scream_t);
    if (!s->init) {
        s->init = 1;
        s->rng = c->seed | 1u;
        for (int i = 0; i < DK_VOICES; i++) { s->ph[i][0] = dk_unit(&s->rng); s->ph[i][1] = dk_unit(&s->rng); }
    }
    const float ring = .2f + .6f * c->grit, ratio = 1.5f + .006f * dk_tol(c->seed, 7);
    for (unsigned i = 0; i < c->n && i < DK_VOICES; i++) {
        float a, da;
        if (!dk_ramp(&s->amp[i], c->v[i].amp, n, &a, &da)) continue;
        const float hz = c->v[i].hz * dk_wander(&s->ou[i], &s->rng, c->drift, n);
        const float d0 = dk_dt(hz), d1 = dk_dt(hz * ratio);
        float gl, gr;
        dk_pan(c->v[i].pan, &gl, &gr);
        for (uint32_t j = 0; j < n; j++, a += da) {
            float p0 = s->ph[i][0] + d0, p1 = s->ph[i][1] + d1;
            if (p0 >= 1.0f) p0 -= 1.0f;
            if (p1 >= 1.0f) p1 -= 1.0f;
            s->ph[i][0] = p0;
            s->ph[i][1] = p1;
            const float saw = dk_saw(p0, d0), pulse = dk_pulse(p1, d1, .42f);
            const float y = .4f * a * (.7f * saw + ring * saw * pulse);
            l[j] += gl * y;
            r[j] += gr * y;
        }
    }
    /* The two peaks of each side wander independently (9 s and 13 s). */
    const float dts = (float)n * DK_INV_FS;
    float drift[4];
    for (int k = 0; k < 4; k++) drift[k] = dk_ou_step(&s->peak[k], &s->rng, dts, k & 1 ? 13.0f : 9.0f, .35f + .3f * c->drift);
    /* MS-20 style: both peaks sing - the HPF peak whistles high, the LPF peak screams near self-oscillation. */
    const float hp_base = 480.0f * fm_exp2f(.8f * c->color), lp_base = 1600.0f * fm_exp2f(1.2f * c->color - .6f * c->distance);
    const float kh = 1.1f + .7f * c->tension, kl = 1.45f + .5f * c->tension;
    const int lo = dk_lowest(c);
    float pa, pda;
    dk_ramp(&s->ped_amp, lo >= 0 ? c->v[lo].amp : 0.0f, n, &pa, &pda);
    const float pdt = dk_dt(lo >= 0 ? c->v[lo].hz : c->root_hz), sg = dk_onepole_g(220.0f);
    for (int k = 0; k < 2; k++) {
        const float gh = dk_onepole_g(fm_clampf(hp_base * fm_exp2f(drift[2 * k]) * (1.0f + .05f * dk_tol(c->seed, 8u + (uint32_t)k)), 40.0f, 2500.0f));
        const float gl = dk_onepole_g(fm_clampf(lp_base * fm_exp2f(drift[2 * k + 1]) * (1.0f + .05f * dk_tol(c->seed, 10u + (uint32_t)k)), 200.0f, 7000.0f));
        float *x = k ? r : l;
        for (uint32_t j = 0; j < n; j++) {
            const float hp = x[j] - dk_k35(&s->hp[k], gh, kh, x[j]);
            x[j] = .8f * dk_k35(&s->lp[k], gl, kl, hp);
        }
    }
    for (uint32_t j = 0; j < n; j++, pa += pda) {        /* the dark pedal underneath, clean */
        s->ped += pdt;
        if (s->ped >= 1.0f) s->ped -= 1.0f;
        const float sub = dk_lp1(&s->sub, sg, dk_tri(s->ped)) * .55f * pa;
        l[j] += sub;
        r[j] += sub;
    }
}

/* ---- 40 Ring Matrix: neighbour ring products, trapezoid noise, spring ---- */
#define DK_SPRING 512u
typedef struct {
    uint32_t rng; int init;
    int16_t tank[2][DK_SPRING];
    uint32_t w;
    float amp[DK_VOICES], ph[DK_VOICES], last[DK_VOICES], trap, ap[2][4], damp[2];
    dk_ladder_t f[2];
    dk_ou_t ou[DK_VOICES];
} dk_matrix_t;
DK_FITS(dk_matrix_t);

static void dk_matrix(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_matrix_t *s = DK_STATE(dk_matrix_t);
    if (!s->init) {
        s->init = 1;
        s->rng = c->seed | 1u;
        for (int i = 0; i < DK_VOICES; i++) s->ph[i] = dk_unit(&s->rng);
    }
    unsigned act[DK_VOICES], m = 0;
    for (unsigned i = 0; i < c->n && i < DK_VOICES; i++)
        if (s->amp[i] > 1e-5f || c->v[i].amp > 1e-5f) act[m++] = i;
    /* VCS3-style trapezoid: rise, hold, fall, rest over 14..40 s. */
    s->trap += (float)n * DK_INV_FS / (40.0f - 26.0f * c->activity);
    if (s->trap >= 1.0f) s->trap -= 1.0f;
    const float tp = s->trap, trap = tp < .3f ? tp / .3f : tp < .5f ? 1.0f : tp < .8f ? (.8f - tp) / .3f : 0.0f;
    const float shape = .5f + .5f * c->color, ringmix = .35f + .5f * c->grit;
    float amps[DK_VOICES], das[DK_VOICES], dts[DK_VOICES], gls[DK_VOICES], grs[DK_VOICES];
    float level = 0.0f;
    for (unsigned q = 0; q < m; q++) {
        const unsigned i = act[q];
        dk_ramp(&s->amp[i], c->v[i].amp, n, &amps[q], &das[q]);
        dts[q] = dk_dt(c->v[i].hz * dk_wander(&s->ou[i], &s->rng, c->drift, n));
        dk_pan(c->v[i].pan, &gls[q], &grs[q]);
        level = fm_maxf(level, c->v[i].amp);
    }
    for (uint32_t j = 0; j < n; j++) {
        float o[DK_VOICES];
        for (unsigned q = 0; q < m; q++) {
            const unsigned i = act[q];
            s->ph[i] += dts[q];
            if (s->ph[i] >= 1.0f) s->ph[i] -= 1.0f;
            o[q] = (1.0f - shape) * dk_tri(s->ph[i]) + shape * .8f * dk_saw(s->ph[i], dts[q]);
        }
        float yl = 0.0f, yr = 0.0f;
        for (unsigned q = 0; q < m; q++) {
            const float a = amps[q];
            amps[q] += das[q];
            const float nb = q + 1 < m ? o[q + 1] : o[0];
            const float y = .32f * a * (.6f * o[q] + ringmix * o[q] * nb * (m > 1 ? 1.0f : 0.0f));
            yl += gls[q] * y;
            yr += grs[q] * y;
        }
        const float noise = level * trap * (.06f + .2f * c->grit) * dk_rand(&s->rng);
        l[j] = yl + noise;
        r[j] = yr - noise * .7f + .3f * noise * dk_rand(&s->rng);
    }
    const float fc = fm_clampf(300.0f * fm_exp2f(1.8f * c->color + 1.3f * trap - .6f * c->distance), 90.0f, 6500.0f);
    const float G[2] = {dk_onepole_g(fc * (1.0f + .04f * dk_tol(c->seed, 12))), dk_onepole_g(fc * (1.0f + .04f * dk_tol(c->seed, 13)))};
    const float k = 1.3f + 2.2f * c->tension;
    static const float LEN[2] = {433.0f, 491.0f};
    const float wet = .2f + .3f * c->distance, damp = dk_onepole_g(3200.0f);
    for (uint32_t j = 0; j < n; j++) {
        float out[2];
        for (int side = 0; side < 2; side++) {
            const float x = 1.35f * dk_ladder(&s->f[side], G[side], k, side ? r[j] : l[j]);
            /* Dispersive spring: a chirping allpass chain inside a damped loop. */
            float y = dk_tap(s->tank[side], DK_SPRING - 1u, s->w, LEN[side]);
            for (int a = 0; a < 4; a++) {
                const float g = .62f, v = y - g * s->ap[side][a];
                const float o = s->ap[side][a] + g * v;
                s->ap[side][a] = v;
                y = o;
            }
            s->damp[side] += damp * (y - s->damp[side]);
            s->tank[side][s->w & (DK_SPRING - 1u)] = dk_q16(.5f * x + .52f * s->damp[side]);
            out[side] = x + wet * s->damp[side];
        }
        s->w++;
        l[j] = out[0];
        r[j] = out[1];
    }
}

#define DK_IRON_ENGINES \
    {dk_choir, 1.129f, 1.0f, 1.0f, 0.5f}, {dk_srapa, 0.312f, 1.1f, 1.2f, 1.0f}, {dk_organism, 0.892f, 1.0f, 1.0f, .55f}, \
    {dk_standing, 2.355f, .8f, .7f, .5f}, {dk_throat, 1.503f, .9f, .9f, 0.3f}, {dk_rungler, 0.515f, 1.0f, 1.3f, .45f}, \
    {dk_scream, 1.241f, .9f, 1.0f, 0.3f}, {dk_matrix, 2.196f, .7f, .9f, 0.5f},
#endif
