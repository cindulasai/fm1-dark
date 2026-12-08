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
enum { SOL_CLASSIC, SOL_PRESSURE, SOL_REED, SOL_INTERFERENCE };
typedef struct {
    int8_t interval, dry_interval;
    uint8_t a, onset, octave_mask;
    float attack, level, pan, beat, cutoff, unison;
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
    const solar_role_t *roles;
    const solar_event_t *events;
    const solar_palette_t *palettes;
    const solar_lead_window_t *lead_windows;
    uint8_t event_count, palette_count, lead_count, base_note, opening, first_return;
    uint8_t return_banks[6], return_count, motion_min, motion_spread, topology;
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

/* Original scene scores. Fixed low pedals and asymmetric upper entries make the
 * pitch relationships legible; each scene has its own cadence and empty spans. */
static const solar_event_t SWITCHYARD_EVENTS[]={{2,10,11,28,4,8},{3,19,29,48,5,12},{2,7,52,69,4,10},{4,14,37,61,7,14},{5,24,71,84,5,8}};
static const solar_event_t QUARTZ_EVENTS[]={{2,1,24,47,6,10},{3,8,43,61,5,12},{4,19,71,92,8,14},{2,3,108,126,4,8}};
static const solar_event_t CONDUIT_EVENTS[]={{2,9,13,34,3,7},{3,16,44,57,6,8},{4,20,62,75,3,12},{5,7,86,103,5,9}};
static const solar_event_t PRISM_EVENTS[]={{2,11,18,44,8,11},{3,6,47,65,7,10},{4,18,69,87,8,14},{5,23,91,111,8,12}};
static const solar_event_t HUSK_EVENTS[]={{2,3,15,24,2,4},{3,10,35,43,2,4},{4,19,39,51,3,6},{5,7,70,82,3,7},{2,3,96,107,2,6}};
static const solar_event_t TRANSIT_EVENTS[]={{2,10,14,34,5,8},{3,7,36,56,5,12},{4,11,57,82,7,16},{5,23,81,102,7,14}};
static const solar_event_t CURRENT_EVENTS[]={{2,5,12,37,6,11},{3,11,33,54,8,12},{4,19,59,82,9,16},{5,7,90,111,8,13}};
static const solar_event_t VAST_EVENTS[]={{2,10,29,52,8,13},{3,13,48,76,10,18},{4,5,77,99,8,16},{5,19,100,121,8,16}};
static const solar_event_t EFFIGY_EVENTS[]={{2,10,19,34,3,8},{3,5,31,51,5,12},{4,17,57,69,3,7},{5,2,86,101,7,13}};
static const solar_event_t VOLTAGE_EVENTS[]={{2,9,27,58,8,14},{3,2,51,74,6,16},{4,10,64,92,5,12},{5,7,111,128,12,18}};
static const solar_event_t OCHRE_EVENTS[]={{2,7,14,31,4,8},{3,9,35,48,3,8},{4,14,41,48,2,5},{5,22,65,86,8,15}};
static const solar_event_t RELAY_EVENTS[]={{2,7,16,37,7,10},{3,3,40,57,7,11},{4,8,51,68,7,12},{5,19,85,108,10,16}};
static const solar_event_t PORCELAIN_EVENTS[]={{2,7,20,45,9,16},{3,14,39,62,11,16},{4,18,63,83,8,16},{5,11,89,112,11,16}};
static const solar_event_t BURIAL_EVENTS[]={{2,3,13,27,4,8},{3,7,29,46,4,10},{4,19,48,72,8,14},{5,10,79,99,5,14}};
static const solar_event_t WAKE_EVENTS[]={{2,10,21,39,10,15},{3,5,47,69,8,14},{4,7,72,96,10,17},{5,14,101,126,12,19}};

static const solar_lead_window_t HALL_LEAD[] = {{41,88}};
static const solar_role_t HALL_ROLES[6] = {
    {.interval=0,  .a=SOL_SINE,  .attack=3, .level=.220f, .cutoff=280, .unison=.075f},
    {.interval=7,  .a=SOL_SINE,  .attack=6, .level=.130f, .pan=-.08f, .cutoff=360, .unison=.075f},
    {.interval=15, .a=SOL_SAW,   .level=.100f, .pan=.18f, .beat=.12f, .cutoff=720,
     .dry=1, .dry_interval=14, .shade_start=18, .shade_span=23, .shade_hz=290, .unison=.075f},
    {.interval=22, .a=SOL_PULSE, .octave_mask=1, .level=.055f, .pan=.38f,  .cutoff=1100, .unison=.075f},
    {.interval=19, .a=SOL_SINE,  .octave_mask=2, .level=.025f, .pan=-.32f, .cutoff=900, .unison=.075f},
    {.interval=26, .a=SOL_SINE,  .octave_mask=4, .level=.018f, .pan=.12f,  .cutoff=1600, .unison=.075f}
};

/* Each authored program supplies at least one palette and at most six return banks.
 * Indexed by the Solar scene's ordinal. Attacks sustain the foundation.
 * Event banks hold the last written pitch across a gap or a private return. */
static const solar_event_t DARK_SCORE_48[] = {
    {2, 12, 8, 21, 4, 5},
    {4, 15, 19, 35, 4, 9},
    {2, 10, 27, 43, 5, 10},
    {5, 24, 53, 66, 8, 10},
};

static const solar_event_t DARK_SCORE_49[] = {
    {2, 6, 2, 9, 1, 2},
    {3, 18, 6, 16, 2, 4},
    {2, 3, 17, 22, 1, 2},
    {4, 22, 26, 41, 3, 7},
};

static const solar_event_t DARK_SCORE_50[] = {
    {2, 13, 3, 21, 4, 7},
    {3, 20, 10, 35, 8, 8},
    {4, 19, 30, 49, 8, 9},
    {5, 24, 47, 67, 8, 10},
};

static const solar_event_t DARK_SCORE_51[] = {
    {2, 11, 1, 13, 1, 4},
    {4, 18, 6, 17, 3, 3},
    {3, 9, 15, 29, 2, 5},
    {5, 23, 31, 49, 6, 7},
};

static const solar_event_t DARK_SCORE_52[] = {
    {2, 8, 5, 28, 9, 8},
    {3, 15, 11, 39, 10, 12},
    {2, 7, 36, 52, 5, 7},
    {4, 19, 51, 75, 8, 12},
};

static const solar_event_t DARK_SCORE_53[] = {
    {3, 21, 4, 27, 5, 8},
    {2, 9, 7, 22, 5, 6},
    {4, 14, 20, 43, 7, 10},
    {5, 29, 35, 57, 8, 11},
};

static const solar_event_t DARK_SCORE_54[] = {
    {2, 10, 2, 12, 2, 6},
    {3, 14, 9, 19, 2, 5},
    {2, 5, 24, 30, 1, 3},
    {5, 24, 36, 52, 4, 10},
};

static const solar_event_t DARK_SCORE_55[] = {
    {2, 16, 6, 26, 7, 7},
    {3, 21, 15, 34, 6, 7},
    {4, 22, 24, 55, 10, 10},
    {5, 28, 48, 73, 10, 12},
};

/* The shape of each reply is independent from the opening score below it. */
static const solar_event_t DEEP_EVENTS_56[] = {{2,1,13,31,8,9},{4,19,28,54,10,12},{3,13,61,89,9,17},{5,24,103,123,7,12}};
static const solar_lead_window_t DEEP_LEAD_56[] = {{8,26},{56,81},{99,121}};
static const solar_event_t DEEP_EVENTS_57[] = {{2,14,7,17,3,5},{3,10,19,38,7,10},{2,9,53,69,5,9},{4,21,58,84,9,15},{5,17,91,116,8,12}};
static const solar_lead_window_t DEEP_LEAD_57[] = {{6,30},{43,62},{80,111}};
static const solar_event_t DEEP_EVENTS_58[] = {{4,24,17,49,11,19},{2,8,34,57,6,13},{3,15,69,98,13,12},{5,19,102,126,9,14}};
static const solar_lead_window_t DEEP_LEAD_58[] = {{19,44},{56,77},{101,126}};
static const solar_event_t DEEP_EVENTS_59[] = {{3,7,13,37,8,12},{2,10,54,76,9,13},{3,19,78,104,10,15},{4,17,109,139,11,16},{5,24,146,163,8,10}};
static const solar_lead_window_t DEEP_LEAD_59[] = {{7,23},{45,67},{109,137}};
static const solar_event_t DEEP_EVENTS_60[] = {{2,3,5,19,3,8},{3,14,19,41,6,9},{4,22,28,61,12,20},{2,10,52,76,8,14},{5,24,104,130,10,16}};
static const solar_lead_window_t DEEP_LEAD_60[] = {{10,37},{49,74},{94,120}};
static const solar_event_t DEEP_EVENTS_61[] = {{2,6,7,22,4,7},{4,18,20,49,11,14},{3,11,34,54,6,8},{2,7,65,84,7,12},{5,26,97,117,8,9}};
static const solar_lead_window_t DEEP_LEAD_61[] = {{4,22},{34,55},{86,110}};
static const solar_event_t DEEP_EVENTS_62[] = {{2,8,11,40,12,14},{4,19,22,55,13,17},{3,13,59,72,4,7},{2,7,81,112,11,15},{5,24,119,143,10,14}};
static const solar_lead_window_t DEEP_LEAD_62[] = {{7,31},{45,69},{95,130}};
static const solar_event_t DEEP_EVENTS_63[] = {{2,10,9,26,5,8},{3,14,31,57,8,13},{4,20,42,83,17,17},{5,24,96,117,9,12}};
static const solar_lead_window_t DEEP_LEAD_63[] = {{10,34},{46,76},{87,114}};
static const solar_event_t DEEP_EVENTS_64[] = {{4,24,16,33,6,8},{2,5,26,57,10,14},{3,19,38,65,9,12},{2,10,84,105,8,11},{5,27,117,148,12,17}};
static const solar_lead_window_t DEEP_LEAD_64[] = {{12,37},{54,77},{108,142}};
static const solar_event_t DEEP_EVENTS_65[] = {{2,3,6,24,5,9},{3,15,24,48,7,11},{4,21,39,66,11,12},{2,10,59,81,7,12},{5,24,94,120,9,13}};
static const solar_lead_window_t DEEP_LEAD_65[] = {{5,24},{32,56},{68,98}};
static const solar_event_t DEEP_EVENTS_66[] = {{3,10,8,29,8,10},{2,4,22,37,5,8},{4,17,42,67,9,14},{3,22,75,100,9,13},{5,24,117,138,8,12}};
static const solar_lead_window_t DEEP_LEAD_66[] = {{8,31},{44,70},{91,128}};
static const solar_event_t DEEP_EVENTS_67[] = {{2,15,15,36,9,9},{5,24,39,67,9,15},{3,19,69,102,11,18},{4,22,126,154,11,16}};
static const solar_lead_window_t DEEP_LEAD_67[] = {{12,38},{58,82},{113,146}};
static const solar_event_t DEEP_EVENTS_68[] = {{3,11,7,16,2,4},{2,6,15,29,4,7},{4,18,29,62,9,15},{3,14,74,85,3,6},{5,23,93,117,8,13}};
static const solar_lead_window_t DEEP_LEAD_68[] = {{4,22},{35,60},{79,107}};
static const solar_event_t DEEP_EVENTS_69[] = {{2,3,9,20,3,5},{4,18,18,48,11,13},{3,22,45,64,6,9},{2,7,76,98,7,13},{5,24,115,132,5,10}};
static const solar_lead_window_t DEEP_LEAD_69[] = {{7,27},{40,69},{96,124}};
static const solar_event_t DEEP_EVENTS_70[] = {{2,9,12,36,6,11},{4,21,28,51,9,14},{3,15,52,70,6,9},{2,10,73,99,9,13},{5,24,108,132,10,12}};
static const solar_lead_window_t DEEP_LEAD_70[] = {{7,26},{38,69},{90,122}};
static const solar_event_t DEEP_EVENTS_71[] = {{3,13,15,34,5,9},{2,8,38,61,8,11},{4,19,49,82,12,17},{3,17,96,109,4,7},{5,24,121,151,9,14}};
static const solar_lead_window_t DEEP_LEAD_71[] = {{13,44},{56,83},{110,141}};
static const solar_event_t DEEP_EVENTS_72[] = {{2,10,6,19,3,5},{3,16,17,31,3,7},{4,21,35,56,7,9},{2,14,53,76,5,12},{5,24,86,105,6,10}};
static const solar_lead_window_t DEEP_LEAD_72[] = {{4,24},{35,61},{70,95}};
static const solar_event_t DEEP_EVENTS_73[] = {{4,24,18,55,15,17},{2,8,42,69,10,14},{3,22,72,104,12,16},{5,26,127,154,10,15},{2,7,154,175,7,13}};
static const solar_lead_window_t DEEP_LEAD_73[] = {{11,42},{59,85},{115,151}};

static const solar_program_t SOLAR_PROGRAMS[] = {
    {
        .roles = HALL_ROLES,
        .events=HALL_EVENTS, .event_count=sizeof HALL_EVENTS / sizeof HALL_EVENTS[0],
        .palettes=HALL_PALETTES, .palette_count=sizeof HALL_PALETTES / sizeof HALL_PALETTES[0],
        .base_note=36, .opening=180, .first_return=184, .return_banks={3,4,5}, .return_count=3,
        .lead_windows=HALL_LEAD, .lead_count=1, .motion_min=5, .motion_spread=18,
        .max_gain=.6f, .filter_base=1180, .filter_min=180, .filter_max=5400
    },
#define SOLAR_ROLE(i_,d_,wave_,on_,oct_,attack_,level_,pan_,beat_,cutoff_) \
    {.interval=i_,.dry_interval=d_,.a=wave_,.onset=on_,.octave_mask=oct_,.attack=attack_, \
     .level=level_,.pan=pan_,.beat=beat_,.cutoff=cutoff_,.unison=.075f}
#define SOLAR_ROLESET(...) ((const solar_role_t[6]){__VA_ARGS__})
#define SOLAR_PROGRAM(ev,roles_,count_,opening_,first_,motion_,spread_,base_,max_,fb_,fmin_,fmax_) \
    { .roles=roles_, .events=ev, .event_count=count_, .palettes=HALL_PALETTES, .palette_count=5, \
      .base_note=base_, .opening=opening_, .first_return=first_, .return_banks={2,3,4,5}, .return_count=4, \
      .motion_min=motion_, .motion_spread=spread_, .max_gain=max_, .filter_base=fb_, .filter_min=fmin_, .filter_max=fmax_ }
    SOLAR_PROGRAM(SWITCHYARD_EVENTS,SOLAR_ROLESET(SOLAR_ROLE(0,0,SOL_SINE,0,0,5,.215f,0,0,330),SOLAR_ROLE(7,0,SOL_SAW,0,0,8,.140f,-.08f,0,430),SOLAR_ROLE(10,0,SOL_SAW,0,0,0,.074f,.16f,.31f,740),SOLAR_ROLE(19,0,SOL_PULSE,0,0,0,.044f,.36f,0,1110),SOLAR_ROLE(14,0,SOL_SINE,0,0,0,.028f,-.34f,0,920),SOLAR_ROLE(24,0,SOL_SINE,0,0,0,.016f,.12f,0,1510)),5,104,108,6,15,36,.53f,1260,200,5200),
    SOLAR_PROGRAM(QUARTZ_EVENTS,SOLAR_ROLESET(SOLAR_ROLE(0,0,SOL_SINE,0,0,8,.225f,0,0,270),SOLAR_ROLE(7,0,SOL_SINE,0,0,10,.132f,-.06f,0,350),SOLAR_ROLE(1,0,SOL_PULSE,0,0,0,.068f,.16f,.07f,510),SOLAR_ROLE(8,0,SOL_PULSE,0,0,0,.048f,.34f,0,930),SOLAR_ROLE(19,0,SOL_SINE,0,0,0,.027f,-.28f,0,1220),SOLAR_ROLE(3,0,SOL_SINE,0,0,0,.015f,.28f,0,1600)),4,132,136,8,18,36,.49f,940,160,4300),
    SOLAR_PROGRAM(CONDUIT_EVENTS,SOLAR_ROLESET(SOLAR_ROLE(0,0,SOL_SAW,0,0,4,.205f,0,0,300),SOLAR_ROLE(7,0,SOL_SINE,0,0,7,.125f,-.05f,0,390),SOLAR_ROLE(9,0,SOL_PULSE,0,0,0,.073f,.12f,.43f,720),SOLAR_ROLE(16,0,SOL_SAW,0,0,0,.052f,.34f,0,1040),SOLAR_ROLE(20,0,SOL_PULSE,0,0,0,.024f,-.35f,0,1320),SOLAR_ROLE(7,0,SOL_SINE,0,0,0,.014f,.18f,0,1580)),4,110,114,4,13,36,.56f,1340,210,5600),
    SOLAR_PROGRAM(PRISM_EVENTS,SOLAR_ROLESET(SOLAR_ROLE(0,0,SOL_SINE,0,0,9,.195f,0,0,340),SOLAR_ROLE(7,0,SOL_SAW,0,0,10,.128f,-.07f,0,460),SOLAR_ROLE(11,0,SOL_SINE,0,0,0,.064f,.23f,.19f,870),SOLAR_ROLE(6,0,SOL_PULSE,0,0,0,.040f,-.26f,0,1210),SOLAR_ROLE(18,0,SOL_SAW,0,0,0,.028f,.37f,0,1480),SOLAR_ROLE(23,0,SOL_SINE,0,0,0,.016f,-.12f,0,1840)),4,116,120,7,16,36,.52f,1480,190,6100),
    SOLAR_PROGRAM(HUSK_EVENTS,SOLAR_ROLESET(SOLAR_ROLE(0,0,SOL_SINE,0,0,5,.216f,0,0,310),SOLAR_ROLE(7,0,SOL_SAW,0,0,8,.122f,-.05f,0,405),SOLAR_ROLE(3,0,SOL_PULSE,0,0,0,.058f,.21f,.58f,890),SOLAR_ROLE(10,0,SOL_SINE,0,0,0,.049f,-.17f,0,1150),SOLAR_ROLE(19,0,SOL_PULSE,0,0,0,.031f,.36f,0,1570),SOLAR_ROLE(7,0,SOL_SINE,0,0,0,.015f,-.31f,0,1840)),5,112,116,5,15,36,.51f,1210,180,5400),
    SOLAR_PROGRAM(TRANSIT_EVENTS,SOLAR_ROLESET(SOLAR_ROLE(0,0,SOL_SINE,0,0,6,.208f,0,0,315),SOLAR_ROLE(7,0,SOL_SAW,0,0,9,.126f,-.06f,0,420),SOLAR_ROLE(10,0,SOL_PULSE,0,0,0,.064f,.18f,.23f,790),SOLAR_ROLE(7,0,SOL_SINE,0,0,0,.044f,.35f,0,1120),SOLAR_ROLE(11,0,SOL_SAW,0,0,0,.029f,-.33f,0,1470),SOLAR_ROLE(23,0,SOL_SINE,0,0,0,.014f,.21f,0,1800)),4,112,116,6,18,36,.52f,1300,190,5700),
    SOLAR_PROGRAM(CURRENT_EVENTS,SOLAR_ROLESET(SOLAR_ROLE(0,0,SOL_SINE,0,0,7,.215f,0,0,295),SOLAR_ROLE(7,0,SOL_SAW,0,0,9,.13f,-.04f,0,380),SOLAR_ROLE(5,0,SOL_SAW,0,0,0,.067f,.17f,.16f,710),SOLAR_ROLE(9,0,SOL_SINE,0,0,0,.046f,.35f,0,1060),SOLAR_ROLE(10,0,SOL_PULSE,0,0,0,.026f,-.28f,0,1390),SOLAR_ROLE(19,0,SOL_SINE,0,0,0,.015f,.22f,0,1710)),4,124,128,7,17,36,.53f,1120,170,5100),
    SOLAR_PROGRAM(VAST_EVENTS,SOLAR_ROLESET(SOLAR_ROLE(0,0,SOL_SINE,0,0,12,.230f,0,0,240),SOLAR_ROLE(7,0,SOL_SINE,0,0,14,.13f,-.05f,0,310),SOLAR_ROLE(10,0,SOL_SAW,0,0,0,.059f,.12f,.09f,590),SOLAR_ROLE(13,0,SOL_SINE,0,0,0,.041f,.30f,0,890),SOLAR_ROLE(5,0,SOL_SINE,0,0,0,.023f,-.29f,0,1180),SOLAR_ROLE(19,0,SOL_SINE,0,0,0,.013f,.24f,0,1500)),4,126,130,9,20,36,.49f,890,130,3900),
    SOLAR_PROGRAM(EFFIGY_EVENTS,SOLAR_ROLESET(SOLAR_ROLE(0,0,SOL_SINE,0,0,6,.210f,0,0,300),SOLAR_ROLE(7,0,SOL_SINE,0,0,9,.125f,-.05f,0,395),SOLAR_ROLE(10,0,SOL_PULSE,0,0,0,.062f,.16f,.37f,730),SOLAR_ROLE(5,0,SOL_SINE,0,0,0,.044f,.33f,0,1080),SOLAR_ROLE(17,0,SOL_SAW,0,0,0,.024f,-.35f,0,1430),SOLAR_ROLE(2,0,SOL_SINE,0,0,0,.014f,.21f,0,1760)),4,104,108,6,18,36,.53f,1180,170,5200),
    SOLAR_PROGRAM(VOLTAGE_EVENTS,SOLAR_ROLESET(SOLAR_ROLE(0,0,SOL_SAW,0,0,8,.225f,0,0,220),SOLAR_ROLE(7,0,SOL_SINE,0,0,10,.128f,-.04f,0,310),SOLAR_ROLE(9,0,SOL_SINE,0,0,0,.064f,.12f,.11f,580),SOLAR_ROLE(2,0,SOL_PULSE,0,0,0,.042f,.30f,0,910),SOLAR_ROLE(19,0,SOL_SAW,0,0,0,.022f,-.31f,0,1190),SOLAR_ROLE(7,0,SOL_SINE,0,0,0,.012f,.22f,0,1460)),4,142,146,8,20,36,.48f,850,120,3900),
    SOLAR_PROGRAM(OCHRE_EVENTS,SOLAR_ROLESET(SOLAR_ROLE(0,0,SOL_SINE,0,0,6,.208f,0,0,315),SOLAR_ROLE(7,0,SOL_SINE,0,0,9,.126f,-.05f,0,420),SOLAR_ROLE(9,0,SOL_SAW,0,0,0,.060f,.12f,.29f,770),SOLAR_ROLE(5,0,SOL_PULSE,0,0,0,.047f,-.23f,0,1160),SOLAR_ROLE(14,0,SOL_SINE,0,0,0,.029f,.34f,0,1490),SOLAR_ROLE(22,0,SOL_SINE,0,0,0,.015f,-.16f,0,1800)),4,100,104,5,18,36,.51f,1220,180,5500),
    SOLAR_PROGRAM(RELAY_EVENTS,SOLAR_ROLESET(SOLAR_ROLE(0,0,SOL_SINE,0,0,8,.218f,0,0,290),SOLAR_ROLE(7,0,SOL_SAW,0,0,10,.130f,-.05f,0,390),SOLAR_ROLE(7,0,SOL_PULSE,0,0,0,.058f,.18f,.14f,720),SOLAR_ROLE(3,0,SOL_SINE,0,0,0,.049f,-.19f,0,990),SOLAR_ROLE(8,0,SOL_SAW,0,0,0,.030f,.31f,0,1290),SOLAR_ROLE(19,0,SOL_SINE,0,0,0,.016f,-.28f,0,1650)),4,118,122,7,17,36,.50f,1120,160,5000),
    SOLAR_PROGRAM(PORCELAIN_EVENTS,SOLAR_ROLESET(SOLAR_ROLE(0,0,SOL_SINE,0,0,9,.194f,0,0,420),SOLAR_ROLE(7,0,SOL_SINE,0,0,11,.114f,-.05f,0,560),SOLAR_ROLE(2,0,SOL_SINE,0,0,0,.056f,.12f,.64f,940),SOLAR_ROLE(7,0,SOL_PULSE,0,0,0,.038f,.32f,0,1380),SOLAR_ROLE(18,0,SOL_SINE,0,0,0,.023f,-.30f,0,1760),SOLAR_ROLE(11,0,SOL_SINE,0,0,0,.012f,.22f,0,2140)),4,126,130,10,19,48,.47f,1760,220,6500),
    SOLAR_PROGRAM(BURIAL_EVENTS,SOLAR_ROLESET(SOLAR_ROLE(0,0,SOL_SINE,0,0,6,.219f,0,0,260),SOLAR_ROLE(7,0,SOL_SAW,0,0,8,.133f,-.05f,0,350),SOLAR_ROLE(3,0,SOL_SAW,0,0,0,.064f,.16f,.41f,680),SOLAR_ROLE(7,0,SOL_PULSE,0,0,0,.045f,.34f,0,1020),SOLAR_ROLE(19,0,SOL_SINE,0,0,0,.026f,-.32f,0,1340),SOLAR_ROLE(10,0,SOL_SINE,0,0,0,.014f,.20f,0,1680)),4,108,112,6,17,36,.53f,1110,160,5100),
    SOLAR_PROGRAM(WAKE_EVENTS,SOLAR_ROLESET(SOLAR_ROLE(0,0,SOL_SINE,0,0,10,.210f,0,0,300),SOLAR_ROLE(7,0,SOL_SAW,0,0,12,.126f,-.06f,0,405),SOLAR_ROLE(10,0,SOL_SINE,0,0,0,.062f,.14f,.08f,720),SOLAR_ROLE(5,0,SOL_PULSE,0,0,0,.043f,.31f,0,1080),SOLAR_ROLE(7,0,SOL_SAW,0,0,0,.027f,-.33f,0,1410),SOLAR_ROLE(14,0,SOL_SINE,0,0,0,.014f,.20f,0,1740)),4,136,140,10,20,36,.49f,1080,150,5000),
    SOLAR_PROGRAM(DARK_SCORE_48, SOLAR_ROLESET(
        SOLAR_ROLE(0,0,SOL_SINE,0,0,2,0.270f,0.000f,0.020f,186),
        SOLAR_ROLE(12,0,SOL_SINE,0,0,6,0.130f,0.080f,0.120f,280),
        SOLAR_ROLE(12,0,SOL_SAW,0,0,0,0.092f,0.270f,0.190f,920),
        SOLAR_ROLE(12,0,SOL_PULSE,0,0,0,0.069f,-0.350f,0.130f,1270),
        SOLAR_ROLE(15,0,SOL_SINE,0,0,0,0.045f,0.430f,0.050f,1450),
        SOLAR_ROLE(24,0,SOL_SAW,0,0,0,0.035f,-0.450f,0.210f,1660)),
        4,76,80,4,9,24,.58f,1052,150,5300),
    SOLAR_PROGRAM(DARK_SCORE_49, SOLAR_ROLESET(
        SOLAR_ROLE(0,0,SOL_PULSE,0,0,1,0.240f,0.000f,0.410f,840),
        SOLAR_ROLE(6,0,SOL_SAW,0,0,2,0.150f,-0.120f,0.660f,920),
        SOLAR_ROLE(6,0,SOL_SAW,0,0,0,0.092f,0.270f,0.190f,920),
        SOLAR_ROLE(18,0,SOL_PULSE,0,0,0,0.069f,-0.350f,0.130f,1270),
        SOLAR_ROLE(22,0,SOL_SINE,0,0,0,0.045f,0.430f,0.050f,1450),
        SOLAR_ROLE(12,0,SOL_SAW,0,0,0,0.035f,-0.450f,0.210f,1660)),
        4,51,55,5,10,36,.58f,1844,150,5300),
    SOLAR_PROGRAM(DARK_SCORE_50, SOLAR_ROLESET(
        SOLAR_ROLE(0,0,SOL_SINE,0,0,4,0.200f,-0.080f,0.060f,412),
        SOLAR_ROLE(7,0,SOL_PULSE,0,0,7,0.150f,0.240f,0.280f,690),
        SOLAR_ROLE(13,0,SOL_SAW,0,0,0,0.092f,0.270f,0.190f,920),
        SOLAR_ROLE(20,0,SOL_PULSE,0,0,0,0.069f,-0.350f,0.130f,1270),
        SOLAR_ROLE(19,0,SOL_SINE,0,0,0,0.045f,0.430f,0.050f,1450),
        SOLAR_ROLE(24,0,SOL_SAW,0,0,0,0.035f,-0.450f,0.210f,1660)),
        4,77,81,6,11,48,.58f,1304,150,5300),
    SOLAR_PROGRAM(DARK_SCORE_51, SOLAR_ROLESET(
        SOLAR_ROLE(0,0,SOL_SAW,0,0,1,0.220f,0.000f,0.270f,1170),
        SOLAR_ROLE(11,0,SOL_SAW,0,0,3,0.150f,0.140f,0.340f,1310),
        SOLAR_ROLE(11,0,SOL_SAW,0,0,0,0.092f,0.270f,0.190f,920),
        SOLAR_ROLE(9,0,SOL_PULSE,0,0,0,0.069f,-0.350f,0.130f,1270),
        SOLAR_ROLE(18,0,SOL_SINE,0,0,0,0.045f,0.430f,0.050f,1450),
        SOLAR_ROLE(23,0,SOL_SAW,0,0,0,0.035f,-0.450f,0.210f,1660)),
        4,59,63,7,12,36,.58f,1790,150,5300),
    SOLAR_PROGRAM(DARK_SCORE_52, SOLAR_ROLESET(
        SOLAR_ROLE(0,0,SOL_SINE,0,0,7,0.230f,0.000f,0.060f,272),
        SOLAR_ROLE(8,0,SOL_PULSE,2,0,6,0.120f,-0.210f,0.080f,415),
        SOLAR_ROLE(8,0,SOL_SAW,0,0,0,0.092f,0.270f,0.190f,920),
        SOLAR_ROLE(15,0,SOL_PULSE,0,0,0,0.069f,-0.350f,0.130f,1270),
        SOLAR_ROLE(19,0,SOL_SINE,0,0,0,0.045f,0.430f,0.050f,1450),
        SOLAR_ROLE(12,0,SOL_SAW,0,0,0,0.035f,-0.450f,0.210f,1660)),
        4,85,89,8,13,36,.58f,1196,150,5300),
    SOLAR_PROGRAM(DARK_SCORE_53, SOLAR_ROLESET(
        SOLAR_ROLE(0,0,SOL_SAW,0,0,3,0.220f,-0.090f,0.310f,618),
        SOLAR_ROLE(5,0,SOL_PULSE,1,0,4,0.140f,0.270f,0.720f,880),
        SOLAR_ROLE(9,0,SOL_SAW,0,0,0,0.092f,0.270f,0.190f,920),
        SOLAR_ROLE(21,0,SOL_PULSE,0,0,0,0.069f,-0.350f,0.130f,1270),
        SOLAR_ROLE(14,0,SOL_SINE,0,0,0,0.045f,0.430f,0.050f,1450),
        SOLAR_ROLE(29,0,SOL_SAW,0,0,0,0.035f,-0.450f,0.210f,1660)),
        4,67,71,4,14,36,.58f,1448,150,5300),
    SOLAR_PROGRAM(DARK_SCORE_54, SOLAR_ROLESET(
        SOLAR_ROLE(0,0,SOL_PULSE,0,0,2,0.210f,0.000f,0.160f,488),
        SOLAR_ROLE(12,0,SOL_SINE,1,0,5,0.110f,0.100f,0.280f,705),
        SOLAR_ROLE(10,0,SOL_SAW,0,0,0,0.092f,0.270f,0.190f,920),
        SOLAR_ROLE(14,0,SOL_PULSE,0,0,0,0.069f,-0.350f,0.130f,1270),
        SOLAR_ROLE(12,0,SOL_SINE,0,0,0,0.045f,0.430f,0.050f,1450),
        SOLAR_ROLE(24,0,SOL_SAW,0,0,0,0.035f,-0.450f,0.210f,1660)),
        4,62,66,5,15,48,.58f,1376,150,5300),
    SOLAR_PROGRAM(DARK_SCORE_55, SOLAR_ROLESET(
        SOLAR_ROLE(0,0,SOL_SAW,0,0,5,0.240f,0.000f,0.090f,300),
        SOLAR_ROLE(7,0,SOL_SINE,0,0,8,0.150f,-0.130f,0.160f,550),
        SOLAR_ROLE(16,0,SOL_SAW,0,0,0,0.092f,0.270f,0.190f,920),
        SOLAR_ROLE(21,0,SOL_PULSE,0,0,0,0.069f,-0.350f,0.130f,1270),
        SOLAR_ROLE(22,0,SOL_SINE,0,0,0,0.045f,0.430f,0.050f,1450),
        SOLAR_ROLE(28,0,SOL_SAW,0,0,0,0.035f,-0.450f,0.210f,1660)),
        4,83,87,6,16,24,.58f,1268,150,5300),
#define DEEP_PROGRAM(id,kind,base_,opening_,first_,motion_,spread_,cut_,roles_) \
    { .roles=roles_, .events=DEEP_EVENTS_##id, .event_count=sizeof DEEP_EVENTS_##id / sizeof *DEEP_EVENTS_##id, \
      .lead_windows=DEEP_LEAD_##id, .lead_count=sizeof DEEP_LEAD_##id / sizeof *DEEP_LEAD_##id, \
      .palettes=HALL_PALETTES, .palette_count=5, .base_note=base_, .opening=opening_, .first_return=first_, \
      .return_banks={2,3,4,5}, .return_count=4, .motion_min=motion_, .motion_spread=spread_, .topology=SOL_##kind, \
      .max_gain=.54f, .filter_base=cut_, .filter_min=150, .filter_max=4600 }
    DEEP_PROGRAM(56, PRESSURE, 24,130,142,7,14,700, SOLAR_ROLESET(
        SOLAR_ROLE(0,0,SOL_SINE,0,0,7,.25f,0,0.11f,260),
        SOLAR_ROLE(7,0,SOL_SINE,1,0,19,.14f,0.12f,0.05f,520),
        SOLAR_ROLE(1,0,SOL_SINE,0,0,0,.108f,-0.21f,0.18f,660),
        SOLAR_ROLE(13,0,SOL_PULSE,0,0,0,.072f,0.21f,0.13f,890),
        SOLAR_ROLE(19,0,SOL_SINE,0,2,0,.048f,-0.28f,0.07f,1050),
        SOLAR_ROLE(24,0,SOL_SAW,0,4,0,.035f,0.26f,0.09f,1340))),
    DEEP_PROGRAM(57, PRESSURE, 24,123,131,5,17,840, SOLAR_ROLESET(
        SOLAR_ROLE(0,0,SOL_SINE,0,0,4,.25f,0,0.33f,330),
        SOLAR_ROLE(9,0,SOL_SINE,2,0,12,.14f,-0.13f,0.16f,590),
        SOLAR_ROLE(14,0,SOL_SINE,0,0,0,.108f,0.24f,0.53f,730),
        SOLAR_ROLE(10,0,SOL_PULSE,0,0,0,.072f,-0.24f,0.39f,960),
        SOLAR_ROLE(21,0,SOL_SINE,0,2,0,.048f,0.32f,0.20f,1120),
        SOLAR_ROLE(17,0,SOL_SAW,0,4,0,.035f,-0.29f,0.26f,1410))),
    DEEP_PROGRAM(58, PRESSURE, 24,134,151,8,15,940, SOLAR_ROLESET(
        SOLAR_ROLE(0,0,SOL_SINE,0,0,9,.25f,0,0.18f,380),
        SOLAR_ROLE(12,0,SOL_SINE,3,0,16,.14f,0.18f,0.08f,640),
        SOLAR_ROLE(8,0,SOL_SINE,0,0,0,.108f,-0.32f,0.29f,780),
        SOLAR_ROLE(15,0,SOL_PULSE,0,0,0,.072f,0.32f,0.21f,1010),
        SOLAR_ROLE(24,0,SOL_SINE,0,2,0,.048f,-0.43f,0.11f,1170),
        SOLAR_ROLE(19,0,SOL_SAW,0,4,0,.035f,0.39f,0.14f,1460))),
    DEEP_PROGRAM(59, PRESSURE, 24,172,185,9,16,610, SOLAR_ROLESET(
        SOLAR_ROLE(0,0,SOL_SINE,0,0,11,.25f,0,0.23f,215),
        SOLAR_ROLE(0,0,SOL_SINE,1,0,6,.14f,-0.18f,0.11f,475),
        SOLAR_ROLE(10,0,SOL_SINE,0,0,0,.108f,0.32f,0.37f,615),
        SOLAR_ROLE(7,0,SOL_PULSE,0,0,0,.072f,-0.32f,0.27f,845),
        SOLAR_ROLE(17,0,SOL_SINE,0,2,0,.048f,0.43f,0.14f,1005),
        SOLAR_ROLE(24,0,SOL_SAW,0,4,0,.035f,-0.39f,0.18f,1295))),
    DEEP_PROGRAM(60, PRESSURE, 24,140,154,6,20,860, SOLAR_ROLESET(
        SOLAR_ROLE(0,0,SOL_SINE,0,0,5,.25f,0,0.52f,340),
        SOLAR_ROLE(5,0,SOL_SINE,2,0,17,.14f,0.21f,0.24f,600),
        SOLAR_ROLE(3,0,SOL_SINE,0,0,0,.108f,-0.38f,0.83f,740),
        SOLAR_ROLE(14,0,SOL_PULSE,0,0,0,.072f,0.38f,0.61f,970),
        SOLAR_ROLE(22,0,SOL_SINE,0,2,0,.048f,-0.51f,0.31f,1130),
        SOLAR_ROLE(24,0,SOL_SAW,0,4,0,.035f,0.46f,0.42f,1420))),
    DEEP_PROGRAM(61, PRESSURE, 24,123,140,7,18,1020, SOLAR_ROLESET(
        SOLAR_ROLE(0,0,SOL_SINE,0,0,4,.25f,0,0.38f,420),
        SOLAR_ROLE(7,0,SOL_SINE,3,0,11,.14f,-0.12f,0.18f,680),
        SOLAR_ROLE(6,0,SOL_SINE,0,0,0,.108f,0.21f,0.61f,820),
        SOLAR_ROLE(11,0,SOL_PULSE,0,0,0,.072f,-0.21f,0.45f,1050),
        SOLAR_ROLE(18,0,SOL_SINE,0,2,0,.048f,0.28f,0.23f,1210),
        SOLAR_ROLE(26,0,SOL_SAW,0,4,0,.035f,-0.26f,0.30f,1500))),
    DEEP_PROGRAM(62, REED, 36,151,165,9,17,910, SOLAR_ROLESET(
        SOLAR_ROLE(0,0,SOL_SINE,0,0,8,.25f,0,0.11f,365),
        SOLAR_ROLE(5,0,SOL_PULSE,1,0,18,.14f,0.12f,0.05f,625),
        SOLAR_ROLE(8,0,SOL_PULSE,0,0,0,.108f,-0.21f,0.18f,765),
        SOLAR_ROLE(13,0,SOL_PULSE,0,0,0,.072f,0.21f,0.13f,995),
        SOLAR_ROLE(19,0,SOL_SINE,0,2,0,.048f,-0.28f,0.07f,1155),
        SOLAR_ROLE(24,0,SOL_SAW,0,4,0,.035f,0.26f,0.09f,1445))),
    DEEP_PROGRAM(63, REED, 36,126,137,6,18,1050, SOLAR_ROLESET(
        SOLAR_ROLE(0,0,SOL_SINE,0,0,5,.25f,0,0.33f,435),
        SOLAR_ROLE(8,0,SOL_PULSE,2,0,15,.14f,-0.13f,0.16f,695),
        SOLAR_ROLE(10,0,SOL_PULSE,0,0,0,.108f,0.24f,0.53f,835),
        SOLAR_ROLE(14,0,SOL_PULSE,0,0,0,.072f,-0.24f,0.39f,1065),
        SOLAR_ROLE(20,0,SOL_SINE,0,2,0,.048f,0.32f,0.20f,1225),
        SOLAR_ROLE(24,0,SOL_SAW,0,4,0,.035f,-0.29f,0.26f,1515))),
    DEEP_PROGRAM(64, REED, 24,156,173,8,20,1150, SOLAR_ROLESET(
        SOLAR_ROLE(0,0,SOL_SINE,0,0,7,.25f,0,0.18f,485),
        SOLAR_ROLE(12,0,SOL_PULSE,3,0,20,.14f,0.18f,0.08f,745),
        SOLAR_ROLE(5,0,SOL_PULSE,0,0,0,.108f,-0.32f,0.29f,885),
        SOLAR_ROLE(19,0,SOL_PULSE,0,0,0,.072f,0.32f,0.21f,1115),
        SOLAR_ROLE(24,0,SOL_SINE,0,2,0,.048f,-0.43f,0.11f,1275),
        SOLAR_ROLE(27,0,SOL_SAW,0,4,0,.035f,0.39f,0.14f,1565))),
    DEEP_PROGRAM(65, REED, 36,128,139,5,14,820, SOLAR_ROLESET(
        SOLAR_ROLE(0,0,SOL_SINE,0,0,4,.25f,0,0.23f,320),
        SOLAR_ROLE(9,0,SOL_PULSE,1,0,9,.14f,-0.18f,0.11f,580),
        SOLAR_ROLE(3,0,SOL_PULSE,0,0,0,.108f,0.32f,0.37f,720),
        SOLAR_ROLE(15,0,SOL_PULSE,0,0,0,.072f,-0.32f,0.27f,950),
        SOLAR_ROLE(21,0,SOL_SINE,0,2,0,.048f,0.43f,0.14f,1110),
        SOLAR_ROLE(24,0,SOL_SAW,0,4,0,.035f,-0.39f,0.18f,1400))),
    DEEP_PROGRAM(66, REED, 36,148,163,7,21,1070, SOLAR_ROLESET(
        SOLAR_ROLE(0,0,SOL_SINE,0,0,7,.25f,0,0.52f,445),
        SOLAR_ROLE(10,0,SOL_PULSE,2,0,14,.14f,0.21f,0.24f,705),
        SOLAR_ROLE(4,0,SOL_PULSE,0,0,0,.108f,-0.38f,0.83f,845),
        SOLAR_ROLE(10,0,SOL_PULSE,0,0,0,.072f,0.38f,0.61f,1075),
        SOLAR_ROLE(17,0,SOL_SINE,0,2,0,.048f,-0.51f,0.31f,1235),
        SOLAR_ROLE(24,0,SOL_SAW,0,4,0,.035f,0.46f,0.42f,1525))),
    DEEP_PROGRAM(67, REED, 36,166,180,10,21,1230, SOLAR_ROLESET(
        SOLAR_ROLE(0,0,SOL_SINE,0,0,11,.25f,0,0.38f,525),
        SOLAR_ROLE(3,0,SOL_PULSE,3,0,22,.14f,-0.12f,0.18f,785),
        SOLAR_ROLE(15,0,SOL_PULSE,0,0,0,.108f,0.21f,0.61f,925),
        SOLAR_ROLE(19,0,SOL_PULSE,0,0,0,.072f,-0.21f,0.45f,1155),
        SOLAR_ROLE(22,0,SOL_SINE,0,2,0,.048f,0.28f,0.23f,1315),
        SOLAR_ROLE(24,0,SOL_SAW,0,4,0,.035f,-0.26f,0.30f,1605))),
    DEEP_PROGRAM(68, INTERFERENCE, 24,125,135,4,15,1120, SOLAR_ROLESET(
        SOLAR_ROLE(0,0,SOL_SAW,0,0,4,.25f,0,0.11f,470),
        SOLAR_ROLE(7,0,SOL_SAW,1,0,12,.14f,0.12f,0.05f,730),
        SOLAR_ROLE(6,0,SOL_SAW,0,0,0,.108f,-0.21f,0.18f,870),
        SOLAR_ROLE(11,0,SOL_PULSE,0,0,0,.072f,0.21f,0.13f,1100),
        SOLAR_ROLE(18,0,SOL_SINE,0,2,0,.048f,-0.28f,0.07f,1260),
        SOLAR_ROLE(23,0,SOL_SAW,0,4,0,.035f,0.26f,0.09f,1550))),
    DEEP_PROGRAM(69, INTERFERENCE, 36,145,156,6,14,1260, SOLAR_ROLESET(
        SOLAR_ROLE(0,0,SOL_SAW,0,0,6,.25f,0,0.33f,540),
        SOLAR_ROLE(6,0,SOL_SAW,2,0,10,.14f,-0.13f,0.16f,800),
        SOLAR_ROLE(3,0,SOL_SAW,0,0,0,.108f,0.24f,0.53f,940),
        SOLAR_ROLE(22,0,SOL_PULSE,0,0,0,.072f,-0.24f,0.39f,1170),
        SOLAR_ROLE(18,0,SOL_SINE,0,2,0,.048f,0.32f,0.20f,1330),
        SOLAR_ROLE(24,0,SOL_SAW,0,4,0,.035f,-0.29f,0.26f,1620))),
    DEEP_PROGRAM(70, INTERFERENCE, 24,144,156,7,15,1360, SOLAR_ROLESET(
        SOLAR_ROLE(0,0,SOL_SAW,0,0,7,.25f,0,0.18f,590),
        SOLAR_ROLE(10,0,SOL_SAW,3,0,16,.14f,0.18f,0.08f,850),
        SOLAR_ROLE(9,0,SOL_SAW,0,0,0,.108f,-0.32f,0.29f,990),
        SOLAR_ROLE(15,0,SOL_PULSE,0,0,0,.072f,0.32f,0.21f,1220),
        SOLAR_ROLE(21,0,SOL_SINE,0,2,0,.048f,-0.43f,0.11f,1380),
        SOLAR_ROLE(24,0,SOL_SAW,0,4,0,.035f,0.39f,0.14f,1670))),
    DEEP_PROGRAM(71, INTERFERENCE, 36,160,175,8,20,1030, SOLAR_ROLESET(
        SOLAR_ROLE(0,0,SOL_SAW,0,0,8,.25f,0,0.23f,425),
        SOLAR_ROLE(1,0,SOL_SAW,1,0,16,.14f,-0.18f,0.11f,685),
        SOLAR_ROLE(8,0,SOL_SAW,0,0,0,.108f,0.32f,0.37f,825),
        SOLAR_ROLE(13,0,SOL_PULSE,0,0,0,.072f,-0.32f,0.27f,1055),
        SOLAR_ROLE(19,0,SOL_SINE,0,2,0,.048f,0.43f,0.14f,1215),
        SOLAR_ROLE(24,0,SOL_SAW,0,4,0,.035f,-0.39f,0.18f,1505))),
    DEEP_PROGRAM(72, INTERFERENCE, 24,114,129,5,14,1280, SOLAR_ROLESET(
        SOLAR_ROLE(0,0,SOL_SAW,0,0,4,.25f,0,0.52f,550),
        SOLAR_ROLE(4,0,SOL_SAW,2,0,11,.14f,0.21f,0.24f,810),
        SOLAR_ROLE(10,0,SOL_SAW,0,0,0,.108f,-0.38f,0.83f,950),
        SOLAR_ROLE(16,0,SOL_PULSE,0,0,0,.072f,0.38f,0.61f,1180),
        SOLAR_ROLE(21,0,SOL_SINE,0,2,0,.048f,-0.51f,0.31f,1340),
        SOLAR_ROLE(24,0,SOL_SAW,0,4,0,.035f,0.46f,0.42f,1630))),
    DEEP_PROGRAM(73, INTERFERENCE, 24,192,207,9,23,1440, SOLAR_ROLESET(
        SOLAR_ROLE(0,0,SOL_SAW,0,0,12,.25f,0,0.38f,630),
        SOLAR_ROLE(7,0,SOL_SAW,3,0,21,.14f,-0.12f,0.18f,890),
        SOLAR_ROLE(8,0,SOL_SAW,0,0,0,.108f,0.21f,0.61f,1030),
        SOLAR_ROLE(22,0,SOL_PULSE,0,0,0,.072f,-0.21f,0.45f,1260),
        SOLAR_ROLE(24,0,SOL_SINE,0,2,0,.048f,0.28f,0.23f,1420),
        SOLAR_ROLE(26,0,SOL_SAW,0,4,0,.035f,-0.26f,0.30f,1710))),
#undef DEEP_PROGRAM
#undef SOLAR_PROGRAM
#undef SOLAR_ROLESET
#undef SOLAR_ROLE
};
_Static_assert(sizeof SOLAR_PROGRAMS / sizeof SOLAR_PROGRAMS[0] == EN_NPIECES - EN_SOLAR_FIRST,
               "Every Solar scene needs a source program");
#endif
