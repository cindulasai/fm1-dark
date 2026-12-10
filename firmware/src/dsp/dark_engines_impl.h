/* SPDX-License-Identifier: GPL-3.0-only
 * FM1 Dark 0.15 engine host: context, arena, dispatch and reconstruction.
 * Included by amb.c after the drone renderers. Engines synthesise at the half
 * rate (22.05 kHz) into dk_half[] and are reconstructed linearly to 44.1 kHz. */
#ifndef FM1_DARK_ENGINES_IMPL_H
#define FM1_DARK_ENGINES_IMPL_H
#include "dark_engine_kit.h"

#define DK_ARENA_BYTES 6144
#define DK_HALF (BLK / 2 + 2)

typedef void (*dk_render_fn)(const dk_ctx_t *c, float *l, float *r, uint32_t n);
typedef struct { dk_render_fn render; float trim, room, echo; } dk_engine_t;

static union { uint8_t bytes[DK_ARENA_BYTES]; float align; } dk_arena EN_POOL;
static int dk_selected = -1;
static uint32_t dk_seed;
static float dk_hl[DK_HALF], dk_hr[DK_HALF], dk_last[2];

#define DK_STATE(type) ((type *)(void *)dk_arena.bytes)
#define DK_FITS(type) typedef char dk_fits_##type[sizeof(type) <= DK_ARENA_BYTES ? 1 : -1]

#include "dark_engines_iron.h"
#include "dark_engines_west.h"
#include "dark_engines_bodies.h"
#include "dark_engines_industrial.h"

static const dk_engine_t DK_TABLE[DK_ENGINES] = {
    DK_IRON_ENGINES
    DK_WEST_ENGINES
    DK_BODY_ENGINES
    DK_INDUSTRIAL_ENGINES
};

static void dark_engine_select(int engine, uint32_t seed)
{
    if (engine < 0 || engine >= DK_ENGINES) engine = -1;
    if (engine == dk_selected && seed == dk_seed) return;
    if (engine != dk_selected) {
        memset(&dk_arena, 0, sizeof dk_arena);
        dk_last[0] = dk_last[1] = 0.0f;
    }
    dk_selected = engine;
    dk_seed = seed ? seed : 1u;
}

static float dark_engine_room(void) { return dk_selected >= 0 ? DK_TABLE[dk_selected].room : 1.0f; }
static float dark_engine_echo(void) { return dk_selected >= 0 ? DK_TABLE[dk_selected].echo : 1.0f; }

/* Render n output samples (n even, <= BLK) into l/r, overwriting them. */
static void dark_engine_render(const dk_ctx_t *c, float *l, float *r, uint32_t n)
{
    if (dk_selected < 0) {
        for (uint32_t j = 0; j < n; j++) l[j] = r[j] = 0.0f;
        return;
    }
    const dk_engine_t *e = &DK_TABLE[dk_selected];
    const uint32_t half = (n + 1u) >> 1;
    for (uint32_t j = 0; j < half; j++) dk_hl[j] = dk_hr[j] = 0.0f;
    e->render(c, dk_hl, dk_hr, half);
    float pl = dk_last[0], pr = dk_last[1];
    for (uint32_t j = 0; j < half; j++) {
        const float a = e->trim * dk_hl[j], b = e->trim * dk_hr[j];
        l[2 * j] = .5f * (pl + a);
        r[2 * j] = .5f * (pr + b);
        if (2 * j + 1 < n) {
            l[2 * j + 1] = a;
            r[2 * j + 1] = b;
        }
        pl = a;
        pr = b;
    }
    dk_last[0] = pl;
    dk_last[1] = pr;
}
#endif
