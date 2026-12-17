// SPDX-License-Identifier: GPL-3.0-only
// (1.1) The Journey heard through the engine: at the Summit each kind of scene (legacy, Solar, a drone engine) is
// louder (0.5..6 dB over 40 s at one ALGORITHM position: the exact arc is calibrated per kind, as a mean over
// positions, and checked by tools/journey_levels.py --check), brighter (1.2x) and, where it has sequences, denser than in Emergence; Evolve 0 and the hold move
// nothing (Density as heard is the knob's; the curve 0); Lock stops the journey's clock.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "amb.h"
#include "dark_journey.h"

void en_midi_out(uint32_t st, uint32_t d1, uint32_t d2) { (void)st; (void)d1; (void)d2; }

static int32_t buf[512];
static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void start(int scene, unsigned variant, int16_t *pp)
{
    uint16_t pl;
    int p;
    en_init();
    en_scene_patch_seed(scene, variant);
    en_piece_variant(scene, variant, pp, &pl);
    for (p = 0; p < P_NPARAMS; p++) en_set(p, pp[p]);
    en_pool(pl);
    en_regrow();
    en_play(1);
}

static void run(float secs, double *pow, double *diff)   /* render secs; the power and the first difference's */
{
    long n = (long)(secs * 44100.0f), done = 0;
    double p = 0.0, d = 0.0, last = 0.0;
    while (done < n) {
        en_render(buf, 256, 2048);
        for (int j = 0; j < 256; j++) {
            const double x = (double)buf[2 * j] + (double)buf[2 * j + 1];
            p += x * x, d += (x - last) * (x - last), last = x;
        }
        done += 256;
    }
    if (pow) *pow = p / (double)n;
    if (diff) *diff = d / (double)n;
}

static float fo_sum;                             /* the legacy layers' filter offsets (octaves), summed */
static void stage_at(int stage, float frac, double *db, double *bright, int *dens)
{
    double p, d;
    en_test_journey_seek(stage, frac);
    run(10.0f, 0, 0);                            /* (settled: the glides, the sequences' new density) */
    *dens = en_heard(P_DENSITY);
    fo_sum = en_fo[0] + en_fo[1] + en_fo[3];     /* (Drone, Sequence, Sequence 2: their wander is slow) */
    run(40.0f, &p, &d);
    *db = 10.0 * log10(p + 1e-9);
    *bright = d / (p + 1e-9);
}

int main(void)
{
    static const struct { int scene; unsigned variant; const char *kind; } S[] = {
        {0, 0, "legacy"}, {5, 0, "legacy"}, {40, 0, "Solar"}, {63, 0, "Solar"}, {12, 37, "drone engine"},
    };
    int16_t pp[P_NPARAMS];
    for (unsigned i = 0; i < sizeof S / sizeof S[0]; i++) {
        double e_db, e_br, s_db, s_br;
        int e_dn, s_dn;
        start(S[i].scene, S[i].variant, pp);
        run(1.0f, 0, 0);
        CHECK(en_journey_stage == DJ_EMERGE, "scene %d: PLAY opens the journey in Emergence (%d)", S[i].scene,
              en_journey_stage);
        run(120.0f, 0, 0);                       /* (past the scene's own Intro: its filters opening) */
        float e_fo, s_fo;
        stage_at(DJ_EMERGE, 0.1f, &e_db, &e_br, &e_dn);
        e_fo = fo_sum;
        stage_at(DJ_SUMMIT, 0.36f, &s_db, &s_br, &s_dn);
        s_fo = fo_sum;
        printf("scene %2d/%2u %-12s Emergence %6.2f dB bright %.6f dens %3d | Summit %6.2f dB bright %.6f dens %3d\n",
               S[i].scene, S[i].variant, S[i].kind, e_db, e_br, e_dn, s_db, s_br, s_dn);
        /* (the exact arc, scene by scene, is tools/journey_levels.py --check's; here 40 s of music, its events too) */
        CHECK(s_db - e_db >= 0.5 && s_db - e_db <= 6.0, "scene %d (%s): the Summit %.2f dB over Emergence (want 0.5..6)",
              S[i].scene, S[i].kind, s_db - e_db);
        if (S[i].scene < 32 && S[i].variant < 32)
            CHECK(s_fo > e_fo + 2.0f, "scene %d: the layers' filters open toward the Summit (%.2f -> %.2f oct)", S[i].scene,
                  (double)e_fo, (double)s_fo);
        else
            CHECK(s_br > 1.2 * e_br, "scene %d (%s): the Summit brighter (%.6f vs %.6f)", S[i].scene, S[i].kind, s_br, e_br);
        if (S[i].scene == 0 || S[i].scene == 5)   /* (scenes whose sequences are free to answer: others' Activity
                                                    * pins their Density at 0) */
            CHECK(s_dn > e_dn + 15, "scene %d: Density as heard rises to the Summit (%d -> %d)", S[i].scene, e_dn, s_dn);
    }
    {   /* Evolve 0: nothing moves */
        int ok = 1;
        start(0, 0, pp);
        en_set(P_EVOLVE, 0), en_set(P_DDRIFT, 0);
        run(1.0f, 0, 0);
        for (int s = 0; s < DJ_NSTAGE; s++) {
            en_test_journey_seek(s, 0.5f);
            run(2.0f, 0, 0);
            if (en_test_journey_ofs() != 0 || en_test_journey_i() != 0.0f) ok = 0;
        }
        CHECK(ok && en_journey_stage == 0xFF, "Evolve 0: no journey (no offset, the curve 0, no stage shown)");
    }
    {   /* the hold (host renders pinning 1.0): nothing moves */
        int ok = 1;
        start(5, 0, pp);
        en_journey_hold(1);
        for (int s = 0; s < DJ_NSTAGE; s++) {
            en_test_journey_seek(s, 0.5f);
            run(2.0f, 0, 0);
            if (en_test_journey_ofs() != 0 || en_test_journey_i() != 0.0f) ok = 0;
        }
        CHECK(ok && en_journey_stage == 0xFF, "held: no journey");
        en_journey_hold(0);
    }
    {   /* Lock: the clock stops; stopped: it waits */
        float a, b;
        start(0, 0, pp);
        run(5.0f, 0, 0);
        en_lock(1);
        a = en_test_journey_t();
        run(5.0f, 0, 0);
        b = en_test_journey_t();
        CHECK(a == b && a > 4.0f, "Lock holds the journey where it is (%.2f -> %.2f)", (double)a, (double)b);
        en_lock(0);
        en_play(0);
        a = en_test_journey_t();
        run(3.0f, 0, 0);
        CHECK(en_test_journey_t() == a, "stopped, the journey waits");
    }
    printf(fails ? "dark_journey_engine_test: %d failed\n" : "dark_journey_engine_test: all passed%.0d\n", fails);
    return fails != 0;
}
