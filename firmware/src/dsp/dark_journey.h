/* SPDX-License-Identifier: GPL-3.0-only */
/* (1.1) The Journey: the music's long form, in movements of 13..38 minutes (docs/superpowers/specs/
 * 2026-12-16-dark-journey-design.md). As a Carnatic alapana opens the raga a note at a time, climbs to its climax and
 * comes home to Sa, and a dhrupad alap grows from the drone to the jhala: here a movement emerges from the dark, opens
 * in four terraces (brightness, activity, nearness: a frontier held, then the next), develops, reaches its Summit,
 * dissolves, and rests on the home chord before the next begins. One curve I, -1 (dark, sparse, far) .. 1 (the
 * Summit), continuous; amb.c reads it per layer, each with its own lag (Eno's loops of unequal length: the layers
 * never move together). Every movement a different shape (its stages' lengths and its peak by its own dice). Pure:
 * no engine state; deterministic from the seed. */
#ifndef FM1_DARK_JOURNEY_H
#define FM1_DARK_JOURNEY_H
#include <stdint.h>

enum { DJ_EMERGE, DJ_UNFOLD, DJ_DEVELOP, DJ_SUMMIT, DJ_DISSOLVE, DJ_REST, DJ_NSTAGE };
#define DJ_TERRACES 4
#define DJ_REST_MIN 160.0f                       /* s: Rest at -1 for longer than the longest lag (71 s) */
#define DJ_PEAK_LO 0.75f

typedef struct {
    uint32_t rng;
    uint16_t n;                                  /* movements finished */
    uint8_t stage;                               /* DJ_* now */
    uint8_t cue;                                 /* DJ_DEVELOP or DJ_SUMMIT on the step that enters it, else 0 */
    float t, len, peak;                          /* seconds into the movement, its length, its Summit's height */
    float e[DJ_NSTAGE];                          /* each stage's end (s) */
} dark_journey_t;

static inline float dj_ease(float x) { return x <= 0.0f ? 0.0f : x >= 1.0f ? 1.0f : x * x * (3.0f - 2.0f * x); }
static inline float dj_depth(float evolve) { const float d = 2.5f * evolve; return d <= 0.0f ? 0.0f : d >= 1.0f ? 1.0f : d; }
static inline float dj_u(dark_journey_t *j)
{
    j->rng ^= j->rng << 13, j->rng ^= j->rng >> 17, j->rng ^= j->rng << 5;
    return (float)(j->rng >> 8) * (1.0f / 16777216.0f);
}

static inline void dj_plan(dark_journey_t *j, float evolve)   /* the next movement's shape */
{
    static const float BASE[DJ_NSTAGE] = {0.10f, 0.38f, 0.22f, 0.13f, 0.12f, 0.05f};
    float f[DJ_NSTAGE], sum = 0.0f, rest, at = 0.0f;
    const float ev = evolve < 0.0f ? 0.0f : evolve > 1.0f ? 1.0f : evolve;
    int s;
    j->len = (1200.0f + 900.0f * dj_u(j)) * (1.33f - 0.675f * ev);   /* 20..35 min x 1.06 (Evolve 40) .. 0.655 (100) */
    j->peak = DJ_PEAK_LO + (1.0f - DJ_PEAK_LO) * dj_u(j);
    for (s = 0; s < DJ_NSTAGE; s++) sum += f[s] = BASE[s] * (0.8f + 0.4f * dj_u(j));
    rest = f[DJ_REST] / sum;
    if (rest * j->len < DJ_REST_MIN) rest = DJ_REST_MIN / j->len;
    sum -= f[DJ_REST];
    for (s = 0; s < DJ_NSTAGE; s++) {
        at += s == DJ_REST ? rest : f[s] / sum * (1.0f - rest);
        j->e[s] = at * j->len;
    }
    j->e[DJ_REST] = j->len;
    j->t = 0.0f;
    j->stage = DJ_EMERGE;
}

static inline void dj_start(dark_journey_t *j, uint32_t seed, float evolve)
{
    j->rng = (seed * 2654435761u) ^ 0x6A09E667u;
    if (!j->rng) j->rng = 1u;
    j->n = 0;
    j->cue = 0;
    dj_plan(j, evolve);
}

static inline int dj_stage(const dark_journey_t *j) { return j->stage; }

static inline float dj_curve(const dark_journey_t *j, float x)   /* I at x seconds into this movement */
{
    int s = 0;
    float a, u;
    if (x <= 0.0f) return -1.0f;
    while (s < DJ_REST && x >= j->e[s]) s++;
    a = s ? j->e[s - 1] : 0.0f;
    u = (x - a) / (j->e[s] - a);
    switch (s) {
    case DJ_EMERGE: return -1.0f + 0.25f * dj_ease(u);
    case DJ_UNFOLD: {                            /* four terraces: each rises over 45% of its span, then holds */
        const float w = u * (float)DJ_TERRACES;
        int k = (int)w;
        if (k >= DJ_TERRACES) k = DJ_TERRACES - 1;
        const float r = dj_ease((w - (float)k) * (1.0f / 0.45f)), step = 0.9f / (float)DJ_TERRACES;
        return -0.75f + step * ((float)k + r);
    }
    case DJ_DEVELOP: return 0.15f + 0.30f * dj_ease(u);
    case DJ_SUMMIT: return 0.45f + (j->peak - 0.45f) * dj_ease(u * (1.0f / 0.35f));
    case DJ_DISSOLVE: return j->peak + (-0.85f - j->peak) * dj_ease(u);
    default: return -0.85f - 0.15f * dj_ease(u * 2.0f);   /* Rest: home in its first half, then held at -1 */
    }
}

static inline float dj_at(const dark_journey_t *j, float lag) { return dj_curve(j, j->t - lag); }

static inline void dj_advance(dark_journey_t *j, float sec, float evolve)
{
    const int was = j->stage;
    j->cue = 0;
    j->t += sec;
    if (j->t >= j->len) {                        /* the movement ends: the next, from Emergence */
        const float over = j->t - j->len;
        j->n++;
        dj_plan(j, evolve);
        j->t = over;
    }
    while (j->stage < DJ_REST && j->t >= j->e[j->stage]) j->stage++;
    if (j->stage != was && (j->stage == DJ_DEVELOP || j->stage == DJ_SUMMIT)) j->cue = j->stage;
}
#endif
