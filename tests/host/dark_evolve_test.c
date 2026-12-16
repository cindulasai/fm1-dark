/* SPDX-License-Identifier: GPL-3.0-only */
/* (0.16) The Evolving ALGORITHM: the walk steps to a near-sounding neighbour, never back at once,
 * (0.17) tethered to home; the engine's hand-over breathes the drone out and in, never jumps. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include "../../firmware/src/dsp/amb.c"
#include "../../firmware/src/dsp/dark_evolve.h"
void en_midi_out(uint32_t s, uint32_t a, uint32_t b) { (void)s; (void)a; (void)b; }

static void fail(const char *m) { fprintf(stderr, "%s\n", m); exit(1); }

static int in_near(unsigned of, unsigned v)
{
    for (int k = 0; k < DARK_EVOLVE_NEAR; k++) if (DARK_EVOLVE_MAP[of][k] == v) return 1;
    return 0;
}

/* (0.17) tethered: every step a near neighbour (or home itself from home's own near), never put or straight back,
 * never more than two moves from home, home again within 8 steps of leaving it, and at least 4 positions toured
 * between returns over 96 steps. A new home (the hand) is honoured at once */
static void walk_is_near_and_tethered(void)
{
    for (unsigned home = 0; home < 64; home++) {
        dark_evolve_walk_t w;
        memset(&w, 0, sizeof w);
        dark_evolve_home(&w, home);
        unsigned cur = home, prev = 99, seen[64] = {0}, distinct = 0, away = 0, returns = 0;
        for (int step = 0; step < 96; step++) {
            const unsigned next = dark_evolve_next(&w, cur);
            if (!in_near(cur, next) && !(next == home && in_near(home, cur)))
                { fprintf(stderr, "from %u: %u -> %u is not a near neighbour\n", home + 1, cur + 1, next + 1); exit(1); }
            if (next == cur) fail("evolve stayed put");
            if (next == prev && next != home) fail("evolve went straight back");
            { unsigned char d[64]; dark_evolve_dist(home, d);
              if (next != home && d[next] > 2) { fprintf(stderr, "from %u: %u is more than two moves from home\n", home + 1, next + 1); exit(1); } }
            if (!seen[next]++) distinct++;
            away = next == home ? (returns++, 0u) : away + 1;
            if (away > 8) { fprintf(stderr, "from %u: 9 steps without home\n", home + 1); exit(1); }
            prev = cur, cur = next;
        }
        if (returns < 8) { fprintf(stderr, "from %u: home only %u times in 96 steps\n", home + 1, returns); exit(1); }
        if (distinct < 5) { fprintf(stderr, "from %u: only %u positions in 96 steps\n", home + 1, distinct); exit(1); }
    }
    dark_evolve_walk_t a, b;
    memset(&a, 0, sizeof a), memset(&b, 0, sizeof b);
    dark_evolve_home(&a, 5), dark_evolve_home(&b, 5);
    for (unsigned i = 0, x = 5, y = 5; i < 50; i++) {
        x = dark_evolve_next(&a, x), y = dark_evolve_next(&b, y);
        if (x != y) fail("evolve is not deterministic");
    }
}

static int32_t buf[512];
static double block_rms(void)
{
    double s = 0;
    en_render(buf, 256, 2048);
    for (int j = 0; j < 512; j++) s += ((double)buf[j] / 8388608.0) * ((double)buf[j] / 8388608.0);
    return sqrt(s / 512);
}

/* the drone's loudness in 100 ms windows (what the ear follows) over 12 s; evolve or not */
static double envelope_worst_jump(int scene, uint32_t from, int to, double *switch_s)
{
    int16_t p[P_NPARAMS];
    uint16_t pool;
    en_init();
    en_scene_patch_seed(scene, from);
    en_piece_variant(scene, from, p, &pool);
    for (int i = 0; i < P_NPARAMS; i++) en_set(i, p[i]);
    en_pool(pool), en_regrow(), en_play(1);
    en_mute(62);                                 /* the drone alone: what the hand-over moves */
    for (int b = 0; b < 12 * 44100 / 256; b++) block_rms();
    if (to >= 0) en_dark_evolve(scene, (uint32_t)to);
    int switched_at = -1;
    double worst = 0, prev = -1, acc = 0;
    for (int b = 0; b < 12 * 44100 / 256; b++) {
        const double r = block_rms();
        acc += r * r;
        if (switched_at < 0 && to >= 0 && en_dark_voice_now() == to) switched_at = b;
        if (b % 17 == 16) {
            const double now = sqrt(acc / 17);
            acc = 0;
            if (prev > 1e-4 && now > 1e-4 && b * 256 < 9 * 44100) {   /* the breath: 3 s out, 5 s in */
                const double j = fabs(20 * log10(now / prev));
                if (j > 3.0 && getenv("EV_DEBUG")) printf("  jump %.1f dB at %.2f s\n", j, b * 256.0 / 44100.0);
                worst = fmax(worst, j);
            }
            prev = now;
        }
    }
    *switch_s = switched_at * 256.0 / 44100.0;
    return worst;
}

/* each render in a fresh process: some engine state outlasts en_init */
static double measured(int scene, uint32_t from, int to, double *switch_s)
{
    int fd[2];
    double r[2];
    if (pipe(fd)) fail("pipe");
    const pid_t pid = fork();
    if (pid < 0) fail("fork");
    if (!pid) {
        r[0] = envelope_worst_jump(scene, from, to, &r[1]);
        if (write(fd[1], r, sizeof r) != (ssize_t)sizeof r) _exit(2);
        _exit(0);
    }
    close(fd[1]);
    if (read(fd[0], r, sizeof r) != (ssize_t)sizeof r) fail("no result from a child");
    close(fd[0]);
    waitpid(pid, 0, 0);
    *switch_s = r[1];
    return r[0];
}

static void hand_over_breathes(int scene, uint32_t from, uint32_t to)
{
    double at, unused;
    const double natural = fmax(measured(scene, from, -1, &unused),
                                measured(scene, to, -1, &unused));   /* both voices, left alone */
    const double worst = measured(scene, from, (int)to, &at);
    printf("scene %d, %u -> %u: switch at %.2f s; largest 100 ms change %.2f dB (either voice alone: %.2f dB)\n",
           scene + 1, from + 1, to + 1, at, worst, natural);
    if (at <= 0) fail("evolve never arrived");
    if (at < 2.5 || at > 4.0) fail("the switch is not at the bottom of a slow breath (2.5-4 s)");
    if (worst > fmax(3.0, natural + 1.0)) fail("the hand-over jumps");
}

int main(void)
{
    walk_is_near_and_tethered();
    hand_over_breathes(5, 0, 9);                 /* voicing to voicing */
    hand_over_breathes(40, 3, 40);               /* voicing to engine */
    hand_over_breathes(63, 35, 50);              /* engine to engine, a Solar scene */
    puts("evolving algorithm: walk and hand-over pass");
    return 0;
}
