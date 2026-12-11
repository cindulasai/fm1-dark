/* SPDX-License-Identifier: GPL-3.0-only */
/* (0.16) The Evolving ALGORITHM's walk: from the position playing, the nearest-sounding neighbour
 * (dark_evolve_map.h) not heard lately; if all six were, the one heard longest ago. So the drone
 * tours through what sounds alike: never a jump across the map, never straight back, never a loop
 * of two. Deterministic: a scene evolves the same way each time from the same place. */
#ifndef FM1_DARK_EVOLVE_H
#define FM1_DARK_EVOLVE_H
#include "dark_evolve_map.h"

#define DARK_EVOLVE_RECENT 12
typedef struct {
    unsigned char recent[DARK_EVOLVE_RECENT];    /* positions + 1 (0: empty), newest first */
} dark_evolve_walk_t;

static int dark_evolve_age(const dark_evolve_walk_t *w, unsigned v)   /* how long ago; RECENT: not lately */
{
    for (int k = 0; k < DARK_EVOLVE_RECENT; k++)
        if (w->recent[k] == v + 1u) return k;
    return DARK_EVOLVE_RECENT;
}

static unsigned dark_evolve_next(dark_evolve_walk_t *w, unsigned cur)
{
    cur &= 63u;
    for (int k = DARK_EVOLVE_RECENT - 1; k > 0; k--) w->recent[k] = w->recent[k - 1];
    w->recent[0] = (unsigned char)(cur + 1u);
    unsigned best = DARK_EVOLVE_MAP[cur][0];
    int best_age = -1;
    for (int k = 0; k < DARK_EVOLVE_NEAR; k++) {
        const unsigned v = DARK_EVOLVE_MAP[cur][k];
        const int age = dark_evolve_age(w, v);
        if (age == DARK_EVOLVE_RECENT) return v;  /* the nearest not heard lately */
        if (age > best_age) best = v, best_age = age;
    }
    return best;
}
#endif
