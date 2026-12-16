/* SPDX-License-Identifier: GPL-3.0-only */
/* The Evolving ALGORITHM's walk (0.16; tethered, 0.17). Home is the scene's own position, or the one turned to by
 * hand. From the position playing the drone moves to a near-sounding neighbour (dark_evolve_map.h): the nearest not
 * heard in the last few moves, never where home is more than two moves away. After a few moves away it heads home,
 * each move strictly nearer (home itself is a move from any of home's own six nearest).
 * So it wanders around the scene's sound and comes back; never a jump across the map, never straight back out, never
 * the same tour twice in a row (the recent moves steer it). Deterministic: the same home, the same walk. */
#ifndef FM1_DARK_EVOLVE_H
#define FM1_DARK_EVOLVE_H
#include "dark_evolve_map.h"

#define DARK_EVOLVE_RECENT 6
#define DARK_EVOLVE_OUT 4                         /* moves away before it heads home */
typedef struct {
    unsigned char recent[DARK_EVOLVE_RECENT];    /* positions + 1 (0: empty), newest first */
    unsigned char home;                          /* home + 1 (0: none yet: the first position walked from) */
    unsigned char away;                          /* moves since home */
    unsigned char tours;                         /* returns home so far (each tour leaves by another door) */
} dark_evolve_walk_t;

static void dark_evolve_home(dark_evolve_walk_t *w, unsigned v)   /* a new home: the scene's, or the hand's */
{
    for (int k = 0; k < DARK_EVOLVE_RECENT; k++) w->recent[k] = 0;
    w->home = (unsigned char)((v & 63u) + 1u);
    w->away = 0;
}

static int dark_evolve_age(const dark_evolve_walk_t *w, unsigned v)   /* how long ago; RECENT: not lately */
{
    for (int k = 0; k < DARK_EVOLVE_RECENT; k++)
        if (w->recent[k] == v + 1u) return k;
    return DARK_EVOLVE_RECENT;
}
static int dark_evolve_near(unsigned of, unsigned v)
{
    for (int k = 0; k < DARK_EVOLVE_NEAR; k++)
        if (DARK_EVOLVE_MAP[of][k] == v) return 1;
    return 0;
}
/* moves to home from each position (0 home .. 3: further), stepping to a near neighbour, or home itself from one of
 * home's own nearest */
static void dark_evolve_dist(unsigned home, unsigned char *d)
{
    for (unsigned u = 0; u < 64u; u++) d[u] = u == home ? 0u : 3u;
    for (unsigned r = 1; r < 3u; r++)
        for (unsigned u = 0; u < 64u; u++) {
            if (d[u] <= r) continue;
            int ok = dark_evolve_near(home, u) && r == 1u;
            for (int k = 0; k < DARK_EVOLVE_NEAR && !ok; k++) ok = d[DARK_EVOLVE_MAP[u][k]] == r - 1u;
            if (ok) d[u] = (unsigned char)r;
        }
}
static unsigned char dark_evolve_hop(unsigned home, unsigned v, const unsigned char *d) { return v == home ? 0u : d[v]; }
static int dark_evolve_exit(unsigned home, unsigned v, unsigned from, const unsigned char *d)
{   /* from v, a way home that doesn't go back through from (no dead ends: never A, B, A) */
    if (dark_evolve_near(home, v)) return 1;
    for (int k = 0; k < DARK_EVOLVE_NEAR; k++) {
        const unsigned u = DARK_EVOLVE_MAP[v][k];
        if (u != from && (u == home || d[u] < d[v])) return 1;
    }
    return 0;
}

static unsigned dark_evolve_next(dark_evolve_walk_t *w, unsigned cur)
{
    unsigned char d[64];
    cur &= 63u;
    if (!w->home) dark_evolve_home(w, cur);
    const unsigned home = w->home - 1u;
    dark_evolve_dist(home, d);
    for (int k = DARK_EVOLVE_RECENT - 1; k > 0; k--) w->recent[k] = w->recent[k - 1];
    w->recent[0] = (unsigned char)(cur + 1u);
    unsigned next = 64u;
    if (cur == home) {                            /* out by a different door each tour */
        for (int i = 0; i < DARK_EVOLVE_NEAR && next == 64u; i++) {
            const unsigned v = DARK_EVOLVE_MAP[cur][(i + w->tours) % DARK_EVOLVE_NEAR];
            if (d[v] <= 2u && dark_evolve_age(w, v) == DARK_EVOLVE_RECENT) next = v;
        }
        for (int i = 0; i < DARK_EVOLVE_NEAR && next == 64u; i++)   /* (all heard lately: the tour's door anyway) */
            if (d[DARK_EVOLVE_MAP[cur][(i + w->tours) % DARK_EVOLVE_NEAR]] <= 2u)
                next = DARK_EVOLVE_MAP[cur][(i + w->tours) % DARK_EVOLVE_NEAR];
        w->tours++;
    } else if (w->away + 1u >= DARK_EVOLVE_OUT || d[cur] >= 2u) {   /* homeward: strictly nearer each move */
        const unsigned prev = w->recent[1] ? w->recent[1] - 1u : 64u;
        unsigned char best = d[cur];
        if (dark_evolve_near(home, cur)) next = home, best = 0;
        for (int pass = 0; pass < 2 && next == 64u; pass++)   /* (not straight back, unless no other way) */
            for (int k = 0; k < DARK_EVOLVE_NEAR && best; k++) {
                const unsigned v = DARK_EVOLVE_MAP[cur][k];
                if ((pass || v != prev) && dark_evolve_hop(home, v, d) < best) next = v, best = dark_evolve_hop(home, v, d);
            }
    } else {                                      /* out: the nearest fresh sound that keeps home within two moves */
        for (int k = 0; k < DARK_EVOLVE_NEAR && next == 64u; k++) {
            const unsigned v = DARK_EVOLVE_MAP[cur][k];
            if (v != home && d[v] <= 2u && dark_evolve_age(w, v) == DARK_EVOLVE_RECENT && dark_evolve_exit(home, v, cur, d))
                next = v;
        }
        if (next == 64u) next = dark_evolve_near(home, cur) ? home : 64u;
    }
    for (int pass = 0; pass < 2 && next == 64u; pass++)   /* (no move fits: the nearest that keeps home in reach,
                                                  * not straight back unless there is no other) */
        for (int k = 0; k < DARK_EVOLVE_NEAR && next == 64u; k++) {
            const unsigned v = DARK_EVOLVE_MAP[cur][k];
            if (d[v] <= 2u && (pass || v + 1u != w->recent[1])) next = v;
        }
    if (next == 64u) next = DARK_EVOLVE_MAP[cur][0];
    w->away = next == home ? 0u : (unsigned char)(w->away + 1u);
    return next;
}
#endif
