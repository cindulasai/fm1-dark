// SPDX-License-Identifier: GPL-3.0-only
// (0.17) seq_develop: a sequence's motif developed as it plays (seq.c). From 200 grown patterns, 3000 calls each:
//  - Evolve 0 changes nothing;
//  - the root step (deg[0], gate bit 0) never changes, and the number of steps playing never changes;
//  - each call moves one note by a step or two, moves one note's rhythm to a neighbouring step, or puts one step
//    back as the motif had it: never a leap;
//  - never more than len/3 + 1 steps away from the motif; it comes back to the motif whole, and visits at least
//    12 different forms (it develops, it doesn't flip between two).
#include <stdio.h>
#include <string.h>
#include "seq.h"

static int popc(unsigned v) { int n = 0; while (v) { n += v & 1u; v >>= 1; } return n; }
static int away(const seq_t *a, const seq_t *h)
{
    int i, d = 0;
    for (i = 0; i < a->len; i++)
        d += ((a->gate ^ h->gate) >> i & 1u) || ((h->gate >> i & 1u) && a->deg[i] != h->deg[i]);
    return d;
}

int main(void)
{
    int bad = 0, p, c, i;
    for (p = 0; p < 200; p++) {
        uint32_t rng = 0x9E3779B9u * (uint32_t)(p + 1), forms[3000];
        seq_t home, s, prev;
        int nforms = 0, back = 0, len = 6 + p % 11;
        seq_grow(&home, &rng, 7, 60, len);
        s = home;
        for (c = 0; c < 50; c++) seq_develop(&s, &home, &rng, 7, 0);
        if (memcmp(&s, &home, sizeof s)) { printf("pattern %d: Evolve 0 changed it\n", p); bad++; }
        for (c = 0; c < 3000; c++) {
            uint32_t h = 2166136261u;
            int moved = 0, ok = 1;
            prev = s;
            seq_develop(&s, &home, &rng, 7, 40);
            if (s.deg[0] != home.deg[0] || !(s.gate & 1u)) { printf("pattern %d: the root step changed\n", p); bad++; break; }
            if (popc(s.gate & ((1u << s.len) - 1u)) != popc(prev.gate & ((1u << prev.len) - 1u))) {
                printf("pattern %d: %d steps playing, was %d\n", p, popc(s.gate), popc(prev.gate)); bad++; break;
            }
            for (i = 0; i < SEQ_MAX; i++) {
                if (s.deg[i] == prev.deg[i]) continue;
                moved++;
                if (s.deg[i] != home.deg[i] && (s.gate >> i & 1u) && (prev.gate >> i & 1u) &&
                    (s.deg[i] - prev.deg[i] > 2 || s.deg[i] - prev.deg[i] < -2)) ok = 0;
            }
            if (!ok || moved > 2) { printf("pattern %d: a leap or more than one note moved at call %d\n", p, c); bad++; break; }
            if (away(&s, &home) > s.len / 3 + 1) { printf("pattern %d: %d steps away\n", p, away(&s, &home)); bad++; break; }
            back += away(&s, &home) == 0 && away(&prev, &home) != 0;
            for (i = 0; i < s.len; i++)
                h = (h ^ (uint32_t)(s.gate >> i & 1u ? s.deg[i] + 1 : 0)) * 16777619u;
            for (i = 0; i < nforms && forms[i] != h; i++) {}
            if (i == nforms) forms[nforms++] = h;
        }
        if (!back) { printf("pattern %d (%d steps): never back to the motif\n", p, len); bad++; }
        if (nforms < 12) { printf("pattern %d: only %d forms\n", p, nforms); bad++; }
    }
    printf("develop: %d bad\n", bad);
    return bad != 0;
}
