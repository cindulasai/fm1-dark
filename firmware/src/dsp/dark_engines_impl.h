/* SPDX-License-Identifier: GPL-3.0-only
 * FM1 Dark 0.15 engine host: context, arena, dispatch and reconstruction.
 * Included by amb.c after the drone renderers. Engines synthesise at the half
 * rate (22.05 kHz) into dk_half[] and are reconstructed linearly to 44.1 kHz. */
#ifndef FM1_DARK_ENGINES_IMPL_H
#define FM1_DARK_ENGINES_IMPL_H
#include "dark_engine_kit.h"

#define DK_HALF (BLK / 2 + 2)

typedef void (*dk_render_fn)(const dk_ctx_t *c, float *l, float *r, uint32_t n);
/* trim: loudness match; room/echo: send scaling; floor: the sub under the lowest voice. */
typedef struct { dk_render_fn render; float trim, room, echo, floor; } dk_engine_t;

static int dk_selected = -1;
static uint32_t dk_seed;
static float dk_last[2];
#include "dark_engine_scenes.h"
static float dk_scene_gain = 1.0f, dk_scene_db, dk_scene_goal_db;   /* the scene's engine level, gliding in dB */
static dk_bass_t dk_bass;
static float dk_dc[4], dk_ref, dk_ref_out;
static dk_svf_t dk_subsonic[2][2];
static float dk_floor_ph, dk_floor_amp, dk_floor_hz;
static dk_ou_t dk_floor_ou;
static uint32_t dk_floor_rng = 0x2545f491u;
#define DK_WORK_LEVEL .5f                  /* the loudest voice, as every engine sees it */

/* --- helpers every engine uses ------------------------------------------ */
/* Equal-power pan gains for pan -1..1. */
static inline void dk_pan(float pan, float *gl, float *gr)
{
    const float p = fm_clampf(pan, -1.0f, 1.0f);
    *gl = fm_sqrtf(.5f * (1.0f - p));
    *gr = fm_sqrtf(.5f * (1.0f + p));
}
/* A slot's gain this block: linear ramp from what it was to what the scene asks.
 * Returns 0 when the slot is silent at both ends (skip its synthesis). */
static inline int dk_ramp(float *held, float target, uint32_t n, float *a, float *da)
{
    *a = *held;
    *da = (target - *a) / (float)n;
    *held = target;
    return *a > 1e-5f || target > 1e-5f;
}
/* Slow analog pitch wander as a frequency ratio: ~3 cents (Drift 0) to ~17 (Drift 1). */
static inline float dk_wander(dk_ou_t *o, uint32_t *rng, float drift, uint32_t n)
{
    return fm_exp2f(dk_ou_step(o, rng, (float)n * DK_INV_FS, 7.0f, 1.0f) * (.0025f + .012f * drift));
}
/* The loudest slot's gain: engines that voice one centre follow the scene's envelope. */
static inline float dk_level(const dk_ctx_t *c)
{
    float a = 0.0f;
    for (unsigned i = 0; i < c->n; i++) a = fm_maxf(a, c->v[i].amp);
    return a;
}
/* Index of the lowest sounding slot (the pedal), or -1. */
static inline int dk_lowest(const dk_ctx_t *c)
{
    int k = -1;
    for (unsigned i = 0; i < c->n; i++)
        if (c->v[i].amp > 1e-4f && c->v[i].hz > 1.0f && (k < 0 || c->v[i].hz < c->v[k].hz)) k = (int)i;
    return k;
}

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
        dk_scene_db = dk_scene_goal_db;                 /* (from silence: no glide needed) */
        dk_scene_gain = fm_exp2f(dk_scene_db * .16609640474f);
        memset(&dk_arena, 0, sizeof dk_arena);
        memset(&dk_bass, 0, sizeof dk_bass);
        memset(dk_dc, 0, sizeof dk_dc);
        memset(dk_subsonic, 0, sizeof dk_subsonic);
        dk_ref = dk_ref_out = 0.0f;
        dk_floor_amp = dk_floor_hz = 0.0f;
        dk_last[0] = dk_last[1] = 0.0f;
    }
    dk_selected = engine;
    dk_seed = seed ? seed : 1u;
    /* The floor starts the same way for the same scene: recall sounds like recall. */
    dk_floor_ph = 0.0f;
    dk_floor_ou.x = 0.0f;
    dk_floor_rng = dk_hash(dk_seed ^ 0x2545f491u) | 1u;
}

/* The scene the engine plays in: its level glides there in dB (~0.4 s), or jumps when immediate. */
static void dark_engine_scene(int scene, int immediate)
{
    dk_scene_goal_db = (unsigned)scene < EN_NPIECES ? DK_SCENE_TRIM_DB[scene] : 0.0f;
    if (immediate) {
        dk_scene_db = dk_scene_goal_db;
        dk_scene_gain = fm_exp2f(dk_scene_db * .16609640474f);
    }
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
    /* Level follower: engines always work at one level, so their saturation, folding
     * and feedback sound the same at any volume. Quick to rise, slow (4 s) to fall;
     * the output is scaled back by the same factor, ramped across the block. */
    float peak = 0.0f;
    for (unsigned i = 0; i < c->n; i++) peak = fm_maxf(peak, c->v[i].amp);
    const float dt = (float)half * DK_INV_FS;
    dk_ref = peak > dk_ref ? dk_ref + (peak - dk_ref) * fm_minf(dt / .03f, 1.0f)
                           : dk_ref + (peak - dk_ref) * fm_minf(dt / 4.0f, 1.0f);
    const float ref = fm_maxf(dk_ref, 1e-5f);
    dk_ctx_t w = *c;                                     /* (160 B on the stack, not the pool) */
    dk_ctx_t *work = &w;
    for (unsigned i = 0; i < c->n; i++) work->v[i].amp = c->v[i].amp * (DK_WORK_LEVEL / ref);
    /* Half-rate synthesis in the top half of the output buffers; expanded downward below
     * (write 2j, 2j+1 never passes read off+j, so nothing unread is overwritten). */
    const uint32_t off = n - half;
    float *dk_hl = l + off, *dk_hr = r + off;
    for (uint32_t j = 0; j < half; j++) dk_hl[j] = dk_hr[j] = 0.0f;
    e->render(work, dk_hl, dk_hr, half);
    /* The floor: a warm, drifting sine on the lowest sounding voice, kept under 110 Hz. */
    const int lo = dk_lowest(work);
    if (e->floor > 0.0f && (lo >= 0 || dk_floor_amp > 1e-5f)) {
        if (lo >= 0) {
            float hz = work->v[lo].hz;
            while (hz > 110.0f) hz *= .5f;
            dk_floor_hz = hz;
        }
        float a, da;
        dk_ramp(&dk_floor_amp, lo >= 0 ? e->floor * work->v[lo].amp : 0.0f, half, &a, &da);
        const float fdt = dk_dt(dk_floor_hz * dk_wander(&dk_floor_ou, &dk_floor_rng, c->drift, half));
        for (uint32_t j = 0; j < half; j++, a += da) {
            dk_floor_ph += fdt;
            if (dk_floor_ph >= 1.0f) dk_floor_ph -= 1.0f;
            const float y = 1.1f * a * dk_sat(1.3f * fm_sin_turns(dk_floor_ph));
            dk_hl[j] += y;
            dk_hr[j] += y;
        }
    }
    dk_scene_db += (dk_scene_goal_db - dk_scene_db) * fm_minf(dt / .4f, 1.0f);
    dk_scene_gain = fm_exp2f(dk_scene_db * .16609640474f);
    const float out0 = dk_ref_out, out1 = ref / DK_WORK_LEVEL * dk_scene_gain, dout = (out1 - out0) / (float)half;
    dk_ref_out = out1;
    float pl = dk_last[0], pr = dk_last[1];
    dk_svfc_t sub;
    dk_svf_coef(&sub, 24.0f, .7071f);                    /* 4-pole subsonic high-pass at 24 Hz */
    for (uint32_t j = 0; j < half; j++) {
        /* The analog bus: DC block (~8 Hz), mono bass under 120 Hz, a soft output stage. */
        /* trim is a level match after the bus: it never changes an engine's character. */
        const float scale = e->trim * (out0 + dout * (float)j);
        float a = dk_hl[j], b = dk_hr[j], hp;
        dk_dc[0] += .0023f * (a - dk_dc[0]);
        dk_dc[1] += .0023f * (b - dk_dc[1]);
        a -= dk_dc[0];
        b -= dk_dc[1];
        dk_svf(&sub, &dk_subsonic[0][0], a, 0, &hp);
        dk_svf(&sub, &dk_subsonic[0][1], hp, 0, &a);
        dk_svf(&sub, &dk_subsonic[1][0], b, 0, &hp);
        dk_svf(&sub, &dk_subsonic[1][1], hp, 0, &b);
        dk_bass_mono(&dk_bass, &a, &b);
        a = .93f * dk_sat(a) * scale;
        b = .93f * dk_sat(b) * scale;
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
