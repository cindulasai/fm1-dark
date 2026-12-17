/* SPDX-License-Identifier: GPL-3.0-only */
/* (0.15.1) The master stage: each scene brought to one loudness (a measured level, gliding
 * in dB), a gentle clarity tilt (less sub-bass weight, more presence) and a stereo-linked
 * peak limiter ahead of the soft clip, so the loudest scenes stay clean. */
#ifndef FM1_DARK_MASTER_H
#define FM1_DARK_MASTER_H
#include "dark_scene_levels.h"

#define DARK_MASTER_CEILING 1.0f          /* into soft(): ~ -2.2 dBFS out, the clip only rounding */
#define DARK_MASTER_LOW_K 0.0170f         /* one-pole ~120 Hz */
#define DARK_MASTER_HIGH_K 0.4340f        /* one-pole ~4 kHz */
#define DARK_MASTER_LOW_G -0.2500f        /* low shelf: -2.5 dB */
#define DARK_MASTER_HIGH_G 0.6500f        /* presence: about +3 dB at 6 kHz */
#define DARK_MASTER_RELEASE 0.00015f      /* ~150 ms */

/* (0.15.3) Distance's low-pass corner on the whole mix: 18 kHz falling as d^4, so the scenes' usual
 * settings (0.5-0.75) stay clear (16-11 kHz) and only the top of the knob closes in (3.3 kHz at 1).
 * It was 12.8 kHz - 10.6 kHz x d: 5.5 kHz on average at the scenes' defaults, the whole mix dulled. */
static inline float dark_distance_cutoff(float d)
{
    const float d2 = d * d;
    return 18000.0f * fm_exp2f(-2.44f * d2 * d2);
}

typedef struct {
    float gain, db, goal_db, lim, lim_u, lo[2], hi[2];
    float swell;                          /* (1.1) dB on the scene's: the Journey's Summit (0: none) */
} dark_master_t;

static void dark_master_scene(dark_master_t *m, int scene, int immediate)
{
    m->goal_db = (unsigned)scene < EN_NPIECES ? DARK_SCENE_LEVEL_DB[scene] : 0.0f;
    if (immediate || m->gain == 0.0f) {
        m->db = m->goal_db;
        m->gain = fm_exp2f(m->db * .16609640474f);
        m->lim = m->lim_u = 1.0f;
    }
}

static void dark_master_block(dark_master_t *m, uint32_t n)   /* glide, tc 0.6 s */
{
    const float goal = m->goal_db + m->swell;
    if (m->db == goal) return;
    m->db += (goal - m->db) * fm_minf(1.0f, (float)n * (1.0f / (0.6f * EN_SR)));
    if (fm_fabsf(goal - m->db) < .001f) m->db = goal;
    m->gain = fm_exp2f(m->db * .16609640474f);
}

static inline void dark_master_tick(dark_master_t *m, float *l, float *r)
{
    float x[2] = {*l, *r};
    for (int c = 0; c < 2; c++) {
        m->lo[c] += DARK_MASTER_LOW_K * (x[c] - m->lo[c]);
        m->hi[c] += DARK_MASTER_HIGH_K * (x[c] - m->hi[c]);
        x[c] = m->gain * (x[c] + DARK_MASTER_LOW_G * m->lo[c] + DARK_MASTER_HIGH_G * (x[c] - m->hi[c]));
    }
    *l = x[0], *r = x[1];
}

static inline void dark_limit(float *g, float *l, float *r)
{
    const float pk = fm_maxf(fm_fabsf(*l), fm_fabsf(*r));
    const float want = pk > DARK_MASTER_CEILING ? DARK_MASTER_CEILING / pk : 1.0f;
    *g = want < *g ? want : *g + (want - *g) * DARK_MASTER_RELEASE;
    *l *= *g, *r *= *g;
}

static inline void dark_master_limit(dark_master_t *m, float *l, float *r) { dark_limit(&m->lim, l, r); }
#endif
