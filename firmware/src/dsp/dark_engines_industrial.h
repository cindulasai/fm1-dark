/* SPDX-License-Identifier: GPL-3.0-only
 * FM1 Dark 0.15 bank VIII, "Industrial and cosmic" (ALGORITHM 57-64).
 * Original implementations; see docs/dark/research/dark-artists.md and room-filling.md. */
#ifndef FM1_DARK_ENGINES_INDUSTRIAL_H
#define FM1_DARK_ENGINES_INDUSTRIAL_H

/* ---- 57 Transformer: rectified hum series on the root, magnetostriction, contacts ---- */
typedef struct {
    uint32_t rng; int init;
    float ph, level, amp[DK_VOICES], vph[DK_VOICES], arc, crackle;
    dk_svf_t buzz[2], click[2];
    dk_ou_t ou, load;
} dk_transformer_t;
DK_FITS(dk_transformer_t);

static void dk_transformer(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_transformer_t *s = DK_STATE(dk_transformer_t);
    if (!s->init) { s->init = 1; s->rng = c->seed | 1u; }
    const float dts = (float)n * DK_INV_FS;
    /* The hum is locked to the scene's root, folded to mains-like 40..80 Hz. */
    const int lo = dk_lowest(c);
    const float f = dk_octave_into(lo >= 0 ? c->v[lo].hz : c->root_hz, 40.0f) * dk_wander(&s->ou, &s->rng, .2f * c->drift, n);
    const float load = .5f + .5f * dk_ou_step(&s->load, &s->rng, dts, 5.0f, .6f);   /* the grid's load wanders */
    float la, lda;
    dk_ramp(&s->level, dk_level(c), n, &la, &lda);
    dk_svfc_t bc, cc;
    dk_svf_coef(&bc, fm_clampf(1400.0f * fm_exp2f(c->color), 500.0f, 4500.0f), 2.0f + 3.0f * c->tension);
    dk_svf_coef(&cc, 3200.0f, 6.0f);
    const float dt = dk_dt(f), mag = 2.0f + 10.0f * c->grit, flick = .00002f + .0005f * c->grit * c->grit;
    for (uint32_t j = 0; j < n; j++, la += lda) {
        s->ph += dt;
        if (s->ph >= 1.0f) s->ph -= 1.0f;
        const float p = s->ph;
        /* Full-wave rectified series: even harmonics strong, the fundamental from core asymmetry. */
        float hum = .35f * fm_sin_turns(p) + fm_sin_turns(dk_wrap(2.0f * p)) * .9f + .42f * fm_sin_turns(dk_wrap(4.0f * p)) +
                    .22f * fm_sin_turns(dk_wrap(6.0f * p)) + .14f * fm_sin_turns(dk_wrap(3.0f * p)) + .1f * fm_sin_turns(dk_wrap(8.0f * p));
        /* Magnetostriction: the core's 2f hum squeezed hard into a buzz. */
        const float ms = dk_sat(mag * fm_sin_turns(dk_wrap(2.0f * p) + .07f * load)) - dk_sat(mag * .3f);
        /* Contacts: rare arcs that crackle and briefly sag the hum. */
        if (dk_unit(&s->rng) < flick) s->arc = 1.0f;
        s->arc *= .9985f;
        const float crack = s->arc * (dk_unit(&s->rng) < .3f ? dk_rand(&s->rng) : 0.0f);
        float bl, br, cl, cr;
        dk_svf(&bc, &s->buzz[0], ms, &bl, 0);
        dk_svf(&bc, &s->buzz[1], ms * .9f + .1f * dk_rand(&s->rng), &br, 0);
        dk_svf(&cc, &s->click[0], crack, &cl, 0);
        dk_svf(&cc, &s->click[1], crack * dk_rand(&s->rng), &cr, 0);
        const float body = la * (1.0f - .5f * s->arc) * (.55f + .2f * load);
        l[j] = body * (hum + .5f * bl) + la * 1.4f * cl;
        r[j] = body * (hum + .5f * br) + la * 1.4f * cr;
    }
    /* The chord sings faintly in the coils. */
    for (unsigned i = 0; i < c->n && i < DK_VOICES; i++) {
        float a, da;
        if (!dk_ramp(&s->amp[i], c->v[i].amp, n, &a, &da)) continue;
        const float vdt = dk_dt(c->v[i].hz);
        float gl, gr;
        dk_pan(c->v[i].pan, &gl, &gr);
        for (uint32_t j = 0; j < n; j++, a += da) {
            s->vph[i] += vdt;
            if (s->vph[i] >= 1.0f) s->vph[i] -= 1.0f;
            const float y = .22f * a * (fm_sin_turns(s->vph[i]) + .3f * dk_tri(s->vph[i]));
            l[j] += gl * y;
            r[j] += gr * y;
        }
    }
}

/* ---- 58 Ventilation: noise through rotating combs tuned to the chord, blade-pass sub ---- */
#define DK_VENT_LEN 512u
typedef struct {
    uint32_t rng; int init;
    int16_t comb[2][DK_VENT_LEN];
    uint32_t w;
    float d[2], rot, blade, sph, level;
    dk_lp1_t pink[3], air[2], duct[2];
    dk_ou_t ou;
} dk_vent_t;
DK_FITS(dk_vent_t);

static void dk_vent(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_vent_t *s = DK_STATE(dk_vent_t);
    if (!s->init) { s->init = 1; s->rng = c->seed | 1u; }
    float notes[DK_VOICES];
    const unsigned m = dk_notes(c, notes, 0);
    const float na = m ? notes[0] : c->root_hz, nb = m > 1 ? notes[1] : na * 1.5f;
    const float want[2] = {DK_FS / dk_octave_into(na, 50.0f) - 1.0f, DK_FS / dk_octave_into(nb, 50.0f) - 1.0f};
    for (int k = 0; k < 2; k++) s->d[k] = s->d[k] < 1.0f ? want[k] : s->d[k] + .03f * (want[k] - s->d[k]);
    float la, lda;
    dk_ramp(&s->level, dk_level(c), n, &la, &lda);
    /* The fan turns slowly: the comb notches sweep a little, the blades pass 2..7 times a second. */
    s->rot += (float)n * DK_INV_FS * (.03f + .1f * c->drift);
    if (s->rot >= 1.0f) s->rot -= 1.0f;
    const float bpr = 2.0f + 5.0f * c->activity, bdt = bpr * DK_INV_FS;
    const float sub_hz = dk_octave_into(na, 32.0f), sdt = dk_dt(sub_hz);
    const float fb = .55f + .38f * c->tension, ag = dk_onepole_g(fm_clampf(1500.0f * fm_exp2f(1.2f * c->color - .8f * c->distance), 250.0f, 6000.0f));
    const float pg[3] = {dk_onepole_g(60.0f), dk_onepole_g(400.0f), dk_onepole_g(2500.0f)}, dg = dk_onepole_g(140.0f);
    for (uint32_t j = 0; j < n; j++, la += lda) {
        /* Rough pink noise: three one-poles summed. */
        const float wn = dk_rand(&s->rng);
        const float pink = 2.2f * dk_lp1(&s->pink[0], pg[0], wn) + .9f * dk_lp1(&s->pink[1], pg[1], wn) + .35f * dk_lp1(&s->pink[2], pg[2], wn);
        s->blade += bdt;
        if (s->blade >= 1.0f) s->blade -= 1.0f;
        const float bp = .5f + .5f * fm_cosf(FM_TWO_PI * s->blade), thump = bp * bp * bp;
        s->sph += sdt;
        if (s->sph >= 1.0f) s->sph -= 1.0f;
        const float sub = fm_sin_turns(s->sph) * (.35f + .65f * thump);
        float out[2];
        for (int k = 0; k < 2; k++) {
            const float sweep = 1.0f + .04f * fm_sin_turns(s->rot + (k ? .25f : 0.0f));
            const float y = dk_tap(s->comb[k], DK_VENT_LEN - 1u, s->w, fm_clampf(s->d[k] * sweep, 4.0f, (float)DK_VENT_LEN - 4.0f));
            const float x = pink * (.85f + .15f * thump) * (k ? .9f : 1.0f) + (k ? .1f * wn : 0.0f);
            s->comb[k][s->w & (DK_VENT_LEN - 1u)] = dk_q16(dk_sat(.4f * x + fb * y));
            out[k] = dk_lp1(&s->air[k], ag, .5f * y + .25f * x) + .6f * dk_lp1(&s->duct[k], dg, x);
        }
        s->w++;
        l[j] = la * (out[0] + .7f * sub);
        r[j] = la * (out[1] + .7f * sub);
    }
}

/* ---- 59 Iron Bells: rare, distant two-operator bells with a spring tail ---- */
#define DK_BELLS 4
#define DK_BELL_TANK 512u
typedef struct { float cph, mph, hz, ratio, env, idx, pan; } dk_bell_t;
typedef struct {
    uint32_t rng; int init;
    int16_t tank[2][DK_BELL_TANK];
    uint32_t w;
    dk_bell_t b[DK_BELLS];
    float clock, level, hum, ap[2][3], damp[2];
    dk_ou_t ou;
} dk_bells_t;
DK_FITS(dk_bells_t);

static void dk_bells(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_bells_t *s = DK_STATE(dk_bells_t);
    if (!s->init) { s->init = 1; s->rng = c->seed | 1u; s->clock = .7f; }
    float notes[DK_VOICES];
    const unsigned m = dk_notes(c, notes, 0);
    float la, lda;
    dk_ramp(&s->level, dk_level(c), n, &la, &lda);
    static const float RATIOS[4] = {1.41f, 3.5f, 2.76f, 1.17f};
    /* Strikes come rarely and irregularly: every 4..16 s. */
    s->clock -= (float)n * DK_INV_FS / (16.0f - 12.0f * c->activity);
    if (s->clock <= 0.0f && m && la > 1e-4f) {
        s->clock = .6f + .8f * dk_unit(&s->rng);
        unsigned k = 0;
        for (unsigned q = 1; q < DK_BELLS; q++) if (s->b[q].env < s->b[k].env) k = q;
        dk_bell_t *b = &s->b[k];
        const unsigned which = dk_hash(s->rng++) % m;
        b->hz = dk_octave_into(notes[which], 220.0f) * (dk_unit(&s->rng) < .3f ? .5f : 1.0f);
        b->ratio = RATIOS[dk_hash(s->rng++) & 3u] * (1.0f + .003f * dk_tol(c->seed, 300u + k));
        b->env = 1.0f;
        b->idx = 1.0f;
        b->pan = .8f * dk_rand(&s->rng);
    }
    const float decay = fm_expf(-1.0f / (DK_FS * (3.0f + 6.0f * c->tension)));
    const float idecay = fm_expf(-1.0f / (DK_FS * (.5f + 1.0f * c->tension)));
    const float depth = 1.2f + 3.0f * c->grit;
    float gl[DK_BELLS], gr[DK_BELLS], cdt[DK_BELLS], mdt[DK_BELLS];
    for (int k = 0; k < DK_BELLS; k++) {
        dk_pan(s->b[k].pan, &gl[k], &gr[k]);
        cdt[k] = dk_dt(s->b[k].hz);
        mdt[k] = dk_dt(s->b[k].hz * s->b[k].ratio);
    }
    /* A faint bowed bell on the lowest note keeps the floor alive between strikes. */
    const float bowed = dk_octave_into(m ? notes[0] : c->root_hz, 55.0f) * dk_wander(&s->ou, &s->rng, .3f * c->drift, n), hdt = dk_dt(bowed);
    static const float LEN[2] = {463.0f, 499.0f};
    const float damp = dk_onepole_g(fm_clampf(2400.0f * fm_exp2f(c->color - .5f * c->distance), 700.0f, 6000.0f));
    const float wet = .45f + .35f * c->distance;
    for (uint32_t j = 0; j < n; j++, la += lda) {
        float yl = 0.0f, yr = 0.0f;
        for (int k = 0; k < DK_BELLS; k++) {
            dk_bell_t *b = &s->b[k];
            if (b->env < 1e-4f) continue;
            b->mph += mdt[k];
            if (b->mph >= 1.0f) b->mph -= 1.0f;
            b->cph += cdt[k];
            if (b->cph >= 1.0f) b->cph -= 1.0f;
            const float y = b->env * fm_sin_turns(b->cph + depth * b->idx * .16f * fm_sin_turns(b->mph));
            b->env *= decay;
            b->idx *= idecay;
            yl += gl[k] * y;
            yr += gr[k] * y;
        }
        s->hum += hdt;
        if (s->hum >= 1.0f) s->hum -= 1.0f;
        const float bed = .3f * fm_sin_turns(s->hum + .2f * fm_sin_turns(dk_wrap(s->hum * 2.76f)));
        float out[2];
        for (int side = 0; side < 2; side++) {
            const float x = la * (side ? yr : yl);
            float t = dk_tap(s->tank[side], DK_BELL_TANK - 1u, s->w, LEN[side]);
            for (int a = 0; a < 3; a++) {
                const float g = .55f, v = t - g * s->ap[side][a], o = s->ap[side][a] + g * v;
                s->ap[side][a] = v;
                t = o;
            }
            s->damp[side] += damp * (t - s->damp[side]);
            s->tank[side][s->w & (DK_BELL_TANK - 1u)] = dk_q16(.6f * x + .6f * s->damp[side]);
            out[side] = .45f * x + wet * s->damp[side] + la * bed;
        }
        s->w++;
        l[j] = out[0];
        r[j] = out[1];
    }
}

/* ---- 60 Shortwave: heterodynes drifting onto scale notes, fades, carrier, static ---- */
typedef struct {
    uint32_t rng; int init;
    float ph[3], off[3], fade[3], target[3], hold[3], cph, burst, level, pad[DK_VOICES], padph[DK_VOICES];
    dk_svf_t band[2], stat;
    dk_lp1_t hp[2];
    dk_ou_t qsb[3];
} dk_shortwave_t;
DK_FITS(dk_shortwave_t);

static void dk_shortwave(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_shortwave_t *s = DK_STATE(dk_shortwave_t);
    if (!s->init) {
        s->init = 1;
        s->rng = c->seed | 1u;
        for (int k = 0; k < 3; k++) { s->off[k] = 2.0f * dk_rand(&s->rng); s->hold[k] = dk_unit(&s->rng) * 6.0f; }
    }
    float notes[DK_VOICES];
    const unsigned m = dk_notes(c, notes, 0);
    float la, lda;
    dk_ramp(&s->level, dk_level(c), n, &la, &lda);
    const float dts = (float)n * DK_INV_FS;
    float wdt[3], wg[3];
    for (int k = 0; k < 3; k++) {
        /* Tuning the dial: the heterodyne slides onto a chord note, holds, then drifts off. */
        s->hold[k] -= dts;
        if (s->hold[k] <= 0.0f && m) {
            s->hold[k] = 4.0f + 8.0f * dk_unit(&s->rng) * (1.0f - .6f * c->activity);
            s->target[k] = dk_octave_into(notes[dk_hash(s->rng++) % m], 500.0f);
            s->off[k] = (dk_unit(&s->rng) < .5f ? -1.0f : 1.0f) * (.4f + 1.4f * dk_unit(&s->rng));
        }
        s->off[k] *= fm_expf(-dts / (.8f + 1.5f * (1.0f - c->tension)));
        const float wander = .03f * c->drift * dk_ou_step(&s->qsb[k], &s->rng, dts, 3.0f, 1.0f);
        wdt[k] = dk_dt((s->target[k] > 1.0f ? s->target[k] : 500.0f) * fm_exp2f(s->off[k] + wander));
        /* AM fades (QSB): signals sink into the noise and rise again. */
        const float q = .5f + .5f * s->qsb[k].x;
        wg[k] = fm_clampf(q, 0.0f, 1.0f) * (s->target[k] > 1.0f ? 1.0f : 0.0f);
    }
    const float cdt = dk_dt(dk_octave_into(m ? notes[0] : c->root_hz, 45.0f));
    dk_svfc_t band, stat;
    dk_svf_coef(&band, fm_clampf(1100.0f * fm_exp2f(.8f * c->color), 400.0f, 3500.0f), .7f);
    dk_svf_coef(&stat, 2600.0f, 1.2f);
    const float hg = dk_onepole_g(220.0f), burst_p = .00004f + .0004f * c->grit;
    for (uint32_t j = 0; j < n; j++, la += lda) {
        float w = 0.0f, wr = 0.0f;
        for (int k = 0; k < 3; k++) {
            s->ph[k] += wdt[k];
            if (s->ph[k] >= 1.0f) s->ph[k] -= 1.0f;
            const float y = wg[k] * fm_sin_turns(s->ph[k]);
            w += (k == 1 ? .4f : 1.0f) * y;
            wr += (k == 0 ? .4f : 1.0f) * y;
        }
        s->cph += cdt;
        if (s->cph >= 1.0f) s->cph -= 1.0f;
        const float carrier = dk_pulse(s->cph, cdt, .08f) * (.08f + .15f * c->grit);
        if (dk_unit(&s->rng) < burst_p) s->burst = 1.0f;
        s->burst *= .9994f;
        float sb;
        dk_svf(&stat, &s->stat, dk_rand(&s->rng), &sb, 0);
        const float hiss = (.05f + .55f * s->burst) * sb;
        float bl, br;
        dk_svf(&band, &s->band[0], .45f * w + carrier + hiss, &bl, 0);
        dk_svf(&band, &s->band[1], .45f * wr + carrier + hiss * .8f, &br, 0);
        /* A small receiver: no lows, no highs. */
        const float yl = bl - dk_lp1(&s->hp[0], hg, bl), yr = br - dk_lp1(&s->hp[1], hg, br);
        l[j] = la * 1.4f * yl;
        r[j] = la * 1.4f * yr;
    }
    /* The bed under the radio: soft sines on the chord, so the scene's harmony stays. */
    for (unsigned i = 0; i < c->n && i < DK_VOICES; i++) {
        float a, da;
        if (!dk_ramp(&s->pad[i], c->v[i].amp, n, &a, &da)) continue;
        const float pdt = dk_dt(c->v[i].hz);
        float gl, gr;
        dk_pan(c->v[i].pan, &gl, &gr);
        for (uint32_t j = 0; j < n; j++, a += da) {
            s->padph[i] += pdt;
            if (s->padph[i] >= 1.0f) s->padph[i] -= 1.0f;
            const float y = .18f * a * fm_sin_turns(s->padph[i]);
            l[j] += gl * y;
            r[j] += gr * y;
        }
    }
}

/* ---- 61 Risset Descent: octave-spaced partials falling forever through a fixed window ---- */
#define DK_SHEP 3
#define DK_SHEP_PARTS 6
typedef struct {
    uint32_t rng; int init;
    float pos[DK_SHEP], goal[DK_SHEP], ph[DK_SHEP][DK_SHEP_PARTS], level, step;
} dk_risset_t;
DK_FITS(dk_risset_t);

static inline float dk_frac(float x) { return x - fm_floorf(x); }

static void dk_risset(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_risset_t *s = DK_STATE(dk_risset_t);
    float notes[DK_VOICES];
    const unsigned m = dk_notes(c, notes, 0);
    const float ref = 27.5f;                            /* positions are log2(f / ref) mod 1 */
    if (!s->init) {
        s->init = 1;
        s->rng = c->seed | 1u;
        for (int v = 0; v < DK_SHEP; v++) {
            s->pos[v] = m ? dk_frac(fm_log2f(notes[v % (int)m] / ref)) : (float)v / 3.0f;
            s->goal[v] = s->pos[v];
            for (int k = 0; k < DK_SHEP_PARTS; k++) s->ph[v][k] = dk_unit(&s->rng);
        }
    }
    float la, lda;
    dk_ramp(&s->level, dk_level(c), n, &la, &lda);
    const float dts = (float)n * DK_INV_FS;
    /* Low Tension: the fall steps down through the chord's own pitch classes (always in key).
     * High Tension: the raw, continuous Risset glissando. */
    const float octave_s = 70.0f - 45.0f * c->activity;
    s->step -= dts;
    for (int v = 0; v < DK_SHEP; v++) {
        if (c->tension > .6f || !m) {
            s->pos[v] = dk_frac(s->pos[v] - dts / octave_s);
            s->goal[v] = s->pos[v];
            continue;
        }
        if (s->step <= 0.0f) {
            /* Next chord pitch class below the current goal (wrapping round). */
            float best = 2.0f;
            for (unsigned k = 0; k < m; k++) {
                const float pc = dk_frac(fm_log2f(notes[k] / ref));
                const float below = dk_frac(s->goal[v] - pc);
                if (below > .02f && below < best) best = below;
            }
            if (best < 2.0f) s->goal[v] = dk_frac(s->goal[v] - best);
        }
        float gap = dk_frac(s->pos[v] - s->goal[v]);       /* how far still to fall */
        if (gap > .98f) gap = 0.0f;
        s->pos[v] = dk_frac(s->pos[v] - fm_minf(gap, dts * (.35f + .6f * c->activity)));
    }
    if (s->step <= 0.0f) s->step = (octave_s / 8.0f) * (1.0f + .3f * dk_unit(&s->rng));
    /* The window: a raised cosine over log-frequency, centred ~2 octaves over the root. */
    const float centre = fm_log2f(fm_maxf(c->root_hz, 30.0f) * 2.0f * fm_exp2f(.7f * c->color) / ref), width = 3.0f;
    static const float PAN[DK_SHEP] = {-.5f, .1f, .55f};
    for (int v = 0; v < DK_SHEP; v++) {
        float dt[DK_SHEP_PARTS], g[DK_SHEP_PARTS];
        for (int k = 0; k < DK_SHEP_PARTS; k++) {
            const float oct = s->pos[v] + (float)k;      /* octaves above ref */
            const float x = (oct - centre) / width;
            g[k] = fm_fabsf(x) < 1.0f ? .5f + .5f * fm_cosf(FM_PI * x) : 0.0f;
            dt[k] = dk_dt(ref * fm_exp2f(oct));
        }
        float gl, gr;
        dk_pan(PAN[v], &gl, &gr);
        float a = la;
        for (uint32_t j = 0; j < n; j++, a += lda) {
            float y = 0.0f;
            for (int k = 0; k < DK_SHEP_PARTS; k++) {
                if (g[k] <= 0.0f) continue;
                s->ph[v][k] += dt[k];
                if (s->ph[v][k] >= 1.0f) s->ph[v][k] -= 1.0f;
                y += g[k] * (fm_sin_turns(s->ph[v][k]) + .12f * dk_tri(s->ph[v][k]));
            }
            y *= .3f * a;
            l[j] += gl * y;
            r[j] += gr * y;
        }
    }
}

/* ---- 62 Disintegration: the bed on a short 8-bit tape loop that falls apart ---- */
#define DK_TAPE_LEN 2240u                        /* 0.61 s at 3.675 kHz */
#define DK_TAPE_DIV 6u
typedef struct {
    uint32_t rng; int init;
    int8_t tape[DK_TAPE_LEN];
    uint32_t sub;
    float head, wow, amp[DK_VOICES], ph[DK_VOICES], acc, rot, age, prev[2];
    dk_lp1_t in, out[2], loss, side;
    dk_ou_t flutter;
} dk_tape_t;
DK_FITS(dk_tape_t);

static inline float dk_tape_read(const int8_t *t, float pos)
{
    while (pos < 0.0f) pos += (float)DK_TAPE_LEN;
    while (pos >= (float)DK_TAPE_LEN) pos -= (float)DK_TAPE_LEN;
    const uint32_t i = (uint32_t)pos;
    const float f = pos - (float)i, a = t[i], b = t[(i + 1u) % DK_TAPE_LEN];
    return (a + f * (b - a)) * (1.0f / 100.0f);
}

static void dk_tape(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_tape_t *s = DK_STATE(dk_tape_t);
    if (!s->init) {
        s->init = 1;
        s->rng = c->seed | 1u;
        for (int i = 0; i < DK_VOICES; i++) s->ph[i] = dk_unit(&s->rng);
    }
    /* The bed: warm saw-triangle voices, as they would be recorded. */
    float bed[DK_HALF];
    for (uint32_t j = 0; j < n; j++) bed[j] = 0.0f;
    float bl[DK_HALF], br[DK_HALF];
    for (uint32_t j = 0; j < n; j++) bl[j] = br[j] = 0.0f;
    for (unsigned i = 0; i < c->n && i < DK_VOICES; i++) {
        float a, da;
        if (!dk_ramp(&s->amp[i], c->v[i].amp, n, &a, &da)) continue;
        const float dt = dk_dt(c->v[i].hz);
        float gl, gr;
        dk_pan(c->v[i].pan, &gl, &gr);
        for (uint32_t j = 0; j < n; j++, a += da) {
            s->ph[i] += dt;
            if (s->ph[i] >= 1.0f) s->ph[i] -= 1.0f;
            const float y = a * (.6f * dk_tri(s->ph[i]) + .3f * dk_saw(s->ph[i], dt));
            bed[j] += y;
            bl[j] += gl * y;
            br[j] += gr * y;
        }
    }
    const float dts = (float)n * DK_INV_FS;
    s->rot += dts * (.11f + .2f * c->drift);
    if (s->rot >= 1.0f) s->rot -= 1.0f;
    s->age = fm_minf(s->age + dts / 240.0f, 1.0f);     /* the loop wears over minutes */
    const float fresh = .12f + .35f * (1.0f - c->tension), keep = .93f - .05f * c->grit;
    const float wow = .006f * (1.0f + 3.0f * c->drift) * fm_sin_turns(s->rot) +
                      .0015f * dk_ou_step(&s->flutter, &s->rng, dts, .4f, 1.0f);
    const float shed = (.0006f + .004f * c->grit) * (.3f + .7f * s->age);
    const float ig = dk_onepole_g(1500.0f), lg = dk_onepole_g(1700.0f - 900.0f * s->age);
    const float og = dk_onepole_g(1800.0f);
    for (uint32_t j = 0; j < n; j++) {
        const float x = dk_lp1(&s->in, ig, bed[j]);
        s->acc += x;
        if (++s->sub >= DK_TAPE_DIV) {
            /* Write one tape sample: fresh bed over the worn loop, through loss and 8 bits. */
            s->sub = 0;
            const uint32_t at = (uint32_t)s->head % DK_TAPE_LEN;
            float old = dk_lp1(&s->loss, lg, dk_tape_read(s->tape, (float)at));
            if (dk_unit(&s->rng) < shed) old = 0.0f;                 /* oxide sheds: a dropout */
            const float v = dk_sat(keep * old + fresh * s->acc * (1.0f / (float)DK_TAPE_DIV) * 1.6f);
            s->tape[at] = (int8_t)fm_clampf(v * 100.0f + .5f * dk_rand(&s->rng), -127.0f, 127.0f);
            s->acc = 0.0f;
            s->head += 1.0f;
            if (s->head >= (float)DK_TAPE_LEN) s->head -= (float)DK_TAPE_LEN;
        }
        /* Two play heads (a half loop apart) with their own wow: the stereo image. */
        const float pos = s->head + (float)s->sub / (float)DK_TAPE_DIV;
        const float sg = dk_onepole_g(150.0f);
        const float p0 = pos - 3.0f - 40.0f * wow * (float)DK_TAPE_LEN * .02f;
        const float p1 = pos - (float)DK_TAPE_LEN * .5f + 30.0f * wow * (float)DK_TAPE_LEN * .02f;
        const float y0 = dk_lp1(&s->out[0], og, dk_tape_read(s->tape, p0 - 1.0f));
        const float y1 = dk_lp1(&s->out[1], og, dk_tape_read(s->tape, p1 - 1.0f));
        /* The heads differ only above ~150 Hz: the bass stays one. */
        const float m = .5f * (y0 + y1), d0 = .5f * (y0 - y1), d = d0 - dk_lp1(&s->side, sg, d0);
        l[j] = 1.1f * (m + d) + .3f * bl[j];
        r[j] = 1.1f * (m - d) + .3f * br[j];
    }
}

/* ---- 63 Grain Cathedral: Hann grains from a frozen bed, pitched to chord tones ---- */
#define DK_GRAIN_LEN 1024u
#define DK_GRAINS 6
typedef struct { float pos, rate, age, len, gl, gr; } dk_grain_t;
typedef struct {
    uint32_t rng; int init;
    int16_t buf[DK_GRAIN_LEN];
    uint32_t w;
    dk_grain_t g[DK_GRAINS];
    float amp[DK_VOICES], ph[DK_VOICES], freeze, spawn, ap[2][4], level;
    dk_lp1_t tone[2], thump[2];
} dk_grains_t;
DK_FITS(dk_grains_t);

static void dk_grains(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_grains_t *s = DK_STATE(dk_grains_t);
    if (!s->init) {
        s->init = 1;
        s->rng = c->seed | 1u;
        for (int i = 0; i < DK_VOICES; i++) s->ph[i] = dk_unit(&s->rng);
    }
    float notes[DK_VOICES];
    const unsigned m = dk_notes(c, notes, 0);
    float la, lda;
    dk_ramp(&s->level, dk_level(c), n, &la, &lda);
    /* The buffer records the bed for a moment, then freezes for 8..20 s. */
    s->freeze -= (float)n * DK_INV_FS;
    const int recording = s->freeze <= 0.0f;
    if (s->freeze <= -(float)DK_GRAIN_LEN * DK_INV_FS) s->freeze = 8.0f + 12.0f * (1.0f - c->activity) * dk_unit(&s->rng);
    if (recording) {
        for (unsigned i = 0; i < c->n && i < DK_VOICES; i++) {
            float a, da;
            dk_ramp(&s->amp[i], c->v[i].amp, n, &a, &da);
        }
        for (uint32_t j = 0; j < n; j++) {
            float x = 0.0f;
            for (unsigned i = 0; i < c->n && i < DK_VOICES; i++) {
                if (s->amp[i] < 1e-5f) continue;
                const float dt = dk_dt(c->v[i].hz);
                s->ph[i] += dt;
                if (s->ph[i] >= 1.0f) s->ph[i] -= 1.0f;
                x += s->amp[i] * (.7f * dk_saw(s->ph[i], dt) + .5f * fm_sin_turns(s->ph[i]));
            }
            s->buf[s->w++ & (DK_GRAIN_LEN - 1u)] = dk_q16(.7f * x);
        }
    }
    /* Spawn grains: a new one every 25..90 ms, rate = a chord interval from the lowest note. */
    const float density = .025f + .065f * (1.0f - c->activity);
    s->spawn -= (float)n * DK_INV_FS;
    while (s->spawn <= 0.0f) {
        s->spawn += density * (.6f + .8f * dk_unit(&s->rng));
        unsigned k = 0;
        for (unsigned q = 1; q < DK_GRAINS; q++) if (s->g[q].age >= s->g[q].len) { k = q; break; }
        dk_grain_t *g = &s->g[k];
        if (g->age < g->len && k == 0) continue;
        static const float OCT[4] = {1.0f, 2.0f, .5f, 1.0f};
        float rate = OCT[dk_hash(s->rng++) & 3u];
        if (m > 1 && c->tension > .3f) rate *= notes[dk_hash(s->rng++) % m] / notes[0];
        while (rate > 2.5f) rate *= .5f;
        g->rate = rate * (1.0f + .004f * dk_rand(&s->rng) * (1.0f + 3.0f * c->drift));
        /* A grain's whole read (length x rate) must stay inside the frozen snippet. */
        g->len = fm_minf(DK_FS * (.018f + .03f * dk_unit(&s->rng)), ((float)DK_GRAIN_LEN - 16.0f) / g->rate);
        g->pos = 4.0f + dk_unit(&s->rng) * ((float)DK_GRAIN_LEN - 12.0f - g->len * g->rate);
        g->age = 0.0f;
        dk_pan(.9f * dk_rand(&s->rng), &g->gl, &g->gr);
    }
    const float tg = dk_onepole_g(fm_clampf(3000.0f * fm_exp2f(c->color - .5f * c->distance), 800.0f, 8000.0f));
    const uint32_t base = s->w;
    const float hg = dk_onepole_g(40.0f);       /* grains carry their snippet's local mean: lift it out */
    for (uint32_t j = 0; j < n; j++, la += lda) {
        float yl = 0.0f, yr = 0.0f;
        for (int k = 0; k < DK_GRAINS; k++) {
            dk_grain_t *g = &s->g[k];
            if (g->age >= g->len) continue;
            const float x = g->age / g->len, win = .5f - .5f * fm_cosf(FM_TWO_PI * x);
            const float d = fm_clampf((float)DK_GRAIN_LEN - 4.0f - (g->pos + g->age * g->rate), 2.0f, (float)DK_GRAIN_LEN - 4.0f);
            const float y = win * dk_tap(s->buf, DK_GRAIN_LEN - 1u, base, d);
            g->age += 1.0f;
            yl += g->gl * y;
            yr += g->gr * y;
        }
        /* Diffusion: four allpasses per side smear the shards into a hall. */
        float out[2] = {yl - dk_lp1(&s->thump[0], hg, yl), yr - dk_lp1(&s->thump[1], hg, yr)};
        for (int side = 0; side < 2; side++) {
            float t = out[side];
            for (int a = 0; a < 4; a++) {
                const float gco = .5f + .08f * (float)a, v = t - gco * s->ap[side][a], o = s->ap[side][a] + gco * v;
                s->ap[side][a] = v;
                t = o;
            }
            out[side] = dk_lp1(&s->tone[side], tg, .5f * out[side] + .7f * t);
        }
        l[j] = la * 4.0f * out[0];
        r[j] = la * 4.0f * out[1];
    }
}

/* ---- 64 Seismic: a 30..45 Hz pedal with harmonic support, pressure swells, impacts ---- */
typedef struct {
    uint32_t rng; int init;
    float ph, level, press, impact, iph, ihz, clock, amp[DK_VOICES], vph[DK_VOICES];
    dk_lp1_t rumble[2], thud;
    dk_ou_t ou, plate;
} dk_seismic_t;
DK_FITS(dk_seismic_t);

static void dk_seismic(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    dk_seismic_t *s = DK_STATE(dk_seismic_t);
    if (!s->init) { s->init = 1; s->rng = c->seed | 1u; s->clock = 5.0f; s->press = dk_unit(&s->rng); }
    const int lo = dk_lowest(c);
    float f = dk_octave_into(lo >= 0 ? c->v[lo].hz : c->root_hz, 30.0f);
    if (f > 45.0f) f *= .75f;                            /* stay in the 30..45 Hz pressure band */
    f *= dk_wander(&s->ou, &s->rng, .2f * c->drift, n);
    float la, lda;
    dk_ramp(&s->level, dk_level(c), n, &la, &lda);
    const float dts = (float)n * DK_INV_FS;
    /* Tectonic pressure: swells over 15..40 s that also enrich the harmonics. */
    s->press += dts / (40.0f - 25.0f * c->activity);
    if (s->press >= 1.0f) s->press -= 1.0f;
    const float plate = dk_ou_step(&s->plate, &s->rng, dts, 9.0f, .3f);
    const float p = fm_clampf(.5f - .5f * fm_cosf(FM_TWO_PI * s->press) + plate, 0.0f, 1.2f);
    /* Distant impacts every 8..30 s. */
    s->clock -= dts;
    if (s->clock <= 0.0f && la > 1e-4f) {
        s->clock = 8.0f + 22.0f * dk_unit(&s->rng) * (1.0f - .5f * c->activity);
        s->impact = .6f + .4f * dk_unit(&s->rng);
        s->ihz = 42.0f + 10.0f * dk_unit(&s->rng);
        s->iph = 0.0f;
    }
    const float dt = dk_dt(f), harm = .25f + .55f * (.5f + .5f * c->color);
    const float rg = dk_onepole_g(70.0f), tg = dk_onepole_g(200.0f), idec = fm_expf(-1.0f / (DK_FS * .6f));
    for (uint32_t j = 0; j < n; j++, la += lda) {
        s->ph += dt;
        if (s->ph >= 1.0f) s->ph -= 1.0f;
        const float q = s->ph;
        /* The fundamental plus 2..5: small speakers hear the missing fundamental. */
        const float h = (.8f + .2f * p) * fm_sin_turns(q) + harm * (.55f + .35f * p) * fm_sin_turns(dk_wrap(2.0f * q)) +
                        harm * (.35f + .3f * p) * fm_sin_turns(dk_wrap(3.0f * q)) + harm * .22f * p * fm_sin_turns(dk_wrap(4.0f * q)) +
                        harm * .14f * p * fm_sin_turns(dk_wrap(5.0f * q));
        const float pedal = dk_sat(1.2f * h) * (.6f + .4f * p);
        float thud = 0.0f;
        if (s->impact > 1e-4f) {
            s->iph += dk_dt(s->ihz * (.6f + .4f * s->impact));
            if (s->iph >= 1.0f) s->iph -= 1.0f;
            thud = s->impact * (fm_sin_turns(s->iph) + .5f * dk_lp1(&s->thud, tg, dk_rand(&s->rng)));
            s->impact *= idec;
        }
        const float n0 = dk_rand(&s->rng), n1 = dk_rand(&s->rng);
        const float rum = (.1f + .25f * c->grit) * (.4f + .6f * p);
        l[j] = la * (.75f * pedal + .7f * thud + rum * 3.0f * dk_lp1(&s->rumble[0], rg, n0));
        r[j] = la * (.75f * pedal + .7f * thud + rum * 3.0f * dk_lp1(&s->rumble[1], rg, n1));
    }
    /* The chord far above, as soft sines: the pressure has a key. */
    for (unsigned i = 0; i < c->n && i < DK_VOICES; i++) {
        float a, da;
        if (!dk_ramp(&s->amp[i], c->v[i].amp, n, &a, &da)) continue;
        const float vdt = dk_dt(c->v[i].hz);
        float gl, gr;
        dk_pan(c->v[i].pan, &gl, &gr);
        for (uint32_t j = 0; j < n; j++, a += da) {
            s->vph[i] += vdt;
            if (s->vph[i] >= 1.0f) s->vph[i] -= 1.0f;
            const float y = .14f * a * fm_sin_turns(s->vph[i]);
            l[j] += gl * y;
            r[j] += gr * y;
        }
    }
}

#define DK_INDUSTRIAL_ENGINES \
    {dk_transformer, 0.650f, .8f, .8f, .3f}, {dk_vent, 1.630f, 1.0f, .7f, .2f}, {dk_bells, 0.788f, 1.0f, 1.2f, .4f}, \
    {dk_shortwave, 0.445f, .9f, 1.2f, .5f}, {dk_risset, 0.546f, 1.1f, 1.0f, .4f}, {dk_tape, 1.922f, .9f, .8f, .4f}, \
    {dk_grains, 1.018f, 1.2f, 1.0f, .5f}, {dk_seismic, 3.078f, .7f, .6f, 0.0f},
#endif
