/* SPDX-License-Identifier: GPL-3.0-only */
/* BERLIN app: the project (everything that is saved) and the app's entry points. Included by the unity
 * build after gfx.c (drawing helpers in scope) and by the host simulator. */
#pragma once
#include <stdint.h>
#include "plat.h"
#include "../dsp/amb.h"

#ifndef EN_VERSION                       /* a release build passes its own (tools/build.py --release) */
#define EN_VERSION "DEV"
#endif
#define PROJ_MAGIC 0x314B5244u           /* "DRK1": separate save identity; upstream saves are not imported. */
#define PROJ_FORMAT 3u                   /* (AISLING's own count, from 1; 2: Ornament appended; 3: Lead air
                                         * appended; while AISLING is built, a slot that changes meaning moves the
                                         * format on, so a save from before gives the recipes) */
#define NPIECES EN_NPIECES
#define PROJECT_SLOT_BYTES 208u

typedef struct {
    int16_t par[P_NPARAMS];
    uint16_t pool;
    uint8_t pings[EN_SEQ_N];             /* its patterns as they were left (en_seq_get) */
    uint8_t pings_ok;                    /* 0: none kept (a recipe, or a project from 1.0.0): grown afresh */
    uint8_t screen;                      /* its screen view, 0..2: ripples, scope, spectrum (before 1.2.0: 0) */
} slot_t;

typedef struct {
    uint32_t magic, format;
    int16_t par[P_NPARAMS];              /* the piece playing, as it is now (amb.h P_*) */
    uint16_t pool;                       /* its scale, relative to the root (bit 0 = the root) */
    uint8_t leds;                        /* lights: 0 off, 1 keys and the buttons' glow, 2 keys only */
    uint8_t piece;                       /* which piece */
    uint8_t screen;                      /* the Dub page's middle: 0 ripples, 1 scope, 2 spectrum (HOME again) */
    uint8_t evbars;                      /* (1.2) Evolve's timing, HOME's ALGORITHM: 0 now and then on a phrase's
                                         * start, as before; 1..4 every 4, 8, 16, 32 bars. Global, as Tune (the
                                         * byte was spare: a save from 1.1 reads 0) */
    uint8_t light;                       /* (1.4.1) the screen: 0 dark (on black, as it was), 1 light (on white);
                                         * (packs) 2 as the piece is: a Saint light, a Sinner and the eight dark.
                                         * Global. (The byte was spare: a save from before reads 0) */
    uint8_t bank;                        /* factory bank 0; retained for layout compatibility */
    uint8_t rsv[14];                     /* room to grow */
    uint8_t slots[NPIECES][PROJECT_SLOT_BYTES];  /* losslessly packed scene memories, including variation */
} project_t;

extern project_t proj;

void project_defaults(void);
int project_load(void);                  /* 0 = loaded; else defaults are in place */
int project_save(void);                  /* 0 = saved and verified */
int project_slot_get(int i, slot_t *out);
int project_slot_put(int i, const slot_t *in);
uint32_t project_variant_get(int i);     /* UINT32_MAX if i is out of range */
int project_variant_set(int i, uint32_t variant);
void project_apply(void);                /* every value to the engine (boot, load) */
void project_activate(int transition, int seed);  /* enter the scene and apply its transition */
const char *piece_name(int i);
/* Factory scenes use bank 0. Pack byte APIs remain for link compatibility. */
extern uint8_t bank;
int pack_have(void);                     /* a pack is installed */
const char *pack_title(void);            /* its name ("": none) */
const uint8_t *pack_bytes(int *len);     /* reloads installed bytes; pointer valid until next project storage/pack operation */
int pack_install(const uint8_t *b, int len);   /* stores validated pack bytes for link compatibility; does not replace factory scenes */
int project_bank(int b);                 /* factory bank stays 0; retained for link compatibility */
int piece_empty(int b, int i);           /* (1.6) piece i of bank b (1: the pack's) is an empty place */
int piece_light(int i);                  /* piece i of the bank playing a Saint: the white screen */
int screen_light(void);                  /* the screen now: proj.light, or (2) as the piece playing is */
void piece_recipe(int i, int16_t *par, uint16_t *pool);   /* piece i's recipe, of the bank playing */
uint32_t proj_obj(void);                 /* first factory scene storage object */
void project_piece(int i);               /* the playing piece kept, piece i taken up as it was left */
void project_generate(uint32_t variant);    /* deterministic current-scene variation, preserving globals */
void project_piece_reset(void);          /* the playing piece back to its recipe */

void ui_init(void);
void ui_frame(void);
void ui_input_only(void);
int ui_dirty(void);
void ui_say(const char *a, const char *b);
#define UI_SPLASH_N 26                   /* the launch screen's frames (~1.4 s at 55 ms) */
void ui_splash(int f);                   /* frame f of the launch screen (the last: as it stays) */
