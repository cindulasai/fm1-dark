/* SPDX-License-Identifier: GPL-3.0-only */
/* (1.1) The Journey's curve (dark_journey.h): a movement's stages in order, continuous, bounded, terraced; every
 * movement a different shape; deterministic; the cues once each; the lags exact. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#define EN_HOST 1
#include "fastmath.h"
#include "dark_journey.h"

static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

#define STEP 0.25f
#define HIST 4096                                 /* (seconds of history at STEP, for the lags) */
static float hist[HIST * 4];

int main(void)
{
    dark_journey_t j, k;
    float last = 0.0f, lo[2] = {1e9f, 1e9f}, hi[2] = {0.0f, 0.0f}, pk_seen[12];
    int m, seen[12][DJ_NSTAGE], cue_dev[12], cue_sum[12], order_ok = 1, cont_ok = 1, bound_ok = 1, unfold_mono = 1;
    long steps = 0;
    memset(seen, 0, sizeof seen), memset(cue_dev, 0, sizeof cue_dev), memset(cue_sum, 0, sizeof cue_sum);
    for (m = 0; m < 12; m++) pk_seen[m] = -2.0f;

    dj_start(&j, 0x1234u, 0.4f);
    CHECK(dj_stage(&j) == DJ_EMERGE && fabsf(dj_at(&j, 0.0f) + 1.0f) < 1e-4f, "a journey opens in Emergence at -1 (%f)",
          (double)dj_at(&j, 0.0f));
    last = dj_at(&j, 0.0f);
    {   /* lengths at Evolve 40 */
        int prev_stage = DJ_EMERGE;
        float prev_i = last;
        while (j.n < 10) {
            const int n0 = j.n;
            dj_advance(&j, STEP, 0.4f);
            steps++;
            const float x = dj_at(&j, 0.0f);
            const int s = dj_stage(&j);
            if (j.n != n0) {                      /* a new movement */
                CHECK(prev_stage == DJ_REST, "movement %d ended in stage %d, not Rest", n0, prev_stage);
                prev_stage = DJ_EMERGE;
            }
            if (j.n < 12) {
                seen[j.n][s]++;
                if (x > pk_seen[j.n]) pk_seen[j.n] = x;
                if (j.cue == DJ_DEVELOP) cue_dev[j.n]++;
                if (j.cue == DJ_SUMMIT) cue_sum[j.n]++;
            }
            if (s < prev_stage || s > prev_stage + 1) order_ok = 0;
            if (fabsf(x - prev_i) > 0.01f) cont_ok = 0;
            if (x < -1.0001f || x > 1.0001f) bound_ok = 0;
            if (s == DJ_UNFOLD && prev_stage == DJ_UNFOLD && x < prev_i - 1e-6f) unfold_mono = 0;
            hist[steps % (HIST * 4)] = x;
            prev_stage = s, prev_i = x;
        }
    }
    CHECK(order_ok, "the stages run Emergence, Unfolding, Development, Summit, Dissolution, Rest, in order");
    CHECK(cont_ok, "the curve moves less than 0.01 in a quarter second, movement boundaries too");
    CHECK(bound_ok, "the curve stays in -1..1");
    CHECK(unfold_mono, "Unfolding only rises (terraces: rises and holds)");
    for (m = 0; m < 10; m++) {
        int s;
        for (s = 0; s < DJ_NSTAGE; s++) CHECK(seen[m][s] > 0, "movement %d visits stage %d", m, s);
        CHECK(cue_dev[m] == 1 && cue_sum[m] == 1, "movement %d cues the theme once at Development (%d) and Summit (%d)", m,
              cue_dev[m], cue_sum[m]);
        CHECK(pk_seen[m] >= 0.74f && pk_seen[m] <= 1.0001f, "movement %d peaks in 0.75..1 (%f)", m, (double)pk_seen[m]);
    }
    {   /* every movement a different shape: lengths and peaks differ */
        int a, b, same = 0;
        for (a = 0; a < 10; a++) for (b = a + 1; b < 10; b++) same += fabsf(pk_seen[a] - pk_seen[b]) < 1e-4f;
        CHECK(!same, "no two of ten movements share a peak (%d pairs do)", same);
    }
    {   /* lengths: Evolve 40 21..38 minutes, Evolve 100 13..23 */
        static const float EV[2] = {0.4f, 1.0f}, LO[2] = {21.0f * 60, 13.0f * 60}, HI[2] = {38.0f * 60, 23.0f * 60};
        int e, distinct = 1;
        for (e = 0; e < 2; e++) {
            float was = -1.0f;
            dj_start(&k, 99u, EV[e]);
            for (m = 0; m < 24; m++) {
                const int n0 = k.n;
                if (k.len < lo[e]) lo[e] = k.len;
                if (k.len > hi[e]) hi[e] = k.len;
                if (fabsf(k.len - was) < 1.0f) distinct = 0;
                was = k.len;
                while (k.n == n0) dj_advance(&k, 5.0f, EV[e]);
            }
            CHECK(lo[e] >= LO[e] && hi[e] <= HI[e], "Evolve %.1f: movements %0.f..%0.f min (want %0.f..%0.f)", (double)EV[e],
                  (double)(lo[e] / 60), (double)(hi[e] / 60), (double)(LO[e] / 60), (double)(HI[e] / 60));
            CHECK(hi[e] - lo[e] > 0.3f * (HI[e] - LO[e]), "Evolve %.1f: the lengths spread (%0.f..%0.f min)", (double)EV[e],
                  (double)(lo[e] / 60), (double)(hi[e] / 60));
        }
        CHECK(distinct, "no movement as long as the one before");
    }
    {   /* deterministic: the same seed, the same journey; another seed, another */
        int same = 1, differ = 0;
        dj_start(&j, 7u, 0.4f), dj_start(&k, 7u, 0.4f);
        for (m = 0; m < 20000; m++) {
            dj_advance(&j, 1.0f, 0.4f), dj_advance(&k, 1.0f, 0.4f);
            if (dj_at(&j, 0.0f) != dj_at(&k, 0.0f)) same = 0;
        }
        dj_start(&k, 8u, 0.4f);
        dj_start(&j, 7u, 0.4f);
        for (m = 0; m < 20000; m++) {
            dj_advance(&j, 1.0f, 0.4f), dj_advance(&k, 1.0f, 0.4f);
            if (fabsf(dj_at(&j, 0.0f) - dj_at(&k, 0.0f)) > 0.05f) differ = 1;
        }
        CHECK(same, "the same seed gives the same journey");
        CHECK(differ, "another seed gives another journey");
    }
    {   /* the lags: dj_at(lag) is the curve lag seconds before (inside a movement and across its start) */
        int ok = 1;
        long t;
        dj_start(&j, 3u, 0.4f);
        for (t = 0; t < 4 * 3600 * 4; t++) {
            dj_advance(&j, STEP, 0.4f);
            hist[t % (HIST * 4)] = dj_at(&j, 0.0f);
            if (t > 71 * 4 + 8) {
                static const float L[4] = {13.0f, 29.0f, 47.0f, 71.0f};
                int q;
                for (q = 0; q < 4; q++) {
                    const float want = hist[(t - (long)(L[q] * 4)) % (HIST * 4)];
                    if (fabsf(dj_at(&j, L[q]) - want) > 0.02f) ok = 0;
                }
            }
        }
        CHECK(ok, "a layer lagging by L seconds hears the curve as it was L seconds before");
    }
    {   /* terraces: Unfolding holds still (a plateau) four times */
        int plateaus = 0, flat = 0;
        float was;
        dj_start(&j, 5u, 0.4f);
        while (dj_stage(&j) != DJ_UNFOLD) dj_advance(&j, 1.0f, 0.4f);
        was = dj_at(&j, 0.0f);
        while (dj_stage(&j) == DJ_UNFOLD) {
            dj_advance(&j, 1.0f, 0.4f);
            const float x = dj_at(&j, 0.0f);
            if (fabsf(x - was) < 1e-5f) {
                if (++flat == 30) plateaus++;     /* (held half a minute: a terrace) */
            } else {
                flat = 0;
            }
            was = x;
        }
        CHECK(plateaus == 4, "Unfolding opens in four terraces (%d plateaus)", plateaus);
    }
    {   /* Evolve 0: no journey (the curve 0 for ever) */
        int zero = 1;
        dj_start(&j, 11u, 0.0f);
        for (m = 0; m < 5000; m++) {
            dj_advance(&j, 1.0f, 0.0f);
            if (dj_depth(0.0f) * dj_at(&j, 0.0f) != 0.0f) zero = 0;
        }
        CHECK(zero && dj_depth(0.4f) == 1.0f && dj_depth(0.2f) > 0.49f && dj_depth(0.2f) < 0.51f,
              "Evolve 0 moves nothing; Evolve 40 the whole journey; 20 half");
    }
    CHECK(sizeof(dark_journey_t) <= 48, "the state fits the pool's spare (%u B)", (unsigned)sizeof(dark_journey_t));
    printf(fails ? "dark_journey_test: %d failed\n" : "dark_journey_test: all passed%.0d\n", fails);
    return fails != 0;
}
