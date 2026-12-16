// SPDX-License-Identifier: GPL-3.0-only
// (1.0) The outgoing chord under load. A chord change sounds both drone banks (ten voices) until the old one has
// fallen silent; in a 30-minute soak of scene 1 that overlap ran audio blocks past the 5.8 ms half. While a block
// runs over 87% of the half (en_load, set by the firmware), the old bank falls eight times quicker; over 100% (a
// half missed in the making), 32 times, and the new chord rises four times quicker so the drone does not dip.
//  - at loads 0 and 87 the fall and the rise take as long as Release and Attack say (normal play: unchanged);
//  - at 88 and 100 the fall is about an eighth as long, the rise unchanged;
//  - at 101 the fall is about a thirty-second as long, the rise about a quarter
// (the rises within the few ms the older shedding moves a change by).
// Built with amb.c included, to watch the banks' levels.
#include "amb.c"
#include <stdio.h>
#include <stdlib.h>

void en_midi_out(uint32_t st, uint32_t d1, uint32_t d2) { (void)st; (void)d1; (void)d2; }

struct falls { int n, nr, fall[4], rise[4]; };

static struct falls measure(int scene, int variant, int load)
{
    static int32_t buf[512];
    int16_t pp[P_NPARAMS];
    uint16_t pl;
    struct falls f = {0, 0, {0}, {0}};
    int start[2] = {-1, -1}, up[2] = {-1, -1}, was[2];
    en_init();
    en_scene_patch_seed(scene, 0u);
    en_piece_variant(scene, (unsigned)variant, pp, &pl);
    for (int p = 0; p < P_NPARAMS; p++) en_set(p, pp[p]);
    en_pool(pl);
    en_regrow();
    en_play(1);
    en_load = (uint8_t)load;
    was[0] = was[1] = 0;                                   /* (the first chord's rise counts too) */
    for (int b = 0; b < (int)(240.0f * 44100.0f / 256.0f) && f.n < 4; b++) {
        en_render(buf, 256, 4096u);
        for (int k = 0; k < 2; k++) {
            if (was[k] && !dr_on[k]) start[k] = b;                 /* this bank let go: the old chord */
            if (!was[k] && dr_on[k]) up[k] = b;                    /* this bank took the new one */
            if (start[k] >= 0 && !dr_on[k] && dr_lvl[k] <= 0.0f) {
                f.fall[f.n] = b - start[k];
                start[k] = -1;
                f.n++;
            }
            if (up[k] >= 0 && dr_on[k] && dr_lvl[k] >= 1.0f) {   /* (the new chord in: timed on its own) */
                if (f.nr < 4) f.rise[f.nr++] = b - up[k];
                up[k] = -1;
            }
            was[k] = dr_on[k];
        }
    }
    return f;
}

static int fails;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL " __VA_ARGS__); printf("\n"); fails++; } } while (0)

int main(void)
{
    static const int SCENES[][2] = {{0, 0}, {0, 5}, {21, 2}};
    int rises = 0;
    for (unsigned s = 0; s < sizeof SCENES / sizeof SCENES[0]; s++) {
        const int sc = SCENES[s][0], v = SCENES[s][1];
        struct falls f0 = measure(sc, v, 0), f92 = measure(sc, v, 87), f93 = measure(sc, v, 88),
                     f100 = measure(sc, v, 100), f101 = measure(sc, v, 101);
        CHECK(f0.n >= 1, "scene %d/%d: no chord change in 4 minutes", sc + 1, v + 1);
        for (int i = 0; i < f0.n && i < f92.n; i++)
            CHECK(abs(f92.fall[i] - f0.fall[i]) <= 1, "scene %d/%d: change %d fell in %d blocks at load 87, %d unloaded",
                  sc + 1, v + 1, i, f92.fall[i], f0.fall[i]);
        for (int i = 0; i < f0.n && i < f100.n && i < f93.n && i < f101.n; i++) {
            CHECK(f0.fall[i] > 40, "scene %d/%d: change %d fell in %d blocks unloaded (Release should be seconds)",
                  sc + 1, v + 1, i, f0.fall[i]);
            CHECK(f100.fall[i] * 6 <= f0.fall[i] && f100.fall[i] * 10 >= f0.fall[i],
                  "scene %d/%d: change %d fell in %d blocks at load 100 vs %d unloaded (want about an eighth)",
                  sc + 1, v + 1, i, f100.fall[i], f0.fall[i]);
            CHECK(abs(f93.fall[i] - f100.fall[i]) <= 2, "scene %d/%d: change %d: load 88 fell in %d, 100 in %d",
                  sc + 1, v + 1, i, f93.fall[i], f100.fall[i]);
            CHECK(f101.fall[i] * 24 <= f0.fall[i] && f101.fall[i] * 40 >= f0.fall[i],
                  "scene %d/%d: change %d fell in %d blocks at load 101 vs %d unloaded (want about a thirty-second)",
                  sc + 1, v + 1, i, f101.fall[i], f0.fall[i]);
        }
        rises += f0.nr < f100.nr ? f0.nr : f100.nr;
        for (int i = 0; i < f0.nr && i < f100.nr; i++)
            CHECK(abs(f0.rise[i] - f100.rise[i]) <= 2, "scene %d/%d: change %d rose in %d blocks unloaded, %d at load 100",
                  sc + 1, v + 1, i, f0.rise[i], f100.rise[i]);
        for (int i = 0; i < f0.nr && i < f101.nr; i++)
            CHECK(f101.rise[i] * 3 <= f0.rise[i] && f101.rise[i] * 5 >= f0.rise[i],
                  "scene %d/%d: change %d rose in %d blocks at load 101 vs %d unloaded (want about a quarter)",
                  sc + 1, v + 1, i, f101.rise[i], f0.rise[i]);
        printf("  scene %d/%d: %d changes; old chord falls in %.1f s unloaded, %.2f s at 100%%, %.2f s over\n", sc + 1,
               v + 1, f0.n, f0.n ? (float)f0.fall[0] * 256.0f / 44100.0f : 0.0f,
               f100.n ? (float)f100.fall[0] * 256.0f / 44100.0f : 0.0f, f101.n ? (float)f101.fall[0] * 256.0f / 44100.0f : 0.0f);
    }
    CHECK(rises >= 2, "only %d rises timed", rises);
    if (fails) { printf("dark_load_test: %d failed\n", fails); return 1; }
    printf("dark_load_test: ok\n");
    return 0;
}
