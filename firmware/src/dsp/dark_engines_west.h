/* SPDX-License-Identifier: GPL-3.0-only
 * FM1 Dark 0.15 bank VI, "West coast and undertone" (ALGORITHM 41-48). Original
 * implementations of published techniques; see docs/dark/research/. */
#ifndef FM1_DARK_ENGINES_WEST_H
#define FM1_DARK_ENGINES_WEST_H

/* Phase-locked divide-down: the k-th subharmonic of a master oscillator, as a
 * band-limited saw (shape 0) or flip-flop square (shape 1). cnt counts master cycles. */
static inline float dk_sub(float ph, float dt, unsigned cnt, unsigned k, int square)
{
    const float sp = ((float)(cnt % k) + ph) / (float)k, sdt = dt / (float)k;
    return square ? dk_pulse(sp, sdt, .5f) : dk_saw(sp, sdt);
}

/* ---- 41 Mixtur: neon saw + undertone dividers through two vowel formants ---- */
typedef struct {
    uint32_t rng; int init;
    float amp[DK_VOICES], ph[DK_VOICES], jit[DK_VOICES], vow, sw[DK_VOICES];
    unsigned cnt[DK_VOICES];
    dk_svf_t fa[2], fb[2];
    dk_lp1_t body[2];
    dk_ou_t ou[DK_VOICES], fo;
} dk_mixtur_t;
DK_FITS(dk_mixtur_t);

static void dk_mixtur(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_mixtur_t *s = DK_STATE(dk_mixtur_t);
    if (!s->init) {
        s->init = 1;
        s->rng = c->seed | 1u;
        s->vow = dk_unit(&s->rng);
        for (int i = 0; i < DK_VOICES; i++) { s->ph[i] = dk_unit(&s->rng); s->jit[i] = 1.0f; s->sw[i] = dk_unit(&s->rng); }
    }
    static const unsigned DIV[4] = {4, 5, 6, 3};          /* the undertone minor, then the twelfth below */
    const float sub_level = .35f + .5f * c->tension;
    for (unsigned i = 0; i < c->n && i < DK_VOICES; i++) {
        float a, da;
        if (!dk_ramp(&s->amp[i], c->v[i].amp, n, &a, &da)) continue;
        const float hz = c->v[i].hz * dk_wander(&s->ou[i], &s->rng, c->drift, n), dt0 = dk_dt(hz);
        /* Each divider swells on its own slow cycle: the mixture keeps changing colour. */
        s->sw[i] += (float)n * DK_INV_FS * (.02f + .06f * c->activity) * (1.0f + .3f * dk_tol(c->seed, 100u + i));
        if (s->sw[i] >= 1.0f) s->sw[i] -= 1.0f;
        float lvl[4];
        for (int k = 0; k < 4; k++) {
            const float sub_hz = hz / (float)DIV[k];
            const float wave = .5f + .5f * fm_sin_turns(s->sw[i] + .25f * (float)k);
            lvl[k] = sub_hz < 28.0f ? 0.0f : sub_level * wave * (k == 3 ? .5f : 1.0f);
        }
        float gl, gr;
        dk_pan(c->v[i].pan, &gl, &gr);
        for (uint32_t j = 0; j < n; j++, a += da) {
            const float dt = fm_minf(dt0 * s->jit[i], .45f);
            float ph = s->ph[i] + dt;
            if (ph >= 1.0f) {
                ph -= 1.0f;
                s->cnt[i]++;
                s->jit[i] = 1.0f + (.001f + .004f * c->grit) * dk_rand(&s->rng);
            }
            s->ph[i] = ph;
            float y = dk_relax(ph, dt, .35f);
            for (int k = 0; k < 4; k++)
                if (lvl[k] > 0.0f) y += lvl[k] * dk_sub(ph, dt, s->cnt[i], DIV[k], 0);
            y *= .3f * a;
            l[j] += gl * y;
            r[j] += gr * y;
        }
    }
    /* Two vowel formants, crossfaded on a slow cycle (~40 s). */
    s->vow += (float)n * DK_INV_FS * .025f;
    if (s->vow >= 1.0f) s->vow -= 1.0f;
    const float x = .5f + .5f * fm_sin_turns(s->vow), shift = fm_exp2f(.7f * c->color - .3f * c->distance +
                                                                     dk_ou_step(&s->fo, &s->rng, (float)n * DK_INV_FS, 8.0f, .12f));
    dk_svfc_t ca[2], cb[2];
    for (int k = 0; k < 2; k++) {
        const float t = 1.0f + .04f * dk_tol(c->seed, 20u + (uint32_t)k);
        dk_svf_coef(&ca[k], 420.0f * shift * t, 3.0f + 4.0f * c->tension);
        dk_svf_coef(&cb[k], 1150.0f * shift * t, 4.0f + 5.0f * c->tension);
    }
    const float bg = dk_onepole_g(300.0f);
    for (uint32_t j = 0; j < n; j++) {
        float al, bl, ar, br;
        dk_svf(&ca[0], &s->fa[0], l[j], &al, 0);
        dk_svf(&cb[0], &s->fb[0], l[j], &bl, 0);
        dk_svf(&ca[1], &s->fa[1], r[j], &ar, 0);
        dk_svf(&cb[1], &s->fb[1], r[j], &br, 0);
        l[j] = 1.6f * ((1.0f - x) * al + x * bl) + .6f * dk_lp1(&s->body[0], bg, l[j]);
        r[j] = 1.6f * ((1.0f - x) * ar + x * br) + .6f * dk_lp1(&s->body[1], bg, r[j]);
    }
}

/* ---- 42 Undertow: two VCOs, two flip-flop subharmonics each, 24 dB ladder ---- */
typedef struct {
    uint32_t rng; int init;
    float ph[2], amp[2], rest[DK_VOICES], rph[DK_VOICES];
    unsigned cnt[2];
    dk_ladder_t f[2];
    dk_ou_t ou[2], cut;
} dk_undertow_t;
DK_FITS(dk_undertow_t);

static void dk_undertow(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_undertow_t *s = DK_STATE(dk_undertow_t);
    if (!s->init) { s->init = 1; s->rng = c->seed | 1u; s->ph[0] = dk_unit(&s->rng); s->ph[1] = dk_unit(&s->rng); }
    /* VCO 1 takes the lowest note, VCO 2 the next; other notes are faint saws above. */
    const int a0 = dk_lowest(c);
    int a1 = -1;
    for (unsigned i = 0; i < c->n; i++)
        if ((int)i != a0 && c->v[i].amp > 1e-4f && a0 >= 0 && c->v[i].hz > c->v[a0].hz * 1.05f &&
            (a1 < 0 || c->v[i].hz < c->v[a1].hz)) a1 = (int)i;
    const float hz[2] = {a0 >= 0 ? c->v[a0].hz : c->root_hz, a1 >= 0 ? c->v[a1].hz : (a0 >= 0 ? c->v[a0].hz : c->root_hz) * 1.4983f};
    float amp[2], dam[2], dt[2];
    dk_ramp(&s->amp[0], a0 >= 0 ? c->v[a0].amp : 0.0f, n, &amp[0], &dam[0]);
    dk_ramp(&s->amp[1], a1 >= 0 ? c->v[a1].amp : (a0 >= 0 ? .7f * c->v[a0].amp : 0.0f), n, &amp[1], &dam[1]);
    for (int k = 0; k < 2; k++) dt[k] = dk_dt(hz[k] * dk_wander(&s->ou[k], &s->rng, .3f + .7f * c->drift, n));
    /* Divisions: VCO1 /2 /3, VCO2 /3 /4 - the /2 and the fifth's /3 nearly meet and beat. */
    static const unsigned DIVS[2][2] = {{2, 3}, {3, 4}};
    const float sl = .55f + .35f * c->tension;
    for (uint32_t j = 0; j < n; j++) {
        float y[2];
        for (int k = 0; k < 2; k++) {
            float ph = s->ph[k] + dt[k];
            if (ph >= 1.0f) { ph -= 1.0f; s->cnt[k]++; }
            s->ph[k] = ph;
            float v = .6f * dk_saw(ph, dt[k]);
            for (int d = 0; d < 2; d++)
                if (hz[k] / (float)DIVS[k][d] >= 32.0f) v += sl * dk_sub(ph, dt[k], s->cnt[k], DIVS[k][d], 1);
            y[k] = v * amp[k];
            amp[k] += dam[k];
        }
        l[j] = .42f * (y[0] + .55f * y[1]);
        r[j] = .42f * (y[1] + .55f * y[0]);
    }
    for (unsigned i = 0; i < c->n && i < DK_VOICES; i++) {
        if ((int)i == a0 || (int)i == a1) { s->rest[i] = 0.0f; continue; }
        float a, da;
        if (!dk_ramp(&s->rest[i], .3f * c->v[i].amp, n, &a, &da)) continue;
        const float d = dk_dt(c->v[i].hz);
        float gl, gr;
        dk_pan(c->v[i].pan, &gl, &gr);
        for (uint32_t j = 0; j < n; j++, a += da) {
            s->rph[i] += d;
            if (s->rph[i] >= 1.0f) s->rph[i] -= 1.0f;
            const float y = .3f * a * dk_saw(s->rph[i], d);
            l[j] += gl * y;
            r[j] += gr * y;
        }
    }
    const float fc = fm_clampf(380.0f * fm_exp2f(1.6f * c->color + .8f * c->grit - .6f * c->distance +
                                                 dk_ou_step(&s->cut, &s->rng, (float)n * DK_INV_FS, 11.0f, .3f)), 70.0f, 4000.0f);
    const float k = .8f + 2.4f * c->tension;
    const float G0 = dk_onepole_g(fc * (1.0f + .04f * dk_tol(c->seed, 30))), G1 = dk_onepole_g(fc * (1.0f + .04f * dk_tol(c->seed, 31)));
    for (uint32_t j = 0; j < n; j++) {
        l[j] = 1.5f * dk_ladder(&s->f[0], G0, k, l[j]);
        r[j] = 1.5f * dk_ladder(&s->f[1], G1, k, r[j]);
    }
}

/* ---- 43 Timbre Fold: complex oscillator into the 259 folder (ADAA) ---- */
typedef struct {
    uint32_t rng; int init;
    float amp[DK_VOICES], ph[DK_VOICES], mph[DK_VOICES], sweep[DK_VOICES];
    dk_adaa_t aa[DK_VOICES];
    dk_lp1_t tone[2];
    dk_ou_t ou[DK_VOICES];
} dk_fold_t;
DK_FITS(dk_fold_t);

static void dk_fold(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_fold_t *s = DK_STATE(dk_fold_t);
    if (!s->init) {
        s->init = 1;
        s->rng = c->seed | 1u;
        for (int i = 0; i < DK_VOICES; i++) { s->ph[i] = dk_unit(&s->rng); s->mph[i] = dk_unit(&s->rng); s->sweep[i] = dk_unit(&s->rng); }
    }
    static const float RATIO[4] = {1.0f, 2.0f, 1.5f, .5f};   /* the modulation oscillator's tuning */
    const float index = .05f + .9f * c->tension, shape = .5f + .5f * c->color;
    const float tg = dk_onepole_g(fm_clampf(1330.0f * fm_exp2f(.9f * c->color - .5f * c->distance), 400.0f, 5000.0f));
    for (unsigned i = 0; i < c->n && i < DK_VOICES; i++) {
        float a, da;
        if (!dk_ramp(&s->amp[i], c->v[i].amp, n, &a, &da)) continue;
        const float hz = c->v[i].hz * dk_wander(&s->ou[i], &s->rng, c->drift, n);
        const float ratio = RATIO[dk_hash(c->seed + i) & 3u] * (1.0f + .0015f * dk_tol(c->seed, 110u + i));
        const float dt = dk_dt(hz), mdt = dk_dt(hz * ratio);
        /* The fold is slowly swept (8..30 s), each voice on its own cycle. */
        s->sweep[i] += (float)n * DK_INV_FS / (30.0f - 22.0f * c->activity) * (1.0f + .25f * dk_tol(c->seed, 120u + i));
        if (s->sweep[i] >= 1.0f) s->sweep[i] -= 1.0f;
        const float fold = .45f + (1.0f + 3.6f * c->grit) * (.5f - .5f * fm_cosf(FM_TWO_PI * s->sweep[i]));
        float gl, gr;
        dk_pan(c->v[i].pan, &gl, &gr);
        for (uint32_t j = 0; j < n; j++, a += da) {
            s->mph[i] += mdt;
            if (s->mph[i] >= 1.0f) s->mph[i] -= 1.0f;
            const float mod = fm_sin_turns(s->mph[i]);
            s->ph[i] += dt;
            if (s->ph[i] >= 1.0f) s->ph[i] -= 1.0f;
            const float p = dk_wrap(s->ph[i] + index * .25f * mod);
            const float carrier = (1.0f - shape) * fm_sin_turns(p) + shape * dk_tri(p);
            const float y = .17f * a * dk_fold259_aa(&s->aa[i], fold * carrier);
            l[j] += gl * y;
            r[j] += gr * y;
        }
    }
    for (uint32_t j = 0; j < n; j++) {
        l[j] = dk_lp1(&s->tone[0], tg, l[j]);
        r[j] = dk_lp1(&s->tone[1], tg, r[j]);
    }
}

/* ---- 44 Vactrol Rite: low tones struck through vactrol gates at ritual intervals ---- */
typedef struct {
    uint32_t rng; int init;
    float amp[DK_VOICES], ph[DK_VOICES], mph[DK_VOICES], clock[DK_VOICES], drive[DK_VOICES], burst[DK_VOICES], echo[DK_VOICES];
    dk_lpg_t g[DK_VOICES];
    dk_svfc_t gc[DK_VOICES];
    dk_ou_t ou[DK_VOICES];
} dk_rite_t;
DK_FITS(dk_rite_t);

static void dk_rite(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_rite_t *s = DK_STATE(dk_rite_t);
    if (!s->init) {
        s->init = 1;
        s->rng = c->seed | 1u;
        for (int i = 0; i < DK_VOICES; i++) { s->ph[i] = dk_unit(&s->rng); s->clock[i] = dk_unit(&s->rng); s->g[i].c = .2f; }
    }
    /* The gate rests almost closed (a breath of tone): the "thwak" lives in the strike. */
    const float floor_c = .03f + .07f * (1.0f - c->distance), q = .9f + 1.2f * c->tension, wood = .15f + .4f * c->grit;
    const float index = 1.2f + 3.0f * c->grit;               /* a rich FM source, as the 292 wants */
    for (unsigned i = 0; i < c->n && i < DK_VOICES; i++) {
        float a, da;
        if (!dk_ramp(&s->amp[i], c->v[i].amp, n, &a, &da)) continue;
        const float hz = c->v[i].hz * dk_wander(&s->ou[i], &s->rng, c->drift, n), dt = dk_dt(hz);
        /* Each voice strikes on its own slow interval (2.5..10 s): a ritual, never a grid. */
        const float period = (10.0f - 7.5f * c->activity) * (1.0f + .35f * dk_tol(c->seed, 130u + i));
        float gl, gr;
        dk_pan(c->v[i].pan, &gl, &gr);
        for (uint32_t j = 0; j < n; j++, a += da) {
            if ((j & 7u) == 0) {
                s->clock[i] += 8.0f * DK_INV_FS / period;
                if (s->clock[i] >= 1.0f) {
                    s->clock[i] -= 1.0f;
                    s->drive[i] = .004f * DK_FS;                 /* a 4 ms strike: the vactrol's fast transient */
                    s->burst[i] = 1.0f;
                    /* Ritual figure: sometimes a softer answering strike 180..320 ms later. */
                    if (dk_unit(&s->rng) < .3f + .5f * c->activity) s->echo[i] = (.18f + .14f * dk_unit(&s->rng)) * DK_FS;
                }
                if (s->echo[i] > 0.0f) {
                    s->echo[i] -= 8.0f;
                    if (s->echo[i] <= 0.0f) { s->drive[i] = .0025f * DK_FS; s->burst[i] = .6f; }
                }
                const float want = s->drive[i] > 0.0f ? 1.0f : floor_c;
                const float cond = dk_vactrol(&s->g[i], want, 8.0f * DK_INV_FS);
                dk_lpg_coef(&s->gc[i], cond * (.55f + .45f * fm_minf(1.0f, hz / 180.0f)), q);
            }
            if (s->drive[i] > 0.0f) s->drive[i] -= 1.0f;
            s->ph[i] += dt;
            if (s->ph[i] >= 1.0f) s->ph[i] -= 1.0f;
            s->mph[i] += dk_dt(hz * 1.5f);                      /* modulator a fifth above: woody, not bell */
            if (s->mph[i] >= 1.0f) s->mph[i] -= 1.0f;
            s->burst[i] *= .996f;
            const float fm = index * (.35f + .65f * s->g[i].c);  /* brighter while the gate is open */
            const float src = fm_sin_turns(s->ph[i] + .16f * fm * fm_sin_turns(s->mph[i])) + wood * s->burst[i] * dk_rand(&s->rng);
            const float y = 2.2f * a * dk_lpg(&s->gc[i], &s->g[i], src);
            l[j] += gl * y;
            r[j] += gr * y;
        }
    }
}

/* ---- 45 Sideband: through-zero linear FM, folding and multiplication, agitation delay ---- */
#define DK_AG_LEN 512u
typedef struct {
    uint32_t rng; int init;
    int16_t dl[2][DK_AG_LEN];
    uint32_t w;
    float amp[DK_VOICES], ph[DK_VOICES], mph[DK_VOICES], idx, agit;
    dk_lp1_t tone[2], fbl[2];
    dk_ou_t ou[DK_VOICES], im;
} dk_sideband_t;
DK_FITS(dk_sideband_t);

static void dk_sideband(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_sideband_t *s = DK_STATE(dk_sideband_t);
    if (!s->init) {
        s->init = 1;
        s->rng = c->seed | 1u;
        for (int i = 0; i < DK_VOICES; i++) { s->ph[i] = dk_unit(&s->rng); s->mph[i] = dk_unit(&s->rng); }
    }
    static const float INHARM[4] = {1.4142f, 2.7183f, 1.2599f, 3.1416f};
    const float ratio = INHARM[dk_hash(c->seed ^ 0x45u) & 3u];
    const float index = (.3f + 2.2f * c->tension) * fm_exp2f(dk_ou_step(&s->im, &s->rng, (float)n * DK_INV_FS, 6.0f, .5f));
    const float overtone = .6f + 2.2f * c->grit, multiply = .2f + .5f * c->activity;
    for (unsigned i = 0; i < c->n && i < DK_VOICES; i++) {
        float a, da;
        if (!dk_ramp(&s->amp[i], c->v[i].amp, n, &a, &da)) continue;
        const float hz = c->v[i].hz * dk_wander(&s->ou[i], &s->rng, c->drift, n);
        const float dt = hz * DK_INV_FS, mdt = dk_dt(hz * ratio);
        float gl, gr;
        dk_pan(c->v[i].pan, &gl, &gr);
        for (uint32_t j = 0; j < n; j++, a += da) {
            s->mph[i] += mdt;
            if (s->mph[i] >= 1.0f) s->mph[i] -= 1.0f;
            const float mod = dk_tri(s->mph[i]);
            float ph = s->ph[i] + dt * (1.0f + index * mod);       /* through zero: may run backwards */
            ph -= fm_floorf(ph);
            s->ph[i] = ph;
            const float core = dk_tri(ph);
            const float folded = fm_sin_turns(.25f * overtone * core);   /* OVERTONE */
            const float y = .5f * a * ((1.0f - multiply) * folded + multiply * folded * (.5f + .5f * mod));
            l[j] += gl * y;
            r[j] += gr * y;
        }
    }
    /* Agitation: a short, modulated feedback delay that thickens and unsettles. */
    s->agit += (float)n * DK_INV_FS * .13f;
    if (s->agit >= 1.0f) s->agit -= 1.0f;
    const float base = 150.0f + 180.0f * c->distance, fb = .35f + .3f * c->tension;
    const float tg = dk_onepole_g(fm_clampf(2600.0f * fm_exp2f(c->color), 700.0f, 8000.0f)), fg = dk_onepole_g(1800.0f);
    for (uint32_t j = 0; j < n; j++) {
        float out[2];
        for (int k = 0; k < 2; k++) {
            const float d = base * (1.0f + (k ? .23f : 0.0f)) + 25.0f * fm_sin_turns(s->agit + (k ? .25f : 0.0f));
            const float y = dk_tap(s->dl[k], DK_AG_LEN - 1u, s->w, d);
            const float x = k ? r[j] : l[j];
            s->dl[k][s->w & (DK_AG_LEN - 1u)] = dk_q16(x + fb * dk_lp1(&s->fbl[k], fg, y));
            out[k] = dk_lp1(&s->tone[k], tg, x + .45f * y);
        }
        s->w++;
        l[j] = out[0];
        r[j] = out[1];
    }
}

/* ---- 46 Dusk Brass: two filtered layers per voice, brilliance swells, ensemble ---- */
#define DK_ENS_LEN 256u                 /* taps reach 200 samples */
typedef struct {
    uint32_t rng; int init;
    int16_t ens[2][DK_ENS_LEN];
    uint32_t w;
    float amp[DK_VOICES], ph[DK_VOICES][2], swell[DK_VOICES], hp[DK_VOICES][2], rmod, rph, eph[3], pwm[DK_VOICES];
    dk_svf_t lp[DK_VOICES][2];
    dk_ou_t ou[DK_VOICES];
} dk_brass_t;
DK_FITS(dk_brass_t);

static void dk_brass(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_brass_t *s = DK_STATE(dk_brass_t);
    if (!s->init) {
        s->init = 1;
        s->rng = c->seed | 1u;
        for (int i = 0; i < DK_VOICES; i++) { s->ph[i][0] = dk_unit(&s->rng); s->ph[i][1] = dk_unit(&s->rng); s->swell[i] = dk_unit(&s->rng); }
        for (int k = 0; k < 3; k++) s->eph[k] = (float)k / 3.0f;
    }
    /* Ring modulator whose speed sweeps slowly up and back (~24 s). */
    s->rmod += (float)n * DK_INV_FS / 24.0f;
    if (s->rmod >= 1.0f) s->rmod -= 1.0f;
    const float rhz = .4f * fm_exp2f(5.5f * (.5f - .5f * fm_cosf(FM_TWO_PI * s->rmod))), rdt = rhz * DK_INV_FS;
    const float ring = .08f + .3f * c->grit, hpg = dk_onepole_g(90.0f);
    for (unsigned i = 0; i < c->n && i < DK_VOICES; i++) {
        float a, da;
        if (!dk_ramp(&s->amp[i], c->v[i].amp, n, &a, &da)) continue;
        const float hz = c->v[i].hz * dk_wander(&s->ou[i], &s->rng, c->drift, n);
        const float d0 = dk_dt(hz * fm_exp2f(-.0035f)), d1 = dk_dt(hz * fm_exp2f(.0035f + .002f * dk_tol(c->seed, 140u + i)));
        /* Brilliance swells like aftertouch: each voice breathes on its own 6..14 s cycle. */
        s->swell[i] += (float)n * DK_INV_FS / (14.0f - 8.0f * c->activity) * (1.0f + .2f * dk_tol(c->seed, 150u + i));
        if (s->swell[i] >= 1.0f) s->swell[i] -= 1.0f;
        const float b = .5f - .5f * fm_cosf(FM_TWO_PI * s->swell[i]);
        /* Brilliance: a brassy opening from ~2x to ~14x the note, with a resonant edge as it peaks. */
        const float fc = fm_clampf(hz * (2.0f + 12.0f * b * b) * fm_exp2f(1.2f * c->color - .6f * c->distance), 120.0f, 8000.0f);
        dk_svfc_t fcs[2];
        dk_svf_coef(&fcs[0], fc, 1.0f + 1.5f * b + 1.4f * c->tension);
        dk_svf_coef(&fcs[1], fc * 1.18f, 1.0f + 1.5f * b + 1.4f * c->tension);
        s->pwm[i] += (float)n * DK_INV_FS * (.35f + .2f * dk_tol(c->seed, 155u + i));
        if (s->pwm[i] >= 1.0f) s->pwm[i] -= 1.0f;
        const float width = .5f + .32f * fm_sin_turns(s->pwm[i]);   /* the second voice's PWM */
        float gl, gr;
        dk_pan(c->v[i].pan, &gl, &gr);
        for (uint32_t j = 0; j < n; j++, a += da) {
            float p0 = s->ph[i][0] + d0, p1 = s->ph[i][1] + d1;
            if (p0 >= 1.0f) p0 -= 1.0f;
            if (p1 >= 1.0f) p1 -= 1.0f;
            s->ph[i][0] = p0;
            s->ph[i][1] = p1;
            float x0 = dk_saw(p0, d0), x1 = dk_pulse(p1, d1, width);
            s->hp[i][0] += hpg * (x0 - s->hp[i][0]);
            s->hp[i][1] += hpg * (x1 - s->hp[i][1]);
            const float y0 = dk_svf(&fcs[0], &s->lp[i][0], x0 - s->hp[i][0], 0, 0);
            const float y1 = dk_svf(&fcs[1], &s->lp[i][1], x1 - s->hp[i][1], 0, 0);
            const float y = .42f * a * (y0 + .8f * y1);
            l[j] += gl * y;
            r[j] += gr * y;
        }
    }
    /* Ring mod (blended in) then a three-phase BBD-style ensemble. */
    static const float ER[3] = {.61f, .83f, 1.13f};
    /* The ensemble's LFOs (under 1.2 Hz) are straight across a block: sampled at its edges, interpolated. */
    float lfo[2][3], dlfo[2][3];
    for (int k = 0; k < 3; k++)
        for (int side = 0; side < 2; side++) {
            const float p0 = s->eph[k] + (side ? .17f : 0.0f), p1 = p0 + ER[k] * DK_INV_FS * (float)n;
            lfo[side][k] = 140.0f + 60.0f * fm_sin_turns(p0);
            dlfo[side][k] = (140.0f + 60.0f * fm_sin_turns(p1) - lfo[side][k]) / (float)n;
        }
    for (uint32_t j = 0; j < n; j++) {
        s->rph += rdt;
        if (s->rph >= 1.0f) s->rph -= 1.0f;
        const float rm = fm_sin_turns(s->rph);
        float x[2] = {l[j] * (1.0f - ring + ring * rm), r[j] * (1.0f - ring + ring * rm)};
        float out[2] = {0, 0};
        for (int k = 0; k < 3; k++) {
            s->eph[k] += ER[k] * DK_INV_FS;
            if (s->eph[k] >= 1.0f) s->eph[k] -= 1.0f;
        }
        for (int side = 0; side < 2; side++) {
            s->ens[side][s->w & (DK_ENS_LEN - 1u)] = dk_q16(x[side]);
            float e = 0.0f;
            for (int k = 0; k < 3; k++) {
                e += dk_tap(s->ens[side], DK_ENS_LEN - 1u, s->w, lfo[side][k]);
                lfo[side][k] += dlfo[side][k];
            }
            out[side] = .45f * x[side] + .45f * e;
        }
        s->w++;
        l[j] = out[0];
        r[j] = out[1];
    }
}

/* ---- 47 Vector Wraith: a stepped formant wavetable on a vector orbit, 24 dB ladder ---- */
#include "dark_wraith_table.h"
typedef struct {
    uint32_t rng; int init;
    float amp[DK_VOICES], ph[DK_VOICES], pos[DK_VOICES], from[DK_VOICES], xf[DK_VOICES], orbit[2];
    dk_ladder_t f[2];
    dk_ou_t ou[DK_VOICES];
} dk_vector_t;
DK_FITS(dk_vector_t);

static inline float dk_wt(int wave, float ph)
{
    const float x = ph * (float)DK_WT_LEN;
    const int i = (int)x;
    const float f = x - (float)i, a = DK_WRAITH[wave][i & (DK_WT_LEN - 1)], b = DK_WRAITH[wave][(i + 1) & (DK_WT_LEN - 1)];
    return (a + f * (b - a)) * (1.0f / 32000.0f);
}

static void dk_vector(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_vector_t *s = DK_STATE(dk_vector_t);
    if (!s->init) {
        s->init = 1;
        s->rng = c->seed | 1u;
        s->orbit[0] = dk_unit(&s->rng);
        s->orbit[1] = dk_unit(&s->rng);
        for (int i = 0; i < DK_VOICES; i++) { s->ph[i] = dk_unit(&s->rng); s->xf[i] = 1.0f; }
    }
    /* A Lissajous orbit (~23 s and ~37 s): x scans the table, y opens the filter. */
    const float speed = .5f + 1.5f * c->activity;
    s->orbit[0] += (float)n * DK_INV_FS * speed / 23.0f;
    s->orbit[1] += (float)n * DK_INV_FS * speed / 37.0f;
    for (int k = 0; k < 2; k++) if (s->orbit[k] >= 1.0f) s->orbit[k] -= 1.0f;
    const float xfade = (float)n / (.006f * DK_FS);          /* 6 ms between steps: audible, never a click */
    for (unsigned i = 0; i < c->n && i < DK_VOICES; i++) {
        float a, da;
        if (!dk_ramp(&s->amp[i], c->v[i].amp, n, &a, &da)) continue;
        const float hz = c->v[i].hz * dk_wander(&s->ou[i], &s->rng, c->drift, n);
        const float dt = dk_dt(hz);
        /* Stepped scan: the wave index moves in whole steps, like the original's table walk. */
        const float x = .5f + .5f * fm_sin_turns(s->orbit[0] + .13f * (float)i);
        const float want = fm_floorf(x * (float)(DK_WT_WAVES - 1) * (.4f + .6f * (.5f + .5f * c->color)) + .5f);
        if (want != s->pos[i]) { s->from[i] = s->pos[i]; s->pos[i] = want; s->xf[i] = 0.0f; }
        const float x0 = s->xf[i], x1 = fm_minf(1.0f, x0 + xfade), dx = (x1 - x0) / (float)n;
        s->xf[i] = x1;
        const int w1 = (int)s->pos[i], w0 = (int)s->from[i];
        float gl, gr, mix = x0;
        dk_pan(c->v[i].pan, &gl, &gr);
        for (uint32_t j = 0; j < n; j++, a += da, mix += dx) {
            s->ph[i] += dt;
            if (s->ph[i] >= 1.0f) s->ph[i] -= 1.0f;
            const float v = mix >= 1.0f ? dk_wt(w1, s->ph[i]) : (1.0f - mix) * dk_wt(w0, s->ph[i]) + mix * dk_wt(w1, s->ph[i]);
            const float o = .5f * a * v;
            l[j] += gl * o;
            r[j] += gr * o;
        }
    }
    const float y = fm_sin_turns(s->orbit[1]);
    const float fc = fm_clampf(900.0f * fm_exp2f(1.4f * c->color + 1.1f * y - .7f * c->distance), 140.0f, 8000.0f);
    const float k = 1.4f + 2.0f * c->tension;
    const float G0 = dk_onepole_g(fc * (1.0f + .04f * dk_tol(c->seed, 40))), G1 = dk_onepole_g(fc * (1.0f + .04f * dk_tol(c->seed, 41)));
    for (uint32_t j = 0; j < n; j++) {
        l[j] = 1.45f * dk_ladder(&s->f[0], G0, k, l[j]);
        r[j] = 1.45f * dk_ladder(&s->f[1], G1, k, r[j]);
    }
}

/* ---- 48 Still Partials: pure partials with near-unison partners, valve warmth ---- */
typedef struct {
    uint32_t rng; int init;
    float amp[DK_VOICES], re[DK_VOICES][6], im[DK_VOICES][6];   /* recursive phasors: pure sines */
    dk_ou_t beat[DK_VOICES][3], ou[DK_VOICES];
} dk_still_t;
DK_FITS(dk_still_t);

static void dk_still(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_still_t *s = DK_STATE(dk_still_t);
    if (!s->init) {
        s->init = 1;
        s->rng = c->seed | 1u;
        for (int i = 0; i < DK_VOICES; i++)
            for (int k = 0; k < 6; k++) {
                const float p = dk_unit(&s->rng);
                s->re[i][k] = fm_sin_turns(dk_wrap(p + .25f));
                s->im[i][k] = fm_sin_turns(p);
            }
    }
    static const float PART[3] = {1.0f, 2.0f, 3.0f}, LVL[3] = {1.0f, .32f, .14f};
    const float bright = fm_exp2f(.8f * c->color);
    const float dts = (float)n * DK_INV_FS;
    for (unsigned i = 0; i < c->n && i < DK_VOICES; i++) {
        float a, da;
        if (!dk_ramp(&s->amp[i], c->v[i].amp, n, &a, &da)) continue;
        const float hz = c->v[i].hz * dk_wander(&s->ou[i], &s->rng, .4f * c->drift, n);
        float dt[6], lv[3], cr[6], ci[6];
        for (int k = 0; k < 3; k++) {
            /* The partner beats at .05..0.5 Hz, and that rate itself wanders over ~40 s. */
            const float rate = (.05f + .3f * c->tension) * fm_exp2f(dk_ou_step(&s->beat[i][k], &s->rng, dts, 40.0f, .6f)) *
                               (1.0f + .5f * (float)k);
            dt[2 * k] = dk_dt(hz * PART[k]);
            dt[2 * k + 1] = dk_dt(hz * PART[k] + rate);
            lv[k] = LVL[k] * (k ? bright : 1.0f);
        }
        float gl, gr;
        dk_pan(c->v[i].pan, &gl, &gr);
        float *re = s->re[i], *im = s->im[i];
        for (int q = 0; q < 6; q++) {
            cr[q] = fm_sin_turns(dk_wrap(dt[q] + .25f));
            ci[q] = fm_sin_turns(dt[q]);
            const float g = 1.5f - .5f * (re[q] * re[q] + im[q] * im[q]);   /* hold the radius at 1 */
            re[q] *= g;
            im[q] *= g;
        }
        for (uint32_t j = 0; j < n; j++, a += da) {
            float yl = 0.0f, yr = 0.0f;
            for (int q = 0; q < 6; q++) {
                const float r0 = re[q];
                re[q] = r0 * cr[q] - im[q] * ci[q];
                im[q] = im[q] * cr[q] + r0 * ci[q];
            }
            for (int k = 0; k < 3; k++) {
                const float x = lv[k] * im[2 * k], y = lv[k] * im[2 * k + 1];
                yl += .6f * x + .4f * y;            /* partners lean to opposite sides */
                yr += .4f * x + .6f * y;
            }
            l[j] += .45f * a * gl * 2.0f * yl;
            r[j] += .45f * a * gr * 2.0f * yr;
        }
    }
    const float drive = 1.0f + 1.5f * c->grit;
    for (uint32_t j = 0; j < n; j++) {                    /* gentle valve: asymmetric, mostly even harmonics */
        l[j] = dk_asym(drive * l[j]) / drive;
        r[j] = dk_asym(drive * r[j]) / drive;
    }
}

#define DK_WEST_ENGINES \
    {dk_mixtur, 0.611f, 1.0f, 1.0f, .6f}, {dk_undertow, 1.534f, .8f, .8f, .1f}, {dk_fold, 1.242f, 1.0f, 1.1f, .5f}, \
    {dk_rite, 3.285f, 1.2f, 1.2f, .3f}, {dk_sideband, 1.068f, .9f, .8f, .5f}, {dk_brass, 0.954f, 1.5f, 1.0f, .4f}, \
    {dk_vector, 0.620f, 1.0f, 1.0f, .5f}, {dk_still, 1.118f, 1.1f, .8f, .52f},
#endif
