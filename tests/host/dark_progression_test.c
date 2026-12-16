// SPDX-License-Identifier: GPL-3.0-only
// (0.17) The living progression: a scene's chord loop (Loop mode) varies as it plays instead of cycling for ever.
// Each scene below plays 40 minutes in its own process; the progression is read at every chord change.
//  - the home chord (slot 1) is never changed;
//  - it changes at least 6 times in 40 minutes, takes at least 4 forms, and comes back to the scene's own;
//  - no cycle: the forms of the first 24 chords never recur as a run of 24 later on;
//  - at most 2 chords away from the scene's own, and 2..6 chords long;
//  - Evolve and Drift at 0: the loop never changes; the user's own progression (set mid-play) becomes the new home.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include "amb.h"

void en_midi_out(uint32_t st, uint32_t d1, uint32_t d2) { (void)st; (void)d1; (void)d2; }

static int32_t buf[512];
static int bad;

static uint32_t form(int *len)                   /* the loop as played: its degrees, hashed */
{
    uint32_t h = 2166136261u;
    int k, n = 0;
    for (k = 0; k < EN_NPROG; k++) {
        if (en_prog_slot[k][0] || en_prog_slot[k][1]) n = k + 1;
        h = (h ^ (uint32_t)(uint8_t)en_prog_slot[k][0]) * 16777619u;
    }
    *len = n;
    return h;
}

static void start(int scene, int16_t *pp)
{
    uint16_t pl;
    int p;
    en_init();
    en_scene_patch_seed(scene, 0u);
    en_piece_variant(scene, 0u, pp, &pl);
    for (p = 0; p < P_NPARAMS; p++) en_set(p, pp[p]);
    en_pool(pl);
    en_regrow();
    en_play(1);
}

static int scene_run(int scene, int evolve_zero)
{
    int16_t pp[P_NPARAMS];
    uint32_t forms[4096], home;
    int nf = 0, b, len, distinct = 0, back = 0, changes = 0, fails = 0, i, j, k, last_pos = -1;
    const int blocks = 40 * 60 * 44100 / 256;
    start(scene, pp);
    if (evolve_zero) { en_set(P_EVOLVE, 0); en_set(P_DDRIFT, 0); }   /* (Drift, HOME's, adds to Evolve) */
    if (!(pp[P_PMODE] & EN_PLOOP)) return 0;
    (void)len;
    int16_t ref[EN_NPROG];
    en_render(buf, 256, 2048);
    home = form(&len);                           /* (the loop as it first plays: the scene's patch may set it) */
    for (k = 0; k < EN_NPROG; k++) ref[k] = en_prog_slot[k][0];
    for (b = 0; b < blocks; b++) {
        en_render(buf, 256, 2048);
        if (en_prog_pos != last_pos && nf < 4096) {   /* every chord change */
            int n;
            forms[nf++] = form(&n);
            if (en_prog_slot[0][0] != ref[0]) {
                printf("%d: the home chord changed\n", scene); fails++;
            }
            if (n < 2 || n > 6) { printf("%d: a loop of %d chords\n", scene, n); fails++; }
            for (k = 0, j = 0; k < EN_NPROG; k++)
                j += (k < n ? en_prog_slot[k][0] : 0) != ref[k];
            if (j > 2) { printf("%d: %d chords away from its own\n", scene, j); fails++; }
        }
        last_pos = en_prog_pos;
    }
    for (i = 0; i < nf; i++) {
        for (j = 0; j < i && forms[j] != forms[i]; j++) {}
        distinct += j == i;
        back += i > 0 && forms[i] == home && forms[i - 1] != home;
        changes += i > 0 && forms[i] != forms[i - 1];
    }
    if (evolve_zero) {
        if (distinct != 1) { printf("%d: Evolve 0, yet %d forms\n", scene, distinct); fails++; }
        return fails;
    }
    if (distinct < 4) { printf("%d: only %d forms in %d chords\n", scene, distinct, nf); fails++; }
    if (changes < 6) { printf("%d: changed only %d times in 40 minutes\n", scene, changes); fails++; }
    if (!back) { printf("%d: never came back to its own progression\n", scene); fails++; }
    for (i = 24; i + 24 <= nf; i++)
        if (!memcmp(forms, forms + i, 24 * sizeof forms[0])) {
            printf("%d: chords 1-24 recur from chord %d (a cycle)\n", scene, i + 1); fails++; break;
        }
    printf("%d %s: %d chords, %d changes, %d forms, back home %d times\n", scene, en_piece_name(scene), nf, changes, distinct, back);
    return fails;
}

static int user_run(void)                         /* the user's progression, set mid-play, becomes the home */
{
    int16_t pp[P_NPARAMS];
    int b, fails = 0, len;
    start(22, pp);
    for (b = 0; b < 10 * 60 * 44100 / 256; b++) en_render(buf, 256, 2048);
    en_set(P_CR0 + 1, 3); en_set(P_CR0 + 2, 6); en_set(P_CR0 + 3, 0); en_set(P_CR0 + 4, 0);
    en_set(P_CR0 + 5, 0); en_set(P_CR0 + 6, 0); en_set(P_CR0 + 7, 0);
    en_set(P_EVOLVE, 0);
    en_set(P_DDRIFT, 0);
    for (b = 0; b < 5 * 60 * 44100 / 256; b++) {
        en_render(buf, 256, 2048);
        form(&len);
        if (en_prog_slot[1][0] != 3 || en_prog_slot[2][0] != 6 || len != 3) {
            printf("user: their progression was changed (%d %d, %d long)\n", en_prog_slot[1][0], en_prog_slot[2][0], len);
            fails++; break;
        }
    }
    return fails;
}

static int kids;
static void child(int (*f)(int, int), int a, int z)   /* each in its own process (state outlasts en_init), all at once */
{
    pid_t pid = fork();
    if (!pid) { int r = f(a, z); fflush(stdout); _exit(r ? 1 : 0); }
    kids++;
}
static int user_wrap(int a, int z) { (void)a; (void)z; return user_run(); }

int main(void)
{
    setvbuf(stdout, 0, _IOLBF, 0);
    static const int SCENES[] = {0, 1, 5, 9, 14, 16, 22, 26, 28, 31};
    unsigned i;
    for (i = 0; i < sizeof SCENES / sizeof SCENES[0]; i++) child(scene_run, SCENES[i], 0);
    child(scene_run, 22, 1);
    child(scene_run, 9, 1);
    child(user_wrap, 0, 0);
    while (kids--) {
        int st;
        wait(&st);
        if (!WIFEXITED(st) || WEXITSTATUS(st)) bad++;
    }
    printf("progression: %d bad\n", bad);
    return bad != 0;
}
