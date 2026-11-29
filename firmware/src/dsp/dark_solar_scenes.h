/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef FM1_DARK_SOLAR_SCENES_H
#define FM1_DARK_SOLAR_SCENES_H

static const int16_t SOLAR_HALL_RECIPE[] = {
    P_TEMPO,60, P_ROOT,0, P_MODE,MODE_HEX_MIN, P_CHORD,86, P_SEQ,18, P_SEQ2,12,
    P_SVOICE,4, P_S2VOICE,5, P_SEQLEN,9, P_SEQ2LEN,13, P_SCH0,24, P_SCH1,16,
    P_LEAD,68, P_LVOICE,9, P_LOCT,0, P_LATT,46, P_LTONE,37, P_LMEM,92, P_ORN,8, P_AIR,1,
    P_LDIN,0, P_MI3,4, P_ARC,24, P_CRACKLE,0, P_PHASER,0, P_CLOUD,0, P_ECHO,20, P_REVERB,45,
    P_DRREV,32, P_DRECHO,14, P_DACT,32, P_DGRIT,0, P_DDIST,38, P_DDRIFT,38, -1
};
enum { SOL_SINE, SOL_SAW, SOL_PULSE };
typedef struct {
    int8_t interval, dry_interval;
    uint8_t a, onset, octave_mask;
    float attack, level, pan, beat, cutoff;
    uint8_t dry, shade_start, shade_span;
    float shade_hz;
} solar_role_t;
typedef struct {
    uint8_t bank;
    int8_t interval;
    uint8_t start, end, attack, release;
} solar_event_t;
typedef struct { uint8_t start, end; } solar_lead_window_t;
typedef struct {
    const char *name;
    uint8_t b[6];
    float mix[6], width, tone, trim;
} solar_palette_t;
typedef struct {
    solar_role_t roles[6];
    const solar_event_t *events;
    const solar_palette_t *palettes;
    const solar_lead_window_t *lead_windows;
    uint8_t event_count, palette_count, lead_count, base_note, opening, first_return;
    uint8_t return_banks[6], return_count, motion_min, motion_spread;
    float max_gain, filter_base, filter_min, filter_max;
} solar_program_t;

/* Each palette sets the companion oscillator and blend of every pair. */
static const solar_palette_t HALL_PALETTES[] = {
    {"Vellum",{SOL_SAW,SOL_SINE,SOL_SAW,SOL_PULSE,SOL_SAW,SOL_SINE}, {.15f,.50f,.5f,.5f,.1f,.5f},.35f,1.00f,1.00f},
    {"Reed",  {SOL_PULSE,SOL_SAW,SOL_PULSE,SOL_SAW,SOL_SAW,SOL_PULSE}, {.42f,.27f,.5f,.5f,.1f,.5f},.26f,1.65f,1.12f},
    {"Ash",   {SOL_SAW,SOL_SAW,SOL_SAW,SOL_SAW,SOL_SAW,SOL_SAW}, {.53f,.43f,.5f,.5f,.1f,.5f},.35f,1.22f,1.10f},
    {"Glass", {SOL_SINE,SOL_SINE,SOL_SINE,SOL_SINE,SOL_SINE,SOL_SINE}, {.50f,.50f,.5f,.5f,.1f,.5f},.35f,1.80f,.94f},
    {"Hollow",{SOL_PULSE,SOL_PULSE,SOL_SINE,SOL_PULSE,SOL_PULSE,SOL_SINE}, {.68f,.43f,.5f,.5f,.1f,.5f},.50f,1.50f,1.04f}
};
static const solar_event_t HALL_EVENTS[] = {
    {2,15,18,41,9,9}, {3,22,41,70,7,12}, {2,14,53,88,2,8},
    {4,19,72,96,8,8}, {5,26,112,124,3,6}, {5,26,153,166,3,6}
};

static const solar_lead_window_t HALL_LEAD[] = {{41,88}};

/* Each authored program supplies at least one palette and at most six return banks.
 * Indexed by the Solar scene's ordinal. Attacks sustain the foundation.
 * Event banks hold the last written pitch across a gap or a private return. */
static const solar_program_t SOLAR_PROGRAMS[] = {
    {
        .roles = {
            {.interval=0,  .a=SOL_SINE,  .attack=3, .level=.220f, .cutoff=280},
            {.interval=7,  .a=SOL_SINE,  .attack=6, .level=.130f, .pan=-.08f, .cutoff=360},
            {.interval=15, .a=SOL_SAW,   .level=.100f, .pan=.18f, .beat=.12f, .cutoff=720,
             .dry=1, .dry_interval=14, .shade_start=18, .shade_span=23, .shade_hz=290},
            {.interval=22, .a=SOL_PULSE, .octave_mask=1, .level=.055f, .pan=.38f,  .cutoff=1100},
            {.interval=19, .a=SOL_SINE,  .octave_mask=2, .level=.025f, .pan=-.32f, .cutoff=900},
            {.interval=26, .a=SOL_SINE,  .octave_mask=4, .level=.018f, .pan=.12f,  .cutoff=1600}
        },
        .events=HALL_EVENTS, .event_count=sizeof HALL_EVENTS / sizeof HALL_EVENTS[0],
        .palettes=HALL_PALETTES, .palette_count=sizeof HALL_PALETTES / sizeof HALL_PALETTES[0],
        .base_note=36, .opening=180, .first_return=184, .return_banks={3,4,5}, .return_count=3,
        .lead_windows=HALL_LEAD, .lead_count=1, .motion_min=5, .motion_spread=18,
        .max_gain=.6f, .filter_base=1180, .filter_min=180, .filter_max=5400
    }
};
_Static_assert(sizeof SOLAR_PROGRAMS / sizeof SOLAR_PROGRAMS[0] == EN_NPIECES - EN_SOLAR_FIRST,
               "Every Solar scene needs a source program");
#endif
