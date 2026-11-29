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
    uint8_t interval, a;
    float mix, level, pan, beat, cutoff;
} solar_role_t;
typedef struct {
    uint8_t bank, interval, start, end, attack, release;
} solar_event_t;
static const solar_role_t HALL_ROLES[6] = {
    {0,  SOL_SINE, .15f,.220f,  0.0f,0,    280},
    {7,  SOL_SINE, .50f,.130f,-.08f,0,    360},
    {15, SOL_SAW,  .50f,.100f, .18f,.12f, 720},
    {22, SOL_PULSE,.50f,.055f, .38f,0,   1100},
    {19, SOL_SINE, .10f,.025f,-.32f,0,    900},
    {26, SOL_SINE, .50f,.018f, .12f,0,   1600}
};
/* Each palette changes the second oscillator of the same six pairs. The indexed
 * roles preserve their pitch, timing and independent phases through a change. */
typedef struct {
    const char *name;
    uint8_t b[6];
    float low_mix[2], width, tone, trim;
} solar_palette_t;
static const solar_palette_t SOLAR_PALETTES[5] = {
    {"Vellum",{SOL_SAW,SOL_SINE,SOL_SAW,SOL_PULSE,SOL_SAW,SOL_SINE}, {.15f,.50f},.35f,1.00f,1.00f},
    {"Reed",  {SOL_PULSE,SOL_SAW,SOL_PULSE,SOL_SAW,SOL_SAW,SOL_PULSE}, {.42f,.27f},.26f,1.65f,1.12f},
    {"Ash",   {SOL_SAW,SOL_SAW,SOL_SAW,SOL_SAW,SOL_SAW,SOL_SAW}, {.53f,.43f},.35f,1.22f,1.10f},
    {"Glass", {SOL_SINE,SOL_SINE,SOL_SINE,SOL_SINE,SOL_SINE,SOL_SINE}, {.50f,.50f},.35f,1.80f,.94f},
    {"Hollow",{SOL_PULSE,SOL_PULSE,SOL_SINE,SOL_PULSE,SOL_PULSE,SOL_SINE}, {.68f,.43f},.50f,1.50f,1.04f}
};

static const solar_event_t HALL_EVENTS[] = {
    {2,15,18,41,9,9}, {3,22,41,70,7,12}, {2,14,53,88,2,8},
    {4,19,72,96,8,8}, {5,26,112,124,3,6}, {5,26,153,166,3,6}
};
#endif
