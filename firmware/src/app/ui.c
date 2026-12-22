/* SPDX-License-Identifier: GPL-3.0-only */
/* FM1 Dark panel and screen. Unity-built after gfx.c and project.c; shared with the host.
 * PRESETS selects a scene; ALGORITHM selects its variation; SELECT controls Tension.
 * HOME switches Listen/main controls. ENV/LFO/ARP/SEQ/EDIT/FX edit the labels shown on screen.
 * PLAY starts/stops; REC holds; SAVE stores at rest; hold EDIT to restart the arrangement.
 * Legacy view numbers and host/link helpers remain stable for saved projects and protocol clients.
 */
#include "../dsp/fastmath.h"

/* the pages, one a layer (a button each, NPAGES; the Noise page, V_NSND, SAVE's); the header's dots show them in the
 * panel's order, PAGE_ORDER below (the view numbers stay as they were: the tests use them) */
/* (past NPAGES, on no button of their own: V_MIX, PERFORM's knobs, the four layers' levels; the layers' sound
 * pages, the layer's button pressed again) */
enum { V_DUB, V_CHORD, V_TEXTURE, V_BASS, V_DRUMS, V_SPACE, V_SETUP, NPAGES, V_MIX = NPAGES, V_CSND, V_PSND, V_BSND,
       V_DSND, V_CFM, V_PFM, V_BFM, V_CHORDS, V_PAT, V_PERF, V_KEY, V_NSND, V_ESND, V_NSND2, V_ARC, V_SMOVE, V_S2MOVE, V_AMOVE,
       V_LSTYLE, V_SET, NVIEWS };            /* (1.4) V_SET: the journey's set list, GLO a third time */
/* (V_PERF: PERFORM's knobs, the master actions; V_MIX while white 6 is held. V_KEY: HOME again, the key and the
 * tempo, the Dub page's second) */
static const char *const VIEW_NAME[NVIEWS] = {"FM1 Dark", "Drone", "Sequence", "Lead", "Sequence 2", "Space", "Setup",
                                              "Mix", "Drone sound", "Seq sound", "Lead sound", "Seq2 sound",
                                              "Drone move", "Repeats", "Lead move", "Chords", "Pattern", "Perform", "Key",
                                              "Atmosphere", "Echo", "Atmos sound", "Arc", "Seq move", "Seq2 move",
                                              "Atmos move", "Lead style", "Journey"};
#define B_NONE 0xFFu
static const uint8_t VIEW_BTN[NVIEWS] = {B_HOME, B_ENV, B_ARP, B_LFO, B_SEQ, B_FX, B_GLO, B_NONE, B_NONE, B_NONE, B_NONE,
                                         B_NONE, B_NONE, B_NONE, B_NONE, B_NONE, B_NONE, B_NONE, B_NONE, B_SAVE, B_NONE, B_NONE,
                                         B_NONE, B_NONE, B_NONE, B_NONE, B_NONE, B_NONE};
static int sound_of(int v) { return v == V_CHORD ? V_CSND : v == V_TEXTURE ? V_PSND : v == V_BASS ? V_BSND : v == V_DRUMS ? V_DSND : -1; }
static int parent_of(int v)
{
    return v == V_CSND || v == V_CFM ? V_CHORD : v == V_PSND || v == V_PFM || v == V_SMOVE ? V_TEXTURE
         : v == V_BSND || v == V_LSTYLE || v == V_BFM ? V_BASS : v == V_DSND || v == V_PAT || v == V_S2MOVE ? V_DRUMS : -1;
}
static int next_page(int v)                      /* (BERLIN) a layer's button again: its next page, the last back to the
                                                  * first (the Move page, the filter motion's, last) */
{
    switch (v) {
    case V_CSND: return V_CFM;
    case V_PSND: return V_PFM;
    case V_PFM: return V_SMOVE;
    case V_BSND: return V_LSTYLE;                /* (AISLING: how it plays, Ornament's page, before its Move) */
    case V_LSTYLE: return V_BFM;
    case V_DSND: return V_PAT;
    case V_PAT: return V_S2MOVE;
    default: return parent_of(v);
    }
}
static int atm_view(int v) { return v == V_NSND || v == V_NSND2 || v == V_AMOVE; }   /* (the Atmosphere's pages) */
static int page_of(int v)                        /* a sound page: its layer's; the Echo page: Space's */
{
    return v == V_KEY ? V_DUB : v == V_ESND ? V_SPACE : v == V_NSND2 || v == V_AMOVE ? V_NSND : v == V_ARC || v == V_SET ? V_SETUP
         : parent_of(v) >= 0 ? parent_of(v) : v;
}
/* the header's dots, as the buttons sit on the panel: FX ENV LFO GLO, then HOME SAVE ARP SEQ (SELECT's round once) */
#define NROUND 8
static const uint8_t PAGE_ORDER[NROUND] = {V_SPACE, V_CHORD, V_BASS, V_SETUP, V_DUB, V_NSND, V_TEXTURE, V_DRUMS};
/* (0.5) each round stop's pages, in the order its button steps through them: the dots at the knob rule's right end */
#define NO_PAGE 0xFFu
static const uint8_t PAGE_RUN[NROUND][4] = {
    {V_SPACE, V_ESND, NO_PAGE, NO_PAGE},   {V_CHORD, V_CSND, V_CFM, NO_PAGE},
    {V_BASS, V_BSND, V_LSTYLE, V_BFM},     {V_SETUP, V_ARC, V_SET, NO_PAGE},
    {V_DUB, V_KEY, NO_PAGE, NO_PAGE},      {V_NSND, V_NSND2, V_AMOVE, NO_PAGE},
    {V_TEXTURE, V_PSND, V_PFM, V_SMOVE},   {V_DRUMS, V_DSND, V_PAT, V_S2MOVE},
};
static int page_dots(int v, int *at)             /* how many pages v's button has (0: v is on none), and which is v */
{
    int r, j, n;
    for (r = 0; r < NROUND; r++)
        if (PAGE_ORDER[r] == page_of(v))
            break;
    if (r == NROUND || page_of(v) == V_MIX || page_of(v) == V_PERF)
        return 0;
    for (j = n = 0; j < 4; j++)
        if (PAGE_RUN[r][j] != NO_PAGE) {
            if (PAGE_RUN[r][j] == v)
                *at = j;
            n++;
        }
    return n;
}
/* the layer a page is (SELECT: its level; OCT- / OCT+: its octave): the Chord, Pings, Bass, Drums and Noise pages
 * and their sound, FM and Pattern pages; -1 elsewhere (the Chords page too) */
#define NLAYER 5
static int oct_layer(int v)
{
    v = parent_of(v) >= 0 ? parent_of(v) : v;
    return v == V_CHORD ? 0 : v == V_TEXTURE ? 1 : v == V_BASS ? 2 : v == V_DRUMS ? 3 : atm_view(v) ? 4 : -1;
}
/* the four knobs of each page: a parameter, or one of these; and what the knob is called there */
enum { K_LEDS = 200, K_CPU, K_NONE, K_SLOT, K_CQ, K_CX,    /* (the Chords page: the slot, and its kind and type) */
       K_LANE, K_LCH,                                        /* (the Pattern page: the lane, and its chance) */
       K_FILTER, K_DUB, K_ENERGY, K_SPACE,                   /* the master actions (EN_MAC_*), in that order */
       K_MODE,                                               /* (the Key page: the mode, as ALGORITHM sets it) */
       K_PLAY,                                               /* (the Chords page: Endless or Loop, P_PMODE's bit 2) */
       K_SAVE,                                               /* (Setup: a turn saves; it shows whether it's saved) */
       K_CHORUS,
       K_JRP, K_JRIN, K_DAY,
       K_SCR, K_TRANSITION };                                              /* (1.4.1) the screen, dark or light: saved, as Lights */
#define NDAY 4                                   /* (1.4) the day: off, or a whole day in 20 minutes, 1 hour, 3 hours */
static const char *const DAY_NAME[NDAY] = {"Off", "20 min", "1 hour", "3 hours"};
static void dy_set(int v);
enum { DUMMY_K_END = 0 };                                      /* (1.4, the Set list page: the piece, and whether it's in) */                                           /* (1.3, PERFORM: the output's chorus, never saved) */
static const char *const LANE_NAME[EN_NDRUM] = {"Steps", "Steps 2", "Octaves", "Octaves 2", "Skips"};   /* (BERLIN:
                                                  * the Sequence's and Sequence 2's) */
static int lane_seq(int d) { return d == 1 || d == 3; }   /* (a lane's sequence: its accents, its chance) */
_Static_assert(P_NPARAMS <= K_LEDS, "the knobs' own codes must come after the parameters");
static const uint16_t VIEW_KNOB[NVIEWS][4] = {
    {P_DACT, P_DGRIT, P_DDIST, P_DDRIFT},
    {P_PEDAL, P_CRES, P_PHASER, P_CATT},          /* (BERLIN) the Drone */
    {P_DENSITY, P_SEQOCT, P_SEQLEN, P_SEQGRID},  /* the Sequence */
    {P_LDENS, P_LOCT, P_ORN, P_VIB},             /* (the Lead; AISLING: Ornament for Glide, on Lead style) */
    {P_SCH1, P_SEQ2OCT, P_SEQ2LEN, P_SEQ2},      /* (Sequence 2) */
    {P_ECHO, P_ETIME, P_FEEDBACK, P_REVERB},
    {P_TUNE, P_MIDI, K_TRANSITION, K_SAVE},
    {P_CHORD, P_SEQ, P_LEAD, P_SEQ2},
    {P_CCOL, P_DREL, P_DRREV, P_DRECHO},        /* the Drone's sound */
    {P_CUTOFF, P_DECAY, P_SQREV, P_SQECHO},      /* the Sequence's sound */
    {P_LTONE, P_LATT, P_LDREV, P_LDECHO},        /* the Lead's sound */
    {P_S2CUT, P_S2DEC, P_S2REV, P_S2ECHO},       /* Sequence 2's sound */
    {P_MW0, P_MT0, P_MR0, P_MI0},                /* the Drone's Move (ENV, a third time) */
    {P_TAPA, P_TAPAT, P_TAPB, P_TAPBT},          /* the Sequence's repeats (its third page) */
    {P_MW2, P_MT2, P_MR2, P_MI2},                /* the Lead's Move (LFO, a third time) */
    {K_SLOT, K_CQ, K_CX, K_PLAY},
    {K_LANE, P_SACCENT, K_LCH, P_SMODE},
    {P_DACT, P_DGRIT, P_DDIST, P_DDRIFT},        /* (Wet, Energy: offsets for playing; (1.3) Chorus the same. Sweep,
                                                   * here till 1.3, is the Sequence's Move page's Width) */
    {P_TEMPO, P_ROOT, K_MODE, P_TRANS},
    {P_NGRAIN, P_NWIDTH, P_NDRIFT, P_NROOM},       /* the Atmosphere */
    {P_EBLUR, P_ETONE, P_EWIDTH, P_SIZE},
    {P_NCOL, P_NTUNE, P_NPLATE, P_NECHO},      /* its space */
    {P_LDIN, P_BRIDGE, P_ARC, P_LMEM},         /* the Arc (GLO again): how the piece builds (the intros are each
                                                  * layer's, on its Move page), and how much the Lead keeps its ideas */
    {P_MW1, P_MT1, P_MR1, P_MI1},                /* the Sequence's Move (ARP, a fourth time; its Width is Sweep) */
    {P_MW3, P_MT3, P_MR3, P_MI3},                /* Sequence 2's Move (SEQ, a fourth time) */
    {P_MW4, P_MT4, P_MR4, P_MI4},                /* the Atmosphere's Move (SAVE, a third time) */
    {P_ORN, P_GLIDE, P_VIB, P_LMEM},             /* (AISLING) Lead style (LFO, a third time): how it plays; Memory
                                                  * as on the Arc page */
    {K_JRP, K_JRIN, K_SCR, K_DAY},              /* (1.4) the Journey (GLO, a third time): its pieces; the day */
};
static const char *const KNOB_LABEL[NVIEWS][4] = {
    {"Activity", "Grit", "Distance", "Drift"},
    {"Pedal", "Reso", "Phaser", "Attack"},
    {"Density", "Octave", "Length", "Grid"},
    {"Phrases", "Octave", "Ornament", "Vibrato"},
    {"Chance", "Octave", "Length", "Level"},
    {"Echo", "Echo time", "Feedback", "Reverb"},
    {"Tune", "MIDI out", "Change", "Save"},
    {"Drone", "Seq", "Lead", "Seq 2"},
    {"Colour", "Release", "Reverb", "Echo"},
    {"Cutoff", "Decay", "Reverb", "Echo"},
    {"Tone", "Attack", "Reverb", "Echo"},
    {"Cutoff", "Decay", "Reverb", "Echo"},
    {"Width", "Time", "Rate", "Intro"},
    {"Repeat A", "A time", "Repeat B", "B time"},
    {"Width", "Time", "Rate", "Intro"},
    {"Slot", "Chord", "Type", "Play"},
    {"Lane", "Accent", "Chance", "Play"},
    {"Activity", "Grit", "Distance", "Drift"},
    {"Tempo", "Root", "Mode", "Transpose"},
    {"Density", "Width", "Drift", "Air"},
    {"Blur", "Tone", "Width", "Size"},
    {"Colour", "Ring", "Reverb", "Echo"},
    {"Lead in", "Bridge", "Arc", "Memory"},
    {"Width", "Time", "Rate", "Intro"},
    {"Width", "Time", "Rate", "Intro"},
    {"Width", "Time", "Rate", "Intro"},
    {"Ornament", "Glide", "Vibrato", "Memory"},
    {"Piece", "In set", "Screen", "Day"},
};
/* what each knob does, a line: on the rule above the knobs while it's being turned (in capitals; each fits the
 * rule's 228 px, and every view has its row: the host's expect helpfit) */
_Static_assert(NVIEWS == 28, "a view added: its KNOB_HELP row too");
static const char *const KNOB_HELP[NVIEWS][4] = {   /* (BERLIN's, a row a view, V_DUB .. V_ARC) */
    {"Down shuts, up opens; Off mid", "How often a step changes", "How much, and the sections' pace", "Bars before the chord moves on"},
    {"The root an octave under", "The filter's resonance", "The slow phaser's depth", "How slowly the chord swells in"},
    {"How many of the steps sound", "Two octaves down to two up", "Steps before it returns", "Eighths, or sixteenths"},
    {"How often it plays a phrase", "Two octaves down to one up", "Cuts, rolls, slides: how often", "How deep the late vibrato"},
    {"How likely each note plays", "Its octave (Motion moves it a while)", "Steps: a step short, it drifts", "Its level"},
    {"How much goes into the echo", "The echo's time: 1/8 to a bar", "How long the repeats go on", "How much goes into the plate"},
    {"Fine tuning, in cents", "Notes and clock out over MIDI", "The keys' and buttons' lights", "A turn saves all eight pieces"},
    {"The Drone's level", "The Sequence's level", "The Lead's level", "Sequence 2's level"},
    {"Darker, or brighter and wider", "How long it fades at a change", "How much goes into the plate", "How much goes into the echo"},
    {"The filter: dark to bright", "How long each note rings", "How much goes into the plate", "How much goes into the echo"},
    {"Dark and soft, or bright", "How slowly a note swells in", "How much goes into the plate", "How much goes into the echo"},
    {"The filter: dark to bright", "How long each note rings", "How much goes into the plate", "How much goes into the echo"},
    {"How far its filter wanders", "How long one move takes", "How often a new move starts", "Bars its filter takes to open"},
    {"Each note again, as loud: 100", "When: a dotted eighth, classic", "A second repeat, into rests", "When the second comes"},
    {"How far its tone wanders: gently", "How long one move takes", "How often a new move starts", "Bars its tone takes to open"},
    {"The slot you're writing", "Its kind (Empty: a gap)", "Triad, 6, 7, Maj7, 9, 11, Add9", "Endless, or the slots in a loop"},
    {"The lane you're writing", "How much quieter off the root", "How likely the lane's steps play", "Auto patterns, or your own"},
    {"Down shuts, up opens; Off mid", "The whole music dry, or drowned", "Sparser, or busier", "The whole music, thickened"},
    {"Beats a minute", "The key's root note", "The scale: Minor, Major, ...", "How the steps follow the chord"},
    {"How busy it is", "Mono, to wide", "How quickly it changes", "The air under it"},
    {"Clean repeats, to a dissolving wash", "The repeats darker, or brighter", "The echo mono, to wide", "How long the plate rings"},
    {"Darker, or brighter", "How much it rings", "How much goes into the plate", "How much goes into the echo"},
    {"Bars before the Lead may start", "How far the bridge moves filters", "The Sequence's long rise: 0 none", "How much the Lead keeps its ideas"},
    {"How far its filter wanders", "How long one move takes", "How often a new move starts", "Bars its filter takes to open"},
    {"How far its filter wanders", "How long one move takes", "How often a new move starts", "Bars its filter takes to open"},
    {"How far its filter wanders", "How long one move takes", "How often a new move starts", "Bars its filter takes to open"},
    {"Cuts, rolls, slides: how often", "How long it slides, note to note", "How deep the late vibrato", "How much the Lead keeps its ideas"},
    {"Which piece: the journey's list", "The journey plays it, or passes", "Dark, on black; or light, on white", "Dawn to night: light and weather"},
};

/* (BERLIN) the screen's colours: Cosmic, on black (spec 15): lavender text, a cyan accent; the layers in their own
 * colours, the Drone violet, the Sequence pink, the Lead gold, Sequence 2 cyan, the Atmosphere dim lavender; each with a
 * dark tint for the shapes at rest. (The names stay DUB-1's: K_PAD the Drone, K_BELL the Sequence, K_BASS the Lead,
 * K_PULSE Sequence 2, K_NOISE the Atmosphere.) */
/* (1.4.1) the colours by night (as they were, on black) and by day (on bainin white: the same hues, darker, so
 * each reads on it; a tint is pale, not dark). the Journey page's Screen sets which; proj.light keeps it. */
enum { KC_BG, KC_PANEL, KC_LINE, KC_DIM, KC_TEXT, KC_ACC, KC_BELL, KC_BELL_T, KC_PAD, KC_PAD_T, KC_PULSE, KC_PULSE_T, KC_BASS, KC_BASS_T, KC_FROST, KC_FROST_T, KC_RIM, KC_RIM_T, KC_CLAP, KC_CLAP_T, KC_EIRE, KC_EIRE_O, KC_NOISE, KC_SEA, KC_HEATHER, KC_GORSE, KC_BAININ, KC_N };
static const uint16_t KPAL[2][KC_N] = {
    {RGB(0, 0, 0), RGB(26, 23, 38), RGB(46, 41, 66), RGB(141, 127, 184), RGB(239, 231, 255), RGB(127, 216, 255), RGB(255, 106, 213), RGB(96, 36, 82), RGB(180, 140, 255), RGB(58, 44, 96), RGB(127, 216, 255), RGB(36, 66, 84), RGB(255, 210, 127), RGB(98, 80, 44), RGB(232, 92, 84), RGB(128, 56, 52), RGB(214, 124, 176), RGB(108, 58, 86), RGB(232, 206, 98), RGB(108, 98, 48), RGB(52, 196, 116), RGB(255, 146, 72), RGB(186, 174, 156), RGB(72, 188, 176), RGB(198, 150, 210), RGB(244, 200, 56), RGB(246, 238, 214)},
    {RGB(250, 247, 240), RGB(232, 226, 240), RGB(206, 198, 224), RGB(108, 94, 150), RGB(24, 18, 40), RGB(0, 118, 170), RGB(204, 40, 150), RGB(242, 204, 230), RGB(120, 80, 210), RGB(222, 210, 246), RGB(0, 128, 180), RGB(198, 228, 240), RGB(176, 118, 0), RGB(240, 224, 190), RGB(200, 50, 44), RGB(246, 208, 204), RGB(170, 70, 130), RGB(240, 208, 226), RGB(150, 124, 0), RGB(238, 230, 190), RGB(20, 140, 80), RGB(200, 90, 10), RGB(120, 110, 96), RGB(0, 128, 118), RGB(140, 80, 160), RGB(166, 118, 0), RGB(40, 34, 30)},
};
static const uint16_t *kpal = KPAL[0];
static void pal_sync(void);                      /* kpal as proj.light says, and all drawn again when it changed */
#define K_BG kpal[KC_BG]
#define K_PANEL kpal[KC_PANEL]
#define K_LINE kpal[KC_LINE]
#define K_DIM kpal[KC_DIM]
#define K_TEXT kpal[KC_TEXT]
#define K_ACC kpal[KC_ACC]         /* the accent: the page, the knob being turned, a message's word */
#define K_BELL kpal[KC_BELL]
#define K_BELL_T kpal[KC_BELL_T]
#define K_PAD kpal[KC_PAD]
#define K_PAD_T kpal[KC_PAD_T]
#define K_PULSE kpal[KC_PULSE]
#define K_PULSE_T kpal[KC_PULSE_T]
#define K_BASS kpal[KC_BASS]
#define K_BASS_T kpal[KC_BASS_T]
#define K_FROST kpal[KC_FROST]         /* dub hold */
#define K_FROST_T kpal[KC_FROST_T]
#define K_RIM kpal[KC_RIM]         /* the rim */
#define K_RIM_T kpal[KC_RIM_T]
#define K_CLAP kpal[KC_CLAP]         /* the clap */
#define K_CLAP_T kpal[KC_CLAP_T]
#define K_EIRE kpal[KC_EIRE]         /* (AISLING) the triskele's green */
#define K_EIRE_O kpal[KC_EIRE_O]       /* (AISLING) and the flag's orange: the launch screen's "by" */
#define K_NOISE kpal[KC_NOISE]       /* the noise (its level ring) */

static struct {
    uint8_t view;
    uint8_t perf, perf_from;           /* PERFORM (SEL): the keys play the mutes and the moves, the knobs
                                        * the mix; the page it was started from */
    uint32_t mutes, moves;             /* the layers muted (EN_M_*), the moves held (EN_PF_*) */
    uint32_t solo;                     /* the layers soloed (EN_M_*): the others muted while any is */
    uint8_t chorus;                    /* (1.3) PERFORM's Chorus, 0..100, never saved */
    int8_t mac[EN_NMAC];               /* the master actions (HOME's Filter, PERFORM's knobs): -50..50, never saved */
    uint32_t pheld, platch;            /* (1.3) PERFORM's keys held, and latched (a bit a key, PKEY's) */
    uint32_t pcc;                      /* (1.3) the effects a CC holds, on any page (a bit a key, PKEY's) */
    uint8_t pamt[32], psent[34];       /* (1.4) each key's amount as its CC last had it (64..127), and what the
                                        * engine was last sent (by the engine's numbers; 0: nothing yet, full) */
    uint32_t pnow, pout;               /* every effect sounding (the link's STATE); those by hand, as last sent out */
    uint32_t fx;                       /* the effects held (EN_FX_*), REC's grid */
    uint32_t bfx;                      /* (BERLIN) the grid's effects held on the black keys (EN_FX_*) */
    uint8_t mv;                        /* (BERLIN) the black keys' moves held (EN_MV_*) */
    uint8_t restart;                         /* 0 Blend (default), 1 Restart */
    uint8_t day, shower;               /* (1.4) the day (DAY_NAME's); its shower falling (Fras, lightly) */
    uint8_t jr_out, jr_cur;            /* (1.4) the Set list: the pieces left out (a bit each), the one looked at */
    uint8_t slot, chords_from;         /* the Chords page: the slot edited; the page it was opened from */
    uint8_t noise_from;                /* the Noise page (SAVE): the page it was opened from */
    int8_t oct_home[NLAYER];           /* each layer's octave as its piece was loaded (OCT- / OCT+ lit away from it) */
    uint8_t oct_ring;                  /* the level ring in the middle (SELECT): its layer + 1 (0: none) */
    uint8_t s2_hand;                   /* Sequence 2's Octave set by hand while Motion had it shifted: the shift not
                                        * shown till the engine has dropped it (a block later) */
    uint32_t card_until, card_t0;      /* a nudge's card in the middle: up until, then fading; when it came */
    uint32_t flash_until;              /* (0.5) a button's new page: its name large, up until, then fading */
    uint8_t card_shake;                /* the card a big move's (red: a shake, new chords, a reset) or not */
    uint16_t card_col;                 /* its colour */
    uint8_t lock;                      /* Lock (SEL held): each phrase keeps what it has */
    char card_head[16], card_text[24];
    uint32_t oct_until, oct_pulse;     /* the ring: up until, then fading; its last step (a pulse) */
    uint32_t sel_until;                /* (HOME) SELECT's Energy on the knobs' rule, up until */
    float oct_v;                       /* the ring's arc, gliding to the level */
    uint32_t prog_gen;                 /* the engine's slots, as last taken (en_prog_gen) */
    uint8_t lane;                      /* the Pattern page: the lane edited */
    uint8_t grid_said;
    uint32_t btn, keys, btn_used;
    uint32_t enc_t[NE];
    uint8_t enc_run[NE];               /* detents in the current quick run, per knob (accel) */
    uint32_t down_t[NB];               /* when each button went down */
    uint32_t turn_t;                   /* the last knob turn */
    uint8_t reset_done;                /* SAVE held: the piece went back to its recipe this hold */
    uint8_t dirty;                     /* the project changed since the last save */
    uint32_t act_t, saved_t;
    char msg[2][24];
    uint32_t msg_until;
    int8_t touched;                    /* the knob turned last (0..3), shown bright for a moment */
    uint32_t touch_until;
    uint32_t frame;
    uint32_t sig[3];                   /* what each band shows: redrawn when it changes */
} ui;

/* the screen reader (announce.c; speak() below): a message went to it this frame, so speak() leaves what it
 * changed be; and the transport as last said (PLAY says its own: the engine takes it a block later) */
static uint8_t sp_said;
static char sp_buf[ANN_MAX + 1];                 /* (the screen reader's text, built below) */
static uint32_t sp_n;
static void sp_cat(const char *s);
static struct {
    uint8_t playing;
    uint32_t play_t;                   /* when PLAY (or the start) set it: the engine catches up within ms */
} sp_tp;
static void sp_piece(void);
static void msg_text(const char *a, const char *b, char *t)   /* the message as a reader gets it: "a b" */
{
    uint32_t i, k = 0;
    for (i = 0; i < 23u && a && a[i]; i++)
        t[k++] = a[i];
    if (b && b[0])
        t[k++] = ' ';
    for (i = 0; i < 23u && b && b[i]; i++)
        t[k++] = b[i];
    while (k && t[k - 1] == '.')               /* "UPDATE MODE IN 3..": the dots are for the eye */
        k--;
    t[k] = 0;
}
/* a message for a moment in the header; flags: how a screen reader gets it (0: the caller tells it) */
static void say_as(const char *a, const char *b, uint32_t flags)
{
    uint32_t i;
    char t[48];
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1300u;
    if (flags && ann_on()) {
        msg_text(a, b, t);
        ann_say(t, 0, flags);
        sp_said = 1;
    }
}
static void say(const char *a, const char *b) { say_as(a, b, ANN_NOW); }
/* a long press's card in the middle (a nudge, a shake, the next chord, new chords, saved, a reset): what it did, in
 * big, outlined in its colour; it fades out CARD_SHOW after (draw_card) */
#define CARD_SHOW 1500u
#define CARD_FADE 300u

static int card_on(uint32_t now) { return ui.card_until && now < ui.card_until + CARD_FADE; }
#define FLASH_SHOW 700u
#define FLASH_FADE 200u
static int flash_on(uint32_t now) { return ui.flash_until && now < ui.flash_until + FLASH_FADE; }
static void card_show(const char *head, const char *text, uint16_t col, int big)
{
    int i;
    for (i = 0; head && head[i] && i < (int)sizeof ui.card_head - 1; i++)
        ui.card_head[i] = head[i];
    ui.card_head[i] = 0;
    for (i = 0; text && text[i] && i < (int)sizeof ui.card_text - 1; i++)
        ui.card_text[i] = text[i];
    ui.card_text[i] = 0;
    ui.card_col = col;
    ui.card_shake = (uint8_t)big;
    ui.card_t0 = plat_ms();
    ui.card_until = ui.card_t0 + CARD_SHOW;
}
/* something did not happen: a screen reader says it whole (what follows does not cut it off) */
static void warn(const char *a, const char *b) { say_as(a, b, ANN_NOW | ANN_KEEP); }
void ui_say(const char *a, const char *b) { say(a, b); }

static void itoa_u(uint32_t v, char *b)
{
    char t[12];
    int n = 0;
    do {
        t[n++] = (char)('0' + v % 10u);
        v /= 10u;
    } while (v);
    while (n)
        *b++ = t[--n];
    *b = 0;
}

/* (0.5) undo: the piece's settings as they were before an edit, UNDO_N times back, in RAM only, and gone with a
 * change of piece. Every edit ends in mark_dirty, when the piece has already changed, so the state before it is
 * kept all the time (shadow, each frame while nothing is under way) and the first edit after UNDO_GAP of quiet
 * pushes it. What was undone sits at the top of the same array, growing down, as the redo (un + rn <= UNDO_N).
 * Evolve's own moves aren't edits. The sequences' patterns aren't in it: taking them back restarts them. */
/* the USB link (link.c): buttons and keys held from the other end, what's lit, and a count that moves when the pieces
 * themselves change */
static uint32_t link_v_btn, link_v_keys, link_lit_b, link_lit_k;
static uint8_t link_gen;
static uint8_t dark_protect_edits;  /* A comparison stays in RAM until explicit SAVE. */

#define UNDO_N 16
#define UNDO_GAP 800u
typedef uint8_t drone_take_t[EN_DRONE_LAYERS][EN_DRONE_CONTROLS];

static void drone_take_capture(drone_take_t layers)
{
    for (unsigned i = 0; i < EN_DRONE_LAYERS; i++)
        for (unsigned k = 0; k < EN_DRONE_CONTROLS; k++)
            layers[i][k] = (uint8_t)en_drone_layer_get(proj.piece, i, k);
}

static int drone_take_restore(const drone_take_t layers)
{
    int changed = 0;
    for (unsigned i = 0; i < en_drone_layer_count(proj.piece); i++)
        for (unsigned k = 0; k < EN_DRONE_CONTROLS; k++)
            if (en_drone_layer_get(proj.piece, i, k) != layers[i][k]) {
                en_drone_layer_set(proj.piece, i, k, layers[i][k]);
                changed++;
            }
    return changed;
}

typedef struct {
    int16_t par[P_NPARAMS];
    uint16_t pool;
    drone_take_t drones;
} undo_t;
static struct {
    undo_t hist[UNDO_N], shadow;
    uint8_t un, rn;
    uint8_t open;                                /* an edit under way: the state before it is pushed */
    uint8_t evolve;                              /* (Evolve moving: not an edit) */
    uint32_t t;                                  /* the last edit */
} ud;
static void undo_capture(undo_t *s)
{
    int p;
    for (p = 0; p < P_NPARAMS; p++)
        s->par[p] = proj.par[p];
    s->pool = proj.pool;
    drone_take_capture(s->drones);
}
static int undo_skip(int p, int endless)         /* Tune and MIDI out aren't the piece's; Endless moves the chords itself */
{
    return global_par(p) || (endless && p >= P_CR0 && p <= P_CX7);
}
static int undo_same(const undo_t *s)            /* the piece as s has it? */
{
    const int endless = !(proj.par[P_PMODE] & EN_PLOOP);
    int p;
    for (p = 0; p < P_NPARAMS; p++)
        if (!undo_skip(p, endless) && s->par[p] != proj.par[p])
            return 0;
    drone_take_t layers;
    drone_take_capture(layers);
    return s->pool == proj.pool && !memcmp(s->drones, layers, sizeof layers);
}
static void undo_close(void)                     /* the edit under way is over; up and back again leaves no entry */
{
    if (!ud.open)
        return;
    ud.open = 0;
    if (ud.un && undo_same(&ud.hist[ud.un - 1]))
        ud.un--;
    undo_capture(&ud.shadow);
}
static void undo_push(void)
{
    int i;
    if (ud.un == UNDO_N) {                       /* (full: the oldest goes) */
        for (i = 1; i < UNDO_N; i++)
            ud.hist[i - 1] = ud.hist[i];
        ud.un--;
    }
    ud.hist[ud.un++] = ud.shadow;
    ud.rn = 0;
    ud.open = 1;
    ud.t = plat_ms();
}
static void undo_clear(void)
{
    ud.un = ud.rn = ud.open = 0;
    undo_capture(&ud.shadow);
}
static void undo_tick(void)
{
    if (!ud.open)
        undo_capture(&ud.shadow);
    else if (plat_ms() - ud.t >= UNDO_GAP)
        undo_close();
}
static void undo_mark_edit(void)
{
    if (ud.evolve)
        return;
    if (ud.open)
        ud.t = plat_ms();
    else if (!undo_same(&ud.shadow))             /* (Lights, Tune, MIDI out, the screen's view: no entry) */
        undo_push();
}
static void mark_dirty(void)
{
    ui.dirty = 1;
    undo_mark_edit();
}
int ui_dirty(void) { return ui.dirty != 0; }

static uint32_t pool_abs(void)                 /* the pool as absolute pitch classes */
{
    uint32_t p = proj.pool, r = (uint32_t)proj.par[P_ROOT];
    return ((p << r) | (p >> (12u - r))) & 0xFFFu;
}
static const char *mode_name(void)
{
    return proj.pool == EN_MODE_POOL[proj.par[P_MODE]] ? EN_MODE_NAME[proj.par[P_MODE]] : "Custom";
}

/* ------------------------------------------------------------ values --- */
/* the modes as they're stepped through (ALGORITHM, the Key page's Mode): the most common first; AISLING's two
 * hexatonics last, so the eight keep their places. (The values kept are the engine's, MODE_*) */
static const uint8_t MODE_ORDER[EN_NMODES] = {MODE_AEOLIAN, MODE_IONIAN, MODE_DORIAN, MODE_MIXOLYDIAN, MODE_PENT_MIN,
                                              MODE_PENT_MAJ, MODE_PHRYGIAN, MODE_LYDIAN, MODE_HEX_MAJ, MODE_HEX_MIN,
                                              MODE_BLUES};
static int mode_pos(int m)
{
    int i;
    for (i = 0; i < EN_NMODES && MODE_ORDER[i] != m; i++)
        ;
    return i < EN_NMODES ? i : 0;
}
/* the Chords page's slots (amb.h): written (a kind), the walk's (no kind, a degree + 1 as the root) or a gap */
static int slot_is_walk(int i) { return !proj.par[P_CQ0 + i] && proj.par[P_CR0 + i]; }
static int slot_is_gap(int i) { return !proj.par[P_CQ0 + i] && !proj.par[P_CR0 + i]; }
static int scale_steps(void)
{
    int n = 0, i;
    for (i = 0; i < 12; i++)
        n += (int)(proj.pool >> i & 1u);
    return n ? n : 1;
}
static void walk_written(int i, int *r, int *q, int *x)   /* a walk slot's chord, as it would be written */
{
    en_walk_chord(proj.pool, proj.par[P_ROOT], (proj.par[P_CR0 + i] - 1) % scale_steps(), r, q, x);
}
static void knob_set(int k, int v);
static void oct_home_take(void);
static void slot_write(int i)                    /* a walk slot about to be edited: written as it sounds */
{
    int r, q, x;
    if (!slot_is_walk(i))
        return;
    walk_written(i, &r, &q, &x);
    knob_set(P_CR0 + i, r);
    knob_set(P_CX0 + i, x);
    knob_set(P_CQ0 + i, q);
}
static int s2_shift(void) { return ui.s2_hand ? 0 : en_s2oct_shift; }   /* (Motion's move of Sequence 2's octave) */
static int knob_get(int k)
{
    if (k < P_NPARAMS)                           /* (Sequence 2's Octave: its home and Motion's shift, as it plays;
                                                  * the project keeps home) */
        return proj.par[k] + (k == P_SEQ2OCT ? s2_shift() : 0);
    if (k == K_TRANSITION) return ui.restart;
    if (k == K_LEDS)
        return proj.leds;
    if (k == K_SCR)                              /* (packs) the knob: Auto, Dark, Light; kept: 2, 0, 1 */
        return (proj.light + 1) % 3;
    if (k == K_CPU)
        return (int)plat_cpu_pct();
    if (k == K_SLOT)
        return ui.slot;
    if (k == K_CQ || k == K_CX) {
        if (slot_is_walk(ui.slot)) {             /* the walk's: its chord as it would be written */
            int r, q, x;
            walk_written(ui.slot, &r, &q, &x);
            return k == K_CQ ? q : x;
        }
        return proj.par[(k == K_CQ ? P_CQ0 : P_CX0) + ui.slot];
    }
    if (k == K_LANE)
        return ui.lane;
    if (k == K_LCH)
        return proj.par[P_SCH0 + lane_seq(ui.lane)];
    if (k >= K_FILTER && k <= K_SPACE)
        return ui.mac[k - K_FILTER];
    if (k == K_MODE)
        return mode_pos(proj.par[P_MODE]);
    if (k == K_PLAY)
        return proj.par[P_PMODE] & EN_PLOOP ? 1 : 0;
    if (k == K_SAVE)
        return ui.dirty ? 1 : 0;
    if (k == K_CHORUS)
        return ui.chorus;
    if (k == K_DAY)
        return ui.day;
    if (k == K_JRP)
        return ui.jr_cur;
    if (k == K_JRIN)
        return !(ui.jr_out >> ui.jr_cur & 1u);
    return 0;
}
static void knob_range(int k, int *lo, int *hi)
{
    if (k < P_NPARAMS) {
        *lo = en_param_info(k)->lo;
        *hi = en_param_info(k)->hi;
    } else if (k >= K_FILTER && k <= K_SPACE) {
        *lo = -50;
        *hi = 50;
    } else {
        *lo = 0;
        *hi = k == K_TRANSITION ? 1 : k == K_SCR ? 2 : k == K_DAY ? NDAY - 1 : k == K_JRP ? NPIECES - 1 : k == K_JRIN ? 1 : k == K_CHORUS ? 100 : k == K_PLAY ? 1 : k == K_MODE ? EN_NMODES - 1 : k == K_LEDS ? 2 : k == K_CPU ? 100 : k == K_SLOT ? EN_NPROG - 1 : k == K_CQ ? EN_NCQ - 1 : k == K_CX ? EN_NCX - 1
            : k == K_LANE ? EN_NDRUM - 1 : k == K_LCH ? 100 : 0;
    }
}

static void knob_text(int k, char *b)
{
    int v = knob_get(k);
    if (k < P_NPARAMS) {
        en_param_text(k, v, b);
    } else if (k == K_LEDS) {                    /* On: the keys, and the unlit buttons glow; Keys: no glow */
        const char *n = v == 2 ? "Keys" : v ? "On" : "Off";
        while ((*b++ = *n++))
            ;
    } else if (k == K_TRANSITION) {
        const char *n=v?"Restart":"Blend"; while((*b++=*n++));
    } else if (k == K_CPU) {
        itoa_u((uint32_t)v, b);
        while (*b)
            b++;
        *b++ = '%';
        *b = 0;
    } else if (k == K_JRP || k == K_JRIN || k == K_DAY || k == K_SCR) {
        const char *n = k == K_SCR ? (v == 2 ? "Light" : v ? "Dark" : "Auto") : k == K_DAY ? DAY_NAME[v] : k == K_JRP ? piece_name(v) : v ? "In" : "Out";
        while ((*b++ = *n++))
            ;
    } else if (k == K_SLOT) {
        itoa_u((uint32_t)v + 1u, b);
    } else if (k == K_CQ || k == K_CX) {
        en_param_text((k == K_CQ ? P_CQ0 : P_CX0) + ui.slot, v, b);
    } else if (k == K_LANE) {
        const char *n = LANE_NAME[(unsigned)v < EN_NDRUM ? v : 0];
        while ((*b++ = *n++))
            ;
    } else if (k == K_LCH) {
        itoa_u((uint32_t)v, b);
        while (*b)
            b++;
        *b++ = '%';
        *b = 0;
    } else if (k == K_FILTER) {                  /* Off in the middle; Shut (the low-pass) down, Open up, 0..100 */
        const char *n = v < 0 ? "Shut " : "Open ";
        if (!v) {
            n = "Off";
            while ((*b++ = *n++))
                ;
            return;
        }
        while (*n)
            *b++ = *n++;
        itoa_u((uint32_t)(v < 0 ? -v : v) * 2u, b);
    } else if (k >= K_DUB && k <= K_SPACE) {     /* 0: the piece as it is; more or less of it, -100..+100 */
        if (v)
            *b++ = v < 0 ? '-' : '+';
        itoa_u((uint32_t)(v < 0 ? -v : v) * 2u, b);
    } else if (k == K_MODE) {
        const char *n = mode_name();
        while ((*b++ = *n++))
            ;
    } else if (k == K_PLAY) {
        const char *n = v ? "Loop" : "Endless";
        while ((*b++ = *n++))
            ;
    } else if (k == K_CHORUS) {
        if (v)
            itoa_u((uint32_t)v, b);
        else
            b[0] = 'O', b[1] = 'f', b[2] = 'f', b[3] = 0;
    } else if (k == K_SAVE) {                    /* changed since the last save: "Save" (turn it); else "Saved" */
        const char *n = v ? "Save" : "Saved";
        while ((*b++ = *n++))
            ;
    } else {
        b[0] = 0;
    }
}

static void set_mode(int m);
static void do_save(void)                       /* SAVE or GLO held, or Setup's KNOB 4 turned */
{
    if (project_save() == 0) {
        dark_protect_edits = ui.dirty = 0;
        say("SAVED", 0);
    } else {
        warn("NOT SAVED", "FLASH ERROR");
    }
}
static void knob_set(int k, int v)
{
    int lo, hi;
    if (k == K_CPU || k == K_NONE)
        return;
    knob_range(k, &lo, &hi);
    v = v < lo ? lo : v > hi ? hi : v;
    if (v == knob_get(k) && !(k == P_SEQ2OCT && s2_shift()))   /* (Sequence 2's Octave, shifted: the hand makes what
                                                               * it shows home, even unchanged) */
        return;
    if (k < P_NPARAMS) {
        int was = proj.par[k];
        if (k == P_SEQ2OCT && en_s2oct_shift)
            ui.s2_hand = 1;
        proj.par[k] = (int16_t)v;
        en_set(k, v);
        if (k == P_PMODE && (was & EN_PLOOP) && !(v & EN_PLOOP))
            en_prog_rotate();                    /* (from Loop, by hand: the slot playing up to slot 1) */
    } else if (k == K_TRANSITION) {
        ui.restart=(uint8_t)v; return;
    } else if (k == K_LEDS) {
        proj.leds = (uint8_t)v;
    } else if (k == K_SCR) {                     /* (kpal follows it at the next frame: pal_sync) */
        proj.light = (uint8_t)(((v < 0 ? 0 : v > 2 ? 2 : v) + 2) % 3);   /* (packs: 2, as the piece is) */
    } else if (k == K_SLOT) {
        ui.slot = (uint8_t)v;
        return;                                  /* (only where the page looks: nothing saved) */
    } else if (k == K_DAY) {                     /* (not saved: off at every start) */
        dy_set(v);
        return;
    } else if (k == K_JRP) {
        ui.jr_cur = (uint8_t)v;
        return;
    } else if (k == K_JRIN) {                    /* (not saved, as the stay. The last one in stays in) */
        const uint8_t o = v ? ui.jr_out & (uint8_t)~(1u << ui.jr_cur) : ui.jr_out | (uint8_t)(1u << ui.jr_cur);
        if (o != UINT8_MAX)                    /* legacy Journey mask has eight bits */
            ui.jr_out = o;
        return;
    } else if (k == K_CQ || k == K_CX) {
        slot_write(ui.slot);
        knob_set((k == K_CQ ? P_CQ0 : P_CX0) + ui.slot, v);
        if (k == K_CQ && !v) {                   /* Empty: a gap (the chord before it held) */
            knob_set(P_CR0 + ui.slot, 0);
            knob_set(P_CX0 + ui.slot, 0);
        }
        return;
    } else if (k == K_LANE) {
        ui.lane = (uint8_t)v;
        return;
    } else if (k == K_LCH) {
        knob_set(P_SCH0 + lane_seq(ui.lane), v);
        return;
    } else if (k >= K_FILTER && k <= K_SPACE) {
        ui.mac[k - K_FILTER] = (int8_t)v;
        en_macro(k - K_FILTER, v);
        return;                                  /* (for playing: nothing saved) */
    } else if (k == K_CHORUS) {
        ui.chorus = (uint8_t)v;
        en_chorus(v);
        return;                                  /* (for playing: nothing saved) */
    } else if (k == K_MODE) {                    /* (the knob: the place in MODE_ORDER) */
        set_mode(MODE_ORDER[v]);
        return;
    } else if (k == K_PLAY) {                    /* (the walk's character kept) */
        knob_set(P_PMODE, (proj.par[P_PMODE] & 3) | (v ? EN_PLOOP : 0));
        return;
    }
    mark_dirty();
}

/* knob acceleration by speed (X0X's): a few clicks are one step each however quick, so small
 * corrections stay exact; a longer quick turn speeds up to 8 a detent, so half a turn sweeps 0-100.
 * Small ranges never accelerate. */
static uint8_t accel_off;              /* the host simulator's "spin": exact steps */
static int32_t accel(int role, int32_t s, int range)
{
    uint32_t now = plat_ms(), dt = now - ui.enc_t[role], a = (uint32_t)(s < 0 ? -s : s), m;
    ui.enc_t[role] = now;
    if (!a)
        return s;
    if (a > 1)
        dt /= a;                                      /* per detent */
    ui.enc_run[role] = (uint8_t)(dt < 60u ? (ui.enc_run[role] + a > 255u ? 255u : ui.enc_run[role] + a) : a);
    if (range <= 24 || accel_off || ui.enc_run[role] < 4u)
        return s;
    m = dt < 12u ? 8u : dt < 25u ? 5u : dt < 45u ? 3u : 1u;
    if (range < 100 && m > 3u)
        m = 3u;
    return s * (int32_t)m;
}

static void turn(int role, int k, int32_t e)
{
    int lo, hi;
    if (!e || k == K_NONE || k == K_CPU)
        return;
    if (k == K_SAVE) {                           /* a turn, either way: saved */
        do_save();
        return;
    }
    knob_range(k, &lo, &hi);
    if (lo < 0 && hi > 0 && hi - lo >= 10) {     /* (1.3.0) a centred knob: a notch at 0, three clicks to leave it */
#define NOTCH 2                                  /* (the clicks out of 0 held back) */
        static int8_t held[16];
        static uint32_t held_t[16];
        int v = knob_get(k), n, r = role & 15;
        if (v == 0) {                            /* (clicks out of 0 held back, NOTCH of them, one way, close together) */
            int32_t a = e > 0 ? e : -e, dir = e > 0 ? 1 : -1;
            if (plat_ms() - held_t[r] > 700u || (held[r] > 0) != (dir > 0))
                held[r] = 0;
            held_t[r] = plat_ms();
            while (a > 0 && (held[r] > 0 ? held[r] : -held[r]) < NOTCH)
                held[r] = (int8_t)(held[r] + dir), a--;
            if (!a)
                return;
            e = dir * a;
            held[r] = 0;
        }
        n = v + accel(role, e, hi - lo);
        knob_set(k, (v > 0 && n < 0) || (v < 0 && n > 0) ? 0 : n);   /* (and it stops at 0 on the way through) */
        return;
    }
    knob_set(k, knob_get(k) + accel(role, e, hi - lo));
}

/* ------------------------------------------------------------- the pool --- */
static void set_mode(int m)
{
    m = (m % EN_NMODES + EN_NMODES) % EN_NMODES;
    proj.par[P_MODE] = (int16_t)m;
    proj.pool = EN_MODE_POOL[m];
    en_set(P_MODE, m);
    en_pool(proj.pool);
    say("MODE", EN_MODE_NAME[m]);
    mark_dirty();
}

/* the voices: ALGORITHM on a layer's page steps through that layer's (round: after the last, the first) */
/* (BERLIN) the page's brightness knob (the filter motion's): its knob index, its layer, its units an octave; -1: none */
static int bright_of(int v, int *layer, float *per_oct)
{
    switch (v) {
    case V_CSND: *layer = 0, *per_oct = 25.0f; return 0;   /* the Drone's Colour (2 octaves a 50) */
    case V_PSND: *layer = 1, *per_oct = 18.18f; return 0;  /* the Sequence's Cutoff (0.055 an octave a unit) */
    case V_BSND: *layer = 2, *per_oct = 25.0f; return 0;   /* the Lead's Tone */
    case V_DSND: *layer = 3, *per_oct = 18.18f; return 0;  /* Sequence 2's Cutoff */
    case V_NSND2: *layer = 4, *per_oct = 50.0f; return 0;  /* the Atmosphere's Colour */
    default: return -1;
    }
}
static int knob_dot(int v)                       /* the knob's value where its filter is now (-999: no such knob) */
{
    int layer, p, lo, hi;
    float per;
    const int k = bright_of(v, &layer, &per);
    if (k < 0)
        return -999;
    p = VIEW_KNOB[v][k];
    lo = en_param_info(p)->lo, hi = en_param_info(p)->hi;
    {
        const float x = (float)proj.par[p] + en_fo[layer] * per;
        return x < (float)lo ? lo : x > (float)hi ? hi : (int)(x + (x >= 0.0f ? 0.5f : -0.5f));
    }
}

static int view_voice(int v)
{
    v = page_of(v);
    return v == V_CHORD ? P_CVOICE : v == V_TEXTURE ? P_SVOICE : v == V_BASS ? P_LVOICE : v == V_DRUMS ? P_S2VOICE : -1;
}
static void set_voice(int p, int v)
{
    const en_param_t *pi = en_param_info(p);
    char t[12];
    int n = pi->hi - pi->lo + 1;
    v = ((v - pi->lo) % n + n) % n + pi->lo;
    proj.par[p] = (int16_t)v;
    en_set(p, v);
    en_param_text(p, v, t);
    say("VOICE", t);
    mark_dirty();
}

static void mac_home(void)                       /* (the user, 2026-10-28) a piece from the master actions at 0 (the
                                                  * engine's own, at its regrow) */
{
    int i;
    for (i = 0; i < EN_NMAC; i++)
        ui.mac[i] = 0;
    if (ui.chorus) {                             /* ((1.3) and the Chorus) */
        ui.chorus = 0;
        en_chorus(0);
    }
}

static void set_piece(int i)                    /* the piece playing kept as it is; piece i as it was left */
{
    mac_home();
    project_piece(i);                            /* (after a change of bank: nothing kept, project.c's bank_stale) */
    project_activate(ui.restart ? EN_SCENE_RESTART : EN_SCENE_BLEND, (uint16_t)plat_ms());
    oct_home_take();
    say_as("PIECE", piece_name(proj.piece), 0);
    sp_piece();                                  /* a screen reader: the piece with its key and tempo */
    mark_dirty();
    undo_clear();                                /* (0.5) another piece: nothing to go back to */
}
static void set_piece_bank(int b, int i)        /* (packs) piece i of bank b (0 the eight, 1 the pack's) */
{
    if (project_bank(b))
        memset(ui.sig, 0, sizeof ui.sig);        /* (other names, perhaps another screen: all drawn again) */
    set_piece(i);
}
static void set_piece_ring(int e)               /* PRESET selects the scene parent. */
{
    const int n = ((int)proj.piece + e % NPIECES + NPIECES) % NPIECES;
    if (n != proj.piece || bank)
        set_piece_bank(0, n);
}

/* ----------------------------------------------------------- PERFORM --- */
/* (1.3, the Performance release; the user: "stay on perform and manipulate the track while it generates melody ...
 * I don't really care about the mutings. I'd prefer lots of effects") SEL's mode: every key from F3 up an effect,
 * as long as the key is held, several together; no REC to hold, no layer's mute. The white keys four groups of four
 * (rhythm, echo, space, colour), the black keys a fifth in the keyboard's own groups (3 2 3 2 1). REC tapped with
 * keys held: those stay on (latched; all of them latched already: let go); REC alone: every latch let go.
 * A key that does something is lit, dark while held, blinking while latched.
 * What a key does (d): under 100 one of the grid's effects (EN_FX_*), 100 + a move (EN_MV_*), 200 + one of the old
 * PERFORM's moves (EN_PF_*), PK_SOON: an effect 1.3 has yet to build (the key dark, nothing said) */
#define PERF_N 27
#define PK_SOON 255
enum { PG_RHYTHM, PG_ECHO, PG_SPACE, PG_COLOUR, PG_BLACK, PG_N };
static const struct {
    const char *name;
    uint8_t d, g;
} PKEY[PERF_N] = {
    {"Stutter", EN_FX_STUTTER, PG_RHYTHM},                 {"Ceo", EN_FX_TAKEOFF, PG_BLACK},
    {"Half time", EN_FX_HALF, PG_RHYTHM},            {"Fras", EN_FX_TWITTER, PG_BLACK},
    {"Gate", EN_FX_GATE, PG_RHYTHM},                 {"Sweep", EN_FX_SWEEP, PG_BLACK},
    {"Roll", EN_FX_ROLL, PG_RHYTHM},
    {"Repeat", EN_FX_REPEAT, PG_ECHO},               {"Rise", 100 + EN_MV_RISE, PG_BLACK},
    {"Macalla", EN_FX_SUPERNOVA, PG_ECHO},           {"Close", 100 + EN_MV_CLOSE, PG_BLACK},
    {"Tape stop", EN_FX_TAPESTOP, PG_ECHO},
    {"Reverse", EN_FX_REVERSE, PG_ECHO},                   {"Octave", EN_FX_OCTAVE, PG_BLACK},
    {"Reverb", EN_FX_REVERB, PG_SPACE},              {"Dive", EN_FX_DIVE, PG_BLACK},
    {"Shimmer", EN_FX_SHIMMER, PG_SPACE},            {"Ring", EN_FX_RING, PG_BLACK},
    {"Freeze", EN_FX_FREEZE, PG_SPACE},
    {"Wash", EN_FX_WASH, PG_SPACE},                  {"Vinyl", EN_FX_VINYL, PG_BLACK},
    {"Flange", EN_FX_FLANGE, PG_COLOUR},                  {"Comb", EN_FX_COMB, PG_BLACK},
    {"Phaser", EN_FX_PHASER, PG_COLOUR},
    {"Drive", EN_FX_DRIVE, PG_COLOUR},               {"Drop", 200 + EN_PF_DROP, PG_BLACK},
    {"Crush", EN_FX_CRUSH, PG_COLOUR},
};
/* (1.3) an effect's CC: the low octave's twelve keys 20-31, the fifteen above 102-116 (both runs undefined in MIDI,
 * so no keyboard's own pedal or wheel lands on one). 64 and over: held; under: let go */
static int pkey_cc(int k) { return k < 12 ? 20 + k : 102 + k - 12; }
static int cc_pkey(int n) { return n >= 20 && n < 32 ? n - 20 : n >= 102 && n < 102 + PERF_N - 12 ? n - 102 + 12 : -1; }
/* (1.2's PERFORM, kept for the USB link alone: LK_PERF's fifteen, the layers muted (0-4), the moves held (5-9), the
 * layers soloed (10-14), and LK_FORGET. No key reaches them now) */
#define LPERF_N 15
static const char *const LPERF_NAME[LPERF_N] = {"DRONE", "SEQ", "LEAD", "SEQ 2", "ATMOS", "SWEEP", "OPEN", "SHUT",
                                                "DROP", "ECHO", "DRONE", "SEQ", "LEAD", "SEQ 2", "ATMOS"};
/* each layer's mute (EN_M_*), in the meters' order: Sequence 2 is two of the engine's bits (DUB-1's kick and hats) */
static const uint32_t LAYER_MUTE[NLAYER] = {EN_M_CHORD, EN_M_PINGS, EN_M_BASS, EN_M_KICK | EN_M_HATS, EN_M_NOISE};
#define DAY_SHOWER 84                            /* (the shower's amount, as a CC) */
#define ALL_MUTE (EN_M_CHORD | EN_M_PINGS | EN_M_BASS | EN_M_KICK | EN_M_HATS | EN_M_NOISE)
static void fx_send(void)                        /* all that is held, to the engine: the grid's (ui.fx), the black
                                                  * keys' (ui.bfx, ui.mv), the link's moves, and PERFORM's keys,
                                                  * held or latched */
{
    uint32_t on = (ui.perf ? ui.pheld | ui.platch : 0u) | ui.pcc, fx = 0, mv = 0, pf = 0, hand;
    int i;
    /* (1.3) by hand (PERFORM's keys, the grid's that PERFORM has too): each change a CC out, on channel 16, with
     * MIDI out on. A CC's own are not sent back */
    hand = ui.perf ? ui.pheld | ui.platch : 0u;
    for (i = 0; i < PERF_N; i++)
        if (PKEY[i].d < 100 && ((ui.fx | ui.bfx) >> PKEY[i].d & 1u))
            hand |= 1u << i;
    if (proj.par[P_MIDI])
        for (i = 0; i < PERF_N; i++)
            if ((hand ^ ui.pout) >> i & 1u)
                plat_midi_out(0x0Bu | 0xBFu << 8 | (uint32_t)pkey_cc(i) << 16 | (hand >> i & 1u ? 127u : 0u) << 24);
    ui.pout = hand;
    ui.pnow = hand | ui.pcc;
    for (i = 0; i < PERF_N; i++)
        if (on >> i & 1u) {
            const int d = PKEY[i].d;
            /* (1.4) its amount, sent before it is held: full by hand (a key, the grid, a black key), a CC's by its
             * value. Half time, Freeze and Octave are switches: the engine makes nothing of theirs; Drop has none */
            const int e = d < 100 ? d : d == 100 + EN_MV_RISE ? 32 : d == 100 + EN_MV_CLOSE ? 33 : -1;
            const int byhand = (hand >> i & 1u) || (e == 32 && ui.mv & EN_MV_RISE) || (e == 33 && ui.mv & EN_MV_CLOSE);
            const int want = byhand || ui.pamt[i] < 64 ? 127 : ui.pamt[i];
            if (d == PK_SOON)
                continue;
            if (e >= 0 && want != (ui.psent[e] ? ui.psent[e] : 127)) {
                ui.psent[e] = (uint8_t)want;
                en_amt(e, want);
            }
            if (d < 100)
                fx |= 1u << d;
            else if (d < 200)
                mv |= (uint32_t)(d - 100);
            else
                pf |= (uint32_t)(d - 200);
        }
    if (ui.shower && !((ui.fx | ui.bfx | fx) >> EN_FX_TWITTER & 1u)) {   /* (1.4) the day's shower: Fras, lightly,
                                                  * unless a hand or a CC has it */
        if (ui.psent[EN_FX_TWITTER] != DAY_SHOWER)
            ui.psent[EN_FX_TWITTER] = DAY_SHOWER, en_amt(EN_FX_TWITTER, DAY_SHOWER);
        fx |= 1u << EN_FX_TWITTER;
    }
    en_fx(ui.fx | ui.bfx | fx);
    en_move(ui.mv | mv);
    en_perf(ui.moves | pf);
}
/* (1.4) THE JOURNEY's glide: one piece into the next without two playing at once (there isn't the load for a
 * crossfade). Over 16 bars the layers thin out into the echo and the plate (the Lead, Sequence 2, Sequence 1, then the
 * Drone and the Atmosphere eased), the tempo eases across under the tail, the piece changes with nothing sounding but
 * that tail, and the new piece's layers come in: the Drone and the Atmosphere, Sequence 1, Sequence 2, the Lead. The
 * layers held out are laid over the hand's mutes, never stored in them. A touch ends it: before the change, the piece
 * stays; after, the new one whole at once. The change is set_piece's without its save: nothing is marked to be
 * saved, so a journey never writes the flash */
#define JR_THIN (EN_M_CHORD | EN_M_NOISE)        /* (eased by the engine: en_thin; the rest stop sounding new notes) */
static struct {
    uint8_t on, to, changed, n;                  /* gliding; the piece it goes to; changed yet; bars into it */
    int16_t tempo;                               /* the tempo sent last, easing */
    uint32_t mask;                               /* the layers held out now (EN_M_*) */
    uint32_t bar, six;                           /* the engine's bar last seen; the sixteenth the tempo's ease began */
    uint32_t act;                                /* the last touch when it began (another ends it) */
    uint8_t stay, piece, pb;                     /* the stay (JR_MIN's); the piece it is on; the phrase's bar last
                                                  * seen (the set list: ui.jr_out) */
    uint32_t since;                              /* the stay's start: the piece's arrival, or the last touch */
} jr;
static void perf_mutes(void)                     /* to the engine: the mutes, and with a solo, all but it */
{
    en_mute(ui.mutes | (ui.solo ? ALL_MUTE & ~ui.solo : 0u) | (jr.mask & ~JR_THIN));
}
static int perf_sounds(int i)                    /* layer i (0..4) heard: not muted, not soloed out */
{
    if (ui.solo && !(ui.solo & LAYER_MUTE[i]))
        return 0;
    return (ui.mutes & LAYER_MUTE[i]) != LAYER_MUTE[i];
}
static void set_view(int v);

static void lead_forget(void)                    /* (PERFORM's SAVE, the link's LK_FORGET) the Lead forgets its ideas and its theme */
{
    en_lead_forget();
    say("LEAD", "FORGOTTEN");
    card_show("LEAD FORGOTTEN", "new ideas", K_BASS, 0);
}
static void link_perf(int i, int down)           /* (the link's LK_PERF, 1.2's fifteen) */
{
    if (i < 0 || i >= LPERF_N)
        return;
    if (i >= 10) {                               /* a solo: on or off, a press each */
        uint32_t m = LAYER_MUTE[i - 10];
        if (!down)
            return;
        ui.solo ^= m;
        perf_mutes();
        if (ui.solo & m)
            say("SOLO", LPERF_NAME[i]);
        else if (ui.solo)                        /* (one let go, others still soloed) */
            say(LPERF_NAME[i], "SOLO OFF");
        else
            say("SOLO", "OFF");
        return;
    }
    if (i < 5) {                                 /* the chord, pings, bass, kick, hats: a mute (the levels kept) */
        if (!down)
            return;
        if ((ui.mutes & LAYER_MUTE[i]) == LAYER_MUTE[i])   /* (Sequence 2: both its bits out, back) */
            ui.mutes &= ~LAYER_MUTE[i];
        else
            ui.mutes |= LAYER_MUTE[i];
        perf_mutes();
        say(LPERF_NAME[i], (ui.mutes & LAYER_MUTE[i]) == LAYER_MUTE[i] ? "OFF" : "ON");
        return;
    }
    if (down)
        ui.moves |= 1u << (i - 5);
    else
        ui.moves &= ~(1u << (i - 5));
    fx_send();
    if (down)
        say(LPERF_NAME[i], 0);
}

static void set_view(int v);
static void perf_set(int on)                     /* on: the mixer on the knobs; off: back to the page */
{
    ui.perf = (uint8_t)on;
    if (on) {
        if (ui.view != V_MIX && ui.view != V_PERF)
            ui.perf_from = ui.view;
        set_view(V_PERF);
    } else {
        ui.moves = 0;                            /* every key and latch let go (and the link's moves) */
        ui.pheld = ui.platch = ui.pcc = 0;
        fx_send();
        if (ui.view == V_MIX || ui.view == V_PERF)
            set_view(ui.perf_from);
    }
    say("PERFORM", on ? "ON" : "OFF");
}

/* ------------------------------------------------------- the effects grid --- */
/* REC held: the white keys from F3 up are the sixteen effects (four groups of four: the echo, the filter,
 * the space, rhythm and noise), each as long as its key is held, even once REC is let go. A tap on REC alone
 * is still dub hold (REC's release does nothing once a key played) */
static const uint8_t FX_KEY[EN_NFX] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};
#define GRID_HOLD 300u                   /* ms of REC held before the grid shows */
static int grid_up(void) { return ui.fx || ((ui.btn >> B_REC & 1u) && plat_ms() - ui.down_t[B_REC] >= GRID_HOLD); }


/* ----------------------------------------------------------- the chords --- */
/* EDIT tapped: the Chords page, the eight coming: the walk's (teal: degrees, they follow the key), yours (white)
 * and gaps (the chord before held). KNOB 1 the slot, the keys its root (a walk's chord becomes yours, its kind and
 * type kept; a gap becomes a minor chord), KNOB 2 its kind (Empty: a gap), KNOB 3 its type, KNOB 4 Play:
 * Endless (slot 1 playing; on, all move up and the walk writes slot 8) or Loop (the slots in turn, to the last
 * that isn't a gap). The engine holds them (it writes the walk's): prog_take mirrors them into the project.
 * EDIT again, or any page's button: back. EDIT held: the next chord */
#define NEXT_HOLD 500u

static const char *slot_label(int i, char *nm)   /* written: its name; the walk's: the chord the scale gives it */
{
    if (slot_is_walk(i)) {
        int pcs[EN_NPAD + 1], iv[4], t[4], d = (proj.par[P_CR0 + i] - 1) % scale_steps(), k;
        en_chord_tones(proj.pool, proj.par[P_ROOT], d, t);
        en_voicing(proj.pool, d, proj.par[P_CX0 + i] & 1, iv);
        pcs[0] = t[0];
        for (k = 0; k < EN_NPAD; k++)
            pcs[k + 1] = (t[0] + iv[k]) % 12;
        return en_chord_name(pcs, EN_NPAD + 1, nm);
    }
    return en_chord_label(proj.par[P_CR0 + i], proj.par[P_CQ0 + i], proj.par[P_CX0 + i], nm);
}

static void set_view(int v);

static uint8_t edit_new;                         /* EDIT held on: the new progression made this hold */


/* ---------------------------------------------------------- the pattern --- */
/* the Drums button a third time: the Pattern page. KNOB 1 the lane (kick, shaker, open hat, rim), the white keys
 * its sixteen steps (a key, a step: on or off), a black key held with a white one: that step accented; KNOB 2
 * the accents' strength, KNOB 3 the lane's chance, KNOB 4 Play: Auto (generated, as ever) or Pattern. The first
 * edit takes the pattern over from what Auto plays. The arrangement still takes lanes out (a Break, a fill) */
static const uint8_t STEP_KEY[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};   /* the white keys */
/* (BERLIN, spec 13) the black keys in normal playing: an effect each while held, eight of the grid's and three moves
 * (EN_MV_*, coded 100 + the move) */
#define NBLACK 11
static const uint8_t BLACK_KEY[NBLACK] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};
static const uint8_t BLACK_DO[NBLACK] = {EN_FX_TAKEOFF, EN_FX_SUPERNOVA, EN_FX_TWITTER, EN_FX_REPEAT, EN_FX_SHIMMER,
                                         EN_FX_FREEZE, EN_FX_OCTAVE, EN_FX_RETURN, 100 + EN_MV_RISE, 100 + EN_MV_CLOSE,
                                         100 + EN_MV_TRANSPOSE};
/* (AISLING) the first three black keys (the user's OP1, OP2, OP3) named as the user asked: Ceo, Macalla, Fras */
static const char *const BLACK_NAME[NBLACK] = {"Ceo", "Macalla", "Fras", "Repeat", "Shimmer", "Freeze",
                                               "Octave", "Return", "Rise", "Close", "Transpose"};


static uint32_t lane_steps(int d) { return proj.par[P_SMODE] ? (uint32_t)(uint16_t)proj.par[P_SGATE0 + d] : en_seq_lane[d]; }


/* ------------------------------------------------------------ buttons --- */
static void set_view(int v)
{
    ui.view = (uint8_t)v;
    ui.touched = -1;
}

static void button(int b)
{
    int v;
    if (ui.perf && b == B_SAVE) {                /* (1.3) SAVE tapped in PERFORM: the Lead's FORGET, PERFORM kept
                                                  * (held, it still saves; the Noise page: from any other page) */
        lead_forget();
        return;
    }
    if (ui.perf && (b == B_HOME || b == B_ENV || b == B_ARP || b == B_LFO || b == B_SEQ || b == B_FX || b == B_GLO ||
                    b == B_SAVE || b == B_EDIT)) {   /* (1.3.0) a page's button leaves PERFORM: the keys the scale
                                                      * again, the page its first (SEL brings PERFORM back) */
        perf_set(0);
        set_view(V_DUB);
        if (b == B_HOME)
            return;
    }
    if (sound_of(ui.view) >= 0 && b == VIEW_BTN[ui.view]) {   /* the layer's button again: its sound page */
        set_view(sound_of(ui.view));
        return;
    }
    if (parent_of(ui.view) >= 0 && b == VIEW_BTN[parent_of(ui.view)]) {   /* again: the layer's next page; the last,
                                                                           * back to its first */
        set_view(next_page(ui.view));
        return;
    }
    if (b == B_FX && (ui.view == V_SPACE || ui.view == V_ESND)) {   /* FX again: the Echo page; again: back */
        set_view(ui.view == V_SPACE ? V_ESND : V_SPACE);
        return;
    }
    if (b == B_GLO && (ui.view == V_SETUP || ui.view == V_ARC || ui.view == V_SET)) {   /* GLO again: the Arc (how
                                                  * the piece builds); again: (1.4) the journey's Set list; again: back */
        if (ui.view == V_ARC)
            ui.jr_cur = (uint8_t)proj.piece;     /* (it opens on the piece playing) */
        set_view(ui.view == V_SETUP ? V_ARC : ui.view == V_ARC ? V_SET : V_SETUP);
        return;
    }
    if (b == B_HOME && ui.view == V_DUB) {       /* HOME again: the Key page (the key and the tempo); again: back */
        set_view(V_KEY);
        return;
    }
    for (v = 0; v < NPAGES; v++)                 /* a page's button: its page */
        if (VIEW_BTN[v] == b) {
            set_view(v);
            return;
        }
    switch (b) {
    case B_SEL:                                  /* PERFORM; again: back to the page it came from (0.5; a page's
                                                  * button leaves it too, for that page). Off the Mix page (D4
                                                  * held), back to PERFORM's */
        if (!ui.perf)
            perf_set(1);
        else if (ui.view == V_MIX)
            set_view(V_PERF);
        else
            perf_set(0);
        break;
    case B_EDIT:                                 /* (its release: edit_released, in input) */
        break;
    case B_PLAY:
        sp_tp.playing = !en_playing;
        sp_tp.play_t = plat_ms();
        if (en_playing) {
            en_play(0);
            say("RESTING", 0);
        } else {
            en_seed(plat_ms());
            en_play(1);
            say("PLAYING", 0);
        }
        break;
    case B_REC:
        if (plat_ms() - ui.down_t[B_REC] >= GRID_HOLD)
            break;                               /* held long enough for the grid: only a tap is dub hold */
        say("HOLD", en_frozen ? "OFF" : "ON");
        en_freeze(!en_frozen);                   /* the engine takes it at its next block */
        break;
    case B_SAVE:                                 /* the Noise page (saving: held, as GLO; or Setup's KNOB 4) */
        if (atm_view(ui.view)) {                 /* (SAVE again steps through: its sound, its Move page, back) */
            set_view(ui.view == V_NSND ? V_NSND2 : ui.view == V_NSND2 ? V_AMOVE : V_NSND);
        } else {
            ui.noise_from = (uint8_t)ui.view;
            set_view(V_NSND);
        }
        break;
    default: break;
    }
}

/* ---------------------------------------------------------- OCT- / OCT+ --- */
/* (the user, 2026-10-28) on the Sequence's, the Lead's and Sequence 2's pages (oct_layer): its octave, a step a tap
 * (on its release; none held on, none when both are down: so the update mode, both held 5 s, main_fm1.c, moves
 * nothing), said; lit while that octave is above (OCT+) or below (OCT-) its home, where the piece was loaded (oct_home).
 * The Drone's and the Atmosphere's pages, and pages of no layer: nothing. (The levels are SELECT's now, with the ring;
 * the mutes PERFORM's) */
#define OCT_SHOW 1200u                           /* the ring up after the last turn, then OCT_FADE fading */
#define OCT_FADE 250u
#define NO_OCT 0xFFu
static const uint8_t LAYER_LEVEL[NLAYER] = {P_CHORD, P_SEQ, P_LEAD, P_SEQ2, P_CRACKLE};
static const uint8_t LAYER_OCT[NLAYER] = {NO_OCT, P_SEQOCT, P_LOCT, P_SEQ2OCT, NO_OCT};
static const char *const LAYER_NAME[NLAYER] = {"DRONE", "SEQ", "LEAD", "SEQ 2", "ATMOS"};
static const char *const OCT_NAME[NLAYER] = {"", "SEQ OCTAVE", "LEAD OCTAVE", "SEQ 2 OCTAVE", ""};
static void oct_home_take(void)                  /* a piece loaded (or reset): its octaves, the lights' home */
{
    int l;
    for (l = 0; l < NLAYER; l++)
        if (LAYER_OCT[l] != NO_OCT)
            ui.oct_home[l] = (int8_t)proj.par[LAYER_OCT[l]];
}

static int oct_ring_on(uint32_t now)             /* the ring's layer + 1, while it shows on this page (else 0) */
{
    if (!ui.oct_ring || now >= ui.oct_until + OCT_FADE || oct_layer(ui.view) != ui.oct_ring - 1)
        return 0;
    return ui.oct_ring;
}


static int undo_restore(const undo_t *s, char *what, int cap)   /* only what differs: the rest doesn't hear it */
{
    const int endless = !(proj.par[P_PMODE] & EN_PLOOP);
    int p, n = 0, last = 0, i, k = 0;
    char v[12];
    for (p = 0; p < P_NPARAMS; p++)
        if (!undo_skip(p, endless) && proj.par[p] != s->par[p]) {
            proj.par[p] = s->par[p];
            en_set(p, proj.par[p]);
            last = p;
            n++;
        }
    if (proj.pool != s->pool) {
        proj.pool = s->pool;
        en_pool(proj.pool);
        last = P_MODE;
        n += n ? 0 : 1;                          /* (a mode: its pool and its number, one change) */
    }
    const int drones = drone_take_restore(s->drones);
    n += drones;
    if (n == 1 && !drones) {                     /* the one setting, and where it is now */
        const char *nm = en_param_info(last)->name;
        while (*nm && k < 14 && k < cap - 1)
            what[k++] = *nm++;
        en_param_text(last, proj.par[last], v);
        if (k < cap - 1)
            what[k++] = ' ';
        for (i = 0; v[i] && k < cap - 1; i++)
            what[k++] = v[i];
        what[k] = 0;
    } else {
        const char *set = n == 1 ? " drone edit" : " settings";
        itoa_u((uint32_t)n, what);
        while (what[k])
            k++;
        for (i = 0; set[i] && k < cap - 1; i++)
            what[k++] = set[i];
        what[k] = 0;
    }
    return n;
}
static void undo_step(int redo)                  /* HOME held, OCT- or OCT+ */
{
    const char *head = redo ? "REDO" : "UNDO";
    char t[24];
    undo_close();
    if (!(redo ? ud.rn : ud.un)) {
        say(head, "NOTHING");
        card_show(redo ? "NOTHING TO REDO" : "NOTHING TO UNDO", 0, K_DIM, 0);
        return;
    }
    undo_capture(&ud.shadow);                    /* (as it is now: the other way back. Restored first, because
                                                  * with the array full the two share a place) */
    if (redo) {
        undo_restore(&ud.hist[UNDO_N - ud.rn], t, (int)sizeof t);
        ud.hist[ud.un] = ud.shadow;
        ud.rn--, ud.un++;
    } else {
        undo_restore(&ud.hist[ud.un - 1], t, (int)sizeof t);
        ud.hist[UNDO_N - 1 - ud.rn] = ud.shadow;
        ud.un--, ud.rn++;
    }
    undo_capture(&ud.shadow);
    ui.dirty = 1;                                /* (saved at rest, as any edit: the stack itself never is) */
    say(head, t);
    card_show(head, t, K_ACC, 0);
}


/* (1.1) SLEEP, Setup's ALGORITHM (ZEN-1's and Penumbra's idea): off, or 15 or 30 minutes, 1, 2, 4 or 8 hours from the
 * last touch (a button, a key, a knob, a note from outside). The sound fades out over the last SLEEP_FADE (a touch
 * then: it comes back up, and the time starts again); then the music stops and the screen and the lights go dark. A
 * new press, key or turn wakes it (MIDI does not: a sequencer left running would): the screen back, the music again if
 * it was playing, faded in; that touch only wakes (sleep_input). Not saved: off at every start. The fade is a gain after MASTER (ui_gain_q12: main_fm1.c), so the USB audio input,
 * taken before MASTER, is not faded; it stops with the music */
#define NSLEEP 7
static const uint16_t SLEEP_MIN[NSLEEP] = {0, 15, 30, 60, 120, 240, 480};
static const char *const SLEEP_NAME[NSLEEP] = {"OFF", "15 MIN", "30 MIN", "1 HOUR", "2 HOURS", "4 HOURS", "8 HOURS"};
static const char *const SLEEP_SAID[NSLEEP] = {"sleep off", "sleep in 15 minutes", "sleep in 30 minutes",
                                               "sleep in 1 hour", "sleep in 2 hours", "sleep in 4 hours",
                                               "sleep in 8 hours"};
#define SLEEP_FADE 30000u                        /* the fade out, ms: by the gain's square, so it sounds even */
#define WAKE_FADE 1000u                          /* back up: the whole way in this at most */
#define WAKE_QUIET 300u                          /* woken: touches still only wake till none for this long */
volatile uint32_t ui_gain_q12 = 4096u;           /* the gain after MASTER, Q12 (the audio's: main_fm1.c, amb_host.c) */
static struct {
    uint8_t set;                                 /* SLEEP_MIN's index */
    uint8_t asleep, was_playing;
    uint8_t waking;                              /* woken: the touch that woke it not let through yet */
    uint32_t gain_t, quiet_t;                    /* the gain's last step; woken, the last touch */
} sl;


/* (1.2; the idea is Unholy Union's, Bunker's and Tessera's, the code ours) Evolve's timing, HOME's ALGORITHM: its
 * nudges now and then on a phrase's start, as before, or on every 4th, 8th, 16th or 32nd bar line from the top, every
 * time (Evolve above 40, as ever; at 40 and under, none). Saved, for every piece (proj.evbars); the patterns' own small
 * changes (seq_vary) keep their times */
#define NEVB 5
static const uint8_t EVB_BARS[NEVB] = {0, 4, 8, 16, 32};
static const char *const EVB_NAME[NEVB] = {"NOW AND THEN", "EVERY 4 BARS", "EVERY 8 BARS", "EVERY 16 BARS",
                                           "EVERY 32 BARS"};
static const char *const EVB_SAID[NEVB] = {"evolve now and then", "evolve every 4 bars", "evolve every 8 bars",
                                           "evolve every 16 bars", "evolve every 32 bars"};
static int evb(void) { return proj.evbars < NEVB ? proj.evbars : 0; }


/* (1.2; the idea is Penumbra's, the code ours) MIDI CCs, any channel, USB and the TRS jack: 16-19 (General Purpose 1-4)
 * the four knobs of the page on screen, as KNOB 1-4; 74-79 HOME's four and PERFORM's two, whatever the page: Filter,
 * Evolve, Motion, Drift, Wet, Energy. A CC sets the value outright, 0..127 across the knob's range (the centred ones:
 * 64 is 0), and is a touch, as a note. (1.3) 20-31 and 102-116: PERFORM's 27 effects, a CC a key (pkey_cc). Never SAVE (a DAW's stream would wear the flash); Setup's Lights, Tune and MIDI
 * out are left alone too */
#define CC_PAGE 16
#define CC_FIXED 74
static const uint16_t CC_FIXED_K[7] = {K_FILTER, P_EVOLVE, P_MOTION, P_DRIFT, K_DUB, K_ENERGY, K_CHORUS};
static void cc_in(int n, int v)
{
    int k = K_NONE, j = -1, lo, hi;
    if ((k = cc_pkey(n)) >= 0) {                 /* (1.3) an effect, held while its CC is 64 or over: on any page */
        const uint32_t b = 1u << k;
        if (v >= 64) {                           /* (1.4) 64..127 its amount too: 127 full, as 1.3 */
            const int was = ui.pamt[k];
            ui.pamt[k] = (uint8_t)(v > 127 ? 127 : v);
            if (!(ui.pcc & b)) {
                ui.pcc |= b;
                fx_send();
                say(PKEY[k].name, 0);
            } else if (was != ui.pamt[k])
                fx_send();
        } else if (v < 64 && (ui.pcc & b)) {
            ui.pcc &= ~b;
            fx_send();
        }
        ui.act_t = plat_ms();
        return;
    }
    k = K_NONE;
    if (n >= CC_PAGE && n < CC_PAGE + 4) {
        if (grid_up())
            return;                              /* (the grid on the screen: the knobs rest, as by hand) */
        j = n - CC_PAGE;
        k = VIEW_KNOB[ui.view][j];
    } else if (n >= CC_FIXED && n < CC_FIXED + 7) {
        k = CC_FIXED_K[n - CC_FIXED];
    }
    if (k == K_NONE || k == K_CPU || k == K_SAVE || k == K_LEDS || k == K_SCR || k == P_TUNE || k == P_MIDI)
        return;
    knob_range(k, &lo, &hi);
    knob_set(k, lo + (v * (hi - lo) + 63) / 127);
    if (j >= 0) {                                /* (the page's knob: lit, its help, as a turn by hand) */
        ui.touched = (int8_t)j;
        ui.touch_until = plat_ms() + 1200u;
    }
    ui.act_t = plat_ms();                        /* (a touch, as a note: the sleep timer waits) */
}

/* MIDI in (USB and the TRS jack): notes on any channel play the Lead (they added or removed their note from the scale up
 * to 0.3: the scale is the Key page's now); clock and start / stop drive the grid */
static void midi_in(void)
{
    uint32_t pkt;
    while (plat_midi_in(&pkt)) {
        uint32_t st = (pkt >> 8) & 0xFFu, n = (pkt >> 16) & 0x7Fu, v = pkt >> 24;
        if (st == 0xF8u || st == 0xFAu || st == 0xFBu || st == 0xFCu)
            en_clock(st == 0xF8u ? EN_CLK_TICK : st == 0xFAu ? EN_CLK_START : st == 0xFBu ? EN_CLK_CONTINUE : EN_CLK_STOP);
        else if ((st & 0xF0u) == 0x90u || (st & 0xF0u) == 0x80u) {
            en_lead_midi((int)n, (st & 0xF0u) == 0x90u && v);
            if ((st & 0xF0u) == 0x90u && v)      /* (1.1) a note played from outside is a touch: the sleep timer waits
                                                  * (asleep, MIDI never reaches here: sleep_input) */
                ui.act_t = plat_ms();
        }
        else if ((st & 0xF0u) == 0xB0u && (n == 120u || n == 123u)) {
            en_lead_midi(-1, 0);                 /* (all sound off, all notes off: a DAW's stop, say) */
            if (ui.pcc) {                        /* (1.3: and the effects a CC held) */
                ui.pcc = 0;
                fx_send();
            }
        }
        else if ((st & 0xF0u) == 0xB0u)
            cc_in((int)n, (int)v);               /* (1.2) */
        else if ((st & 0xF0u) == 0xC0u && n < NPIECES * (pack_have() ? 2u : 1u)) {   /* (packs: 8-15 the pack's) */   /* (1.1, Penumbra's idea) program change 0-7, any
                                                  * channel: that piece, as PRESET turned to it. The one playing:
                                                  * nothing (a DAW sends it at every clip's start; not grown again) */
            if ((int)n != proj.piece + NPIECES * bank)
                set_piece_bank((int)n / NPIECES, (int)n % NPIECES);
            ui.act_t = plat_ms();                /* (a touch, as a note: the sleep timer waits) */
        }
    }
}


#define RESET_HOLD 1500u                 /* GLO held on: the piece back to its recipe */

/* NUDGE: a layer's button held (ENV the Drone, ARP the Sequence, LFO the Lead, SEQ Sequence 2): its sound a small step
 * further, a few of its values each a few units, a walk pulled back to the piece's recipe (the further a value has
 * gone, the likelier it steps back), so nudges explore round the piece's sound and never wander off. The biggest
 * change said, and the layer's sound page shown, that knob lit. Evolve nudges by itself: now and then on a phrase's
 * first bar, one layer, a smaller step (nudge_tick) */
#define NUDGE_HOLD 500u
#define SHAKE_HOLD 1500u                  /* held on: a shake (a new voice, every value a big step) */
#define NNUDGE 6
#define NHAND 5                                  /* (0.5) those a held button nudges: SAVE held saves now, so the Atmosphere
                                                  * moves by Evolve and HOME's shake only */
static const uint8_t NUDGE_BTN[NNUDGE] = {B_ENV, B_ARP, B_LFO, B_SEQ, B_FX, B_SAVE};
static const char *const NUDGE_NAME[NNUDGE] = {"DRONE", "SEQ", "LEAD", "SEQ 2", "SPACE", "ATMOS"};
static const uint8_t NUDGE_PAR[NNUDGE][6] = {   /* (BERLIN) each layer its own sound, never its sends, octave or the
                                                  * piece's frame (the Lead's reverb and echo stay where set: the user) */
    {P_CATT, P_CCOL, P_CRES, P_DREL, P_PHASER, P_PEDAL},   /* the Drone */
    {P_CUTOFF, P_DECAY, P_SACCENT, P_CUTOFF, P_DECAY, P_SACCENT},   /* the Sequence */
    {P_LTONE, P_LATT, P_VIB, P_GLIDE, P_LTONE, P_VIB},   /* the Lead */
    {P_S2CUT, P_S2DEC, P_S2CUT, P_S2DEC, P_S2CUT, P_S2DEC},   /* Sequence 2 */
    {P_ECHO, P_FEEDBACK, P_REVERB, P_SIZE, P_CLOUD, P_ECHO},   /* (the space: FX; its shake, a new echo time) */
    {P_NCOL, P_NGRAIN, P_NTUNE, P_NROOM, P_NCOL, P_NGRAIN},   /* (the noise: SAVE; its shake, a new character) */
};
static uint32_t nudge_seed = 0x9E3779B9u;

enum { NUDGE_EVOLVE, NUDGE_HAND, NUDGE_SHAKE };
/* how a nudge goes: EVOLVE (Evolve's, 1-2 values, half steps, nothing said), HAND (the button held: 3-4 values, steps
 * up to an eighth of the range), SHAKE (held on: a new voice or kit, and every value a big step). Each value walks
 * from where it is, pulled back to the recipe: back as likely as it is far from it, always back from a quarter of
 * the range away */
static uint8_t nudge_quiet;                      /* (HOME held on: the shakes all at once, said once, the page kept) */

#ifdef EN_HOST
static uint32_t ui_evolve_n, ui_evolve_bar;      /* Evolve's nudges so far, and the bar of the last */
#endif
/* (1.4) the journey: a stay on each piece (Setup's SELECT: off, 5, 10, 20 or 40 minutes), then the glide to the next
 * of the set list, on a phrase's start. A touch, or a piece picked, and the stay starts again. Not saved: off at
 * every start, as Sleep; nor is anything it does (the pieces are left as they were saved) */
#define NJR 5
static const uint8_t JR_MIN[NJR] = {0, 5, 10, 20, 40};
static const char *const JR_NAME[NJR] = {"OFF", "5 MIN", "10 MIN", "20 MIN", "40 MIN"};
static const char *const JR_SAID[NJR] = {"journey off", "journey, 5 minutes a piece", "journey, 10 minutes a piece",
                                         "journey, 20 minutes a piece", "journey, 40 minutes a piece"};
static uint32_t jr_touch(void) { return (int32_t)(ui.act_t - ui.turn_t) > 0 ? ui.act_t : ui.turn_t; }
static int jr_next(void)                         /* the set list's next piece after this one: -1, there's no other */
{
    int i;
    for (i = 1; i < NPIECES; i++)
        if (!(ui.jr_out >> (proj.piece + i) % NPIECES & 1u) && !piece_empty(bank, (proj.piece + i) % NPIECES))
            return (proj.piece + i) % NPIECES;
    return -1;
}
/* (1.4) the day and the weather: a slow round laid over whatever plays. The light: the plucks' filter, the pings'
 * tone and the plate's size, open by day, darker and closer at night; the pace: Density a few points; the weather:
 * the Atmosphere's level, three fronts a day, and at the heaviest a shower (Fras, lightly, 40 s at most). All as
 * offsets in the engine (en_day), so the piece's own values never move and nothing is marked to save. The time
 * runs while it plays; it begins at dawn. Off: every offset 0, and the sound as it was to the bit */
#define DAY_NP 5
static const uint8_t DAY_MIN[NDAY] = {0, 20, 60, 180};
static const struct { uint8_t p; int8_t day, night; } DAY_P[DAY_NP - 1] = {
    {P_CUTOFF, 8, -12}, {P_SWEEP, 6, -10}, {P_SIZE, 8, -10}, {P_DENSITY, 4, -6}};
static struct {
    uint32_t t, span, last, calc, sh_t;          /* ms into the day; a day; the tick before; the last sum; the shower's start */
    int8_t sent[DAY_NP];
    uint8_t wet;
} dy;

   /* 0 dawn, .25 noon, .5 dusk */
   /* -1 midnight .. 1 noon */

static void dy_send(float l, float w, int on)
{
    int i;
    for (i = 0; i < DAY_NP; i++) {
        const float v = !on ? 0.0f : i == DAY_NP - 1 ? -6.0f + 26.0f * w
                      : l > 0.0f ? l * (float)DAY_P[i].day : -l * (float)DAY_P[i].night;
        const int o = (int)(v + (v < 0.0f ? -0.5f : 0.5f));
        if (o != dy.sent[i])
            dy.sent[i] = (int8_t)o, en_day(i == DAY_NP - 1 ? P_CRACKLE : DAY_P[i].p, o);
    }
}
static void fx_send(void);
static void cv_disc(int32_t cx, int32_t cy, int32_t r, uint16_t c);
static void dy_set(int v)
{
    v = v < 0 ? 0 : v >= NDAY ? NDAY - 1 : v;
    if (v == ui.day)
        return;
    if (!ui.day)
        dy.t = 0;                                /* (from off: dawn) */
    else if (v)
        dy.t = (uint32_t)((float)dy.t * (float)DAY_MIN[v] / (float)DAY_MIN[ui.day]);   /* (the same hour) */
    ui.day = (uint8_t)v;
    dy.span = DAY_MIN[v] * 60000u;
    dy.last = plat_ms(), dy.calc = 0;
    if (!v) {
        dy_send(0.0f, 0.0f, 0);
        dy.wet = 0;
        if (ui.shower)
            ui.shower = 0, fx_send();
    }
}

/* the sun by day, the moon by night, on its arc at the top of the main page */

static void jr_send(void)
{
    perf_mutes();
    en_thin(jr.mask & JR_THIN);
}
static void jr_end(void)
{
    if (!jr.changed)                             /* (it stays: its own tempo back) */
        en_set(P_TEMPO, proj.par[P_TEMPO]);
    jr.on = 0;
    jr.mask = 0;
    jr.since = plat_ms();                        /* (the stay, from here) */
    jr.piece = (uint8_t)proj.piece;
    jr_send();
}
static int jr_go(int to)                         /* the glide to piece `to` begun: 0 if it can't be */
{
    to = (to % NPIECES + NPIECES) % NPIECES;
    if (jr.on || !en_playing || en_frozen || to == proj.piece)
        return 0;
    jr.on = 1, jr.to = (uint8_t)to, jr.changed = 0, jr.n = 0;
    jr.piece = (uint8_t)proj.piece;
    jr.bar = en_bar_no;
    jr.act = jr_touch();
    jr.tempo = proj.par[P_TEMPO];
    jr.mask = EN_M_BASS;                         /* the Lead first */
    jr_send();
    return 1;
}

static void jr_tick(void)
{
    const uint32_t b = en_bar_no;
    if (!jr.on) {
        const uint32_t now = plat_ms(), t = jr_touch();
        const uint8_t pb = en_phrase_bar;
        const int top = pb == 0 && jr.pb != 0;   /* a phrase's first bar, just begun */
        int to;
        jr.pb = pb;
        if (!jr.stay)
            return;
        if (!en_playing || proj.piece != jr.piece)   /* (stopped: the time waits; a piece picked: from now) */
            jr.since = now, jr.piece = (uint8_t)proj.piece;
        if ((int32_t)(t - jr.since) > 0)         /* a touch: the whole stay again */
            jr.since = t;
        if (top && now - jr.since >= JR_MIN[jr.stay] * 60000u && (to = jr_next()) >= 0)
            jr_go(to);
        return;
    }
    if (!en_playing || jr_touch() != jr.act || proj.piece != (jr.changed ? jr.to : jr.piece)) {
        /* stopped, a touch, or a piece picked (a program change) */
        jr_end();
        return;
    }
    if (!jr.changed && jr.n >= 4) {              /* the tempo across, bars 4 to 8: only the Drone and the tail sound */
        slot_t target;
        const int t0 = proj.par[P_TEMPO];
        const int t1 = project_slot_get(jr.to, &target) ? t0 : target.par[P_TEMPO];
        uint32_t d = en_bars - jr.six;
        int v;
        d = d > 64u ? 64u : d;
        v = t0 + (t1 - t0) * (int)d / 64;
        if (v != jr.tempo)
            en_set(P_TEMPO, jr.tempo = (int16_t)v);
    }
    if (b == jr.bar)
        return;
    jr.bar = b;
    switch (++jr.n) {
    case 2: jr.mask |= EN_M_KICK | EN_M_HATS; break;
    case 4: jr.mask |= EN_M_PINGS, jr.six = en_bars; break;
    case 6: jr.mask |= JR_THIN; break;
    case 8:                                      /* the piece: set_piece's change, never its save */
        mac_home();
        project_piece(jr.to);
        project_activate(EN_SCENE_GROW, (uint16_t)plat_ms());
        oct_home_take();
        say_as("PIECE", piece_name(proj.piece), 0);
        sp_piece();
        undo_clear();
        jr.changed = 1;
        jr.act = jr_touch();
        jr.bar = en_bar_no;
        jr.mask &= ~(uint32_t)JR_THIN;
        break;
    case 10: jr.mask &= ~(uint32_t)EN_M_PINGS; break;
    case 12: jr.mask &= ~(uint32_t)(EN_M_KICK | EN_M_HATS); break;
    case 14: jr.mask &= ~(uint32_t)EN_M_BASS; break;
    case 16: jr_end(); return;
    default: return;
    }
    jr_send();
}


static int dark_key=-1;
static int dark_tension=50;
static uint8_t dark_page, dark_lane;
static uint8_t dark_edit_pending;
static uint32_t dark_edit_at;
enum { DARK_LIVE_MIX = 13, DARK_MOTIF, DARK_REPLY_PAGE, DARK_COMPARE, DARK_DRONE_LAYERS, DARK_DRONE_DETAIL };
static uint8_t dark_drone_selected;
static int dark_in_live_tools(void) { return dark_page >= DARK_LIVE_MIX && dark_page <= DARK_COMPARE; }
static const uint8_t dark_drone_controls[2][3] = {
    {EN_DRONE_LEVEL, EN_DRONE_TONE, EN_DRONE_MOTION},
    {EN_DRONE_BEAT, EN_DRONE_ROOM, EN_DRONE_MOTION}
};
static uint32_t dark_sel_at;
static uint8_t dark_sel_pending, dark_live_mutes, dark_live_solo, dark_motif_keep;
static uint8_t dark_reply[4];
typedef struct {
    slot_t slot;
    uint8_t variant;
    drone_take_t drones;
} dark_take_t;
static dark_take_t dark_alternate EN_POOL;
static uint8_t dark_compare_valid, dark_compare_side, dark_tools_scene;

static void dark_check_scene(void)
{
    if (dark_tools_scene == proj.piece) return;
    dark_tools_scene = proj.piece;
    dark_drone_selected = 0;
    dark_motif_keep = dark_compare_valid = 0;
    en_keep_motif(0);
}

static int dark_take_snapshot(dark_take_t *take)
{
    if (keep() || project_slot_get(proj.piece, &take->slot)) return -1;
    take->variant = (uint8_t)project_variant_get(proj.piece);
    drone_take_capture(take->drones);
    return 0;
}

static void dark_compare_knob(int knob)
{
    if (knob >= 2) {
        if (dark_compare_valid) dark_protect_edits = 1;
        undo_step(knob == 3);
        return;
    }
    dark_take_t current;
    if (knob == 1 && !dark_compare_valid) {
        say("COMPARE", "SET A FIRST");
        return;
    }
    if (dark_take_snapshot(&current)) return;
    if (knob == 0) {
        dark_alternate = current;
        dark_compare_valid = dark_compare_side = dark_protect_edits = 1;
        say("COMPARE", "A CAPTURED");
        return;
    }
    if (project_slot_put(proj.piece, &dark_alternate.slot) ||
        project_variant_set(proj.piece, dark_alternate.variant)) return;
    take(&dark_alternate.slot);
    drone_take_restore(dark_alternate.drones);
    project_activate(EN_SCENE_BLEND, -1);
    oct_home_take();
    dark_alternate = current;
    dark_compare_side ^= 1u;
    dark_protect_edits = ui.dirty = 1;
    undo_clear();
    say("COMPARE", dark_compare_side ? "B" : "A");
}

static void dark_drone_knob(unsigned knob, int delta)
{
    if (!knob) {
        dark_drone_selected = (uint8_t)fm_clampf((float)((int)dark_drone_selected + delta),
            0.0f, (float)(en_drone_layer_count(proj.piece) - 1u));
        return;
    }
    const unsigned k = dark_drone_controls[dark_page == DARK_DRONE_DETAIL][knob - 1u];
    const unsigned old = en_drone_layer_get(proj.piece, dark_drone_selected, k);
    const unsigned next = (unsigned)fm_clampf((float)((int)old + delta), 0.0f, 100.0f);
    if (old == next) return;
    en_drone_layer_set(proj.piece, dark_drone_selected, k, next);
    undo_mark_edit();
}

/* (0.16) The Evolving ALGORITHM, on by default: while a scene plays, every 75-110 s (the scene sets
 * it) the drone moves to a nearest-sounding position, wandering around the scene's own and coming home (0.17:
 * tethered; dark_evolve.h), breathing
 * over in ~8 s (amb.c); the motif and notes stay; ALGORITHM's number shows where it is. A hand on
 * ALGORITHM or a new scene starts the wait again; Live Tools > Motif and algorithm turns it off. */
#include "../dsp/dark_evolve.h"
#include "../dsp/dark_journey.h"
static uint8_t dark_evolve_on = 1, dark_evolve_piece = 0xFFu, dark_evolve_variant = 0xFFu;
static uint32_t dark_evolve_due;
static dark_evolve_walk_t dark_walk;
static uint32_t dark_evolve_dwell(void) { return 75000u + (uint32_t)proj.piece * 37u % 36u * 1000u; }
static void dark_evolve_tick(void)
{
    const uint32_t now = plat_ms(), v = project_variant_get(proj.piece);
    if (!dark_evolve_on || !en_playing || proj.piece != dark_evolve_piece || v != dark_evolve_variant) {
        if (proj.piece != dark_evolve_piece || v != dark_evolve_variant)
            dark_evolve_home(&dark_walk, v);         /* (0.17) the scene's, or the hand's: the walk's home */
        dark_evolve_piece = proj.piece;
        dark_evolve_variant = (uint8_t)v;
        dark_evolve_due = now + dark_evolve_dwell();
        return;
    }
    if ((int32_t)(now - dark_evolve_due) < 0) return;
    /* (1.1) the Journey: the walk keeps to the movement. It explores while the movement unfolds (as an alapana visits
     * the raga's corners); from Development it heads home (twice as soon) and stays: the theme, the Summit and the
     * cadence in the scene's own voice, and the next movement opens on it */
    const uint8_t js = en_journey_stage;
    const int homeward = js != DJ_UNFOLD;
    if (js != 0xFFu) {
        const unsigned home = dark_walk.home ? dark_walk.home - 1u : v;
        if (homeward && v == home) {
            dark_evolve_due = now + 5000u;       /* (looked at again in 5 s) */
            return;
        }
        if (homeward && dark_walk.away < DARK_EVOLVE_OUT) dark_walk.away = DARK_EVOLVE_OUT;
    }
    const unsigned next = dark_evolve_next(&dark_walk, v);
    project_variant_set(proj.piece, next);       /* (what ALGORITHM shows; SAVE keeps it) */
    en_dark_evolve(proj.piece, next);
    dark_evolve_variant = (uint8_t)next;
    dark_evolve_due = now + (homeward ? dark_evolve_dwell() / 2u : dark_evolve_dwell());
}

static void dark_tool_knob(int knob, int direction)
{
    if (dark_page == DARK_LIVE_MIX) {
        const unsigned bit = 1u << knob;
        const int state = dark_live_solo & bit ? 2 : dark_live_mutes & bit ? 0 : 1;
        const int next = state + direction;
        if (next < 0 || next > 2) return;
        dark_live_mutes &= (uint8_t)~bit;
        if (dark_live_solo == bit) dark_live_solo = 0;
        if (!next) dark_live_mutes |= (uint8_t)bit;
        if (next == 2) dark_live_solo = (uint8_t)bit;
        en_live_mix(dark_live_solo ? 15u ^ dark_live_solo : dark_live_mutes);
    } else if (dark_page == DARK_MOTIF) {
        if (knob == 1) { dark_evolve_on = (uint8_t)(direction > 0); return; }
        if (knob != 0) return;
        dark_motif_keep = (uint8_t)(direction > 0);
        en_keep_motif(dark_motif_keep);
    } else if (dark_page == DARK_REPLY_PAGE) {
        const int limit = knob == 0 || knob == 3 ? 1 : 2;
        const int next = dark_reply[knob] + direction;
        if (next < 0 || next > limit) return;
        dark_reply[knob] = (uint8_t)next;
        en_reply_options(dark_reply[0], dark_reply[1], dark_reply[2], dark_reply[3]);
    } else {
        dark_compare_knob(knob);
    }
}
/* Global encoders keep their roles; only the four labelled knobs follow the lit page. */
static int dark_knob_param(int knob)
{
    static const int param[9][4]={
        {P_DENV_A,P_DENV_D,P_DENV_S,P_DENV_R},
        {P_DLFO_RATE,P_DLFO_DEPTH,P_DLFO_SHAPE,P_DLFO_DEST},
        {P_DARP_STYLE,P_DARP_DIV,P_DARP_OCT,P_DARP_GATE},
        {P_TEMPO,P_SEQLEN,P_SCH0,P_EVOLVE},
        {P_CHORD,P_LEAD,P_SEQ,P_SEQ2},
        {P_ECHO,P_CLOUD,P_REVERB,P_FEEDBACK},
        {P_DGLIDE_MODE,P_GLIDE,P_VIB,P_ORN},
        {P_DLEAD_CUT,P_DLEAD_RES,P_DLEAD_DRIVE,P_DLEAD_DETUNE},
        {P_DDRONE_CUT,P_DDRONE_RES,P_DDRONE_DETUNE,P_DDRONE_COUPLE}
    };
    if(dark_page<4 || dark_page>12) return P_DACT+knob;
    if(dark_page==7 && dark_lane) {
        if(knob==1) return P_SEQ2LEN;
        if(knob==2) return P_SCH1;
    }
    return param[dark_page-4][knob];
}
static void input(void)
{
    uint32_t btn=plat_buttons()|link_v_btn, keys=plat_keys()|link_v_keys;
    dark_check_scene();
    uint32_t down=btn & ~ui.btn, changed=keys ^ ui.keys;
    ui.btn=btn; ui.keys=keys;
    if(down & (1u<<B_PLAY)) { button(B_PLAY); dark_page=sp_tp.playing?3:0; }
    if(down & (1u<<B_HOME)) dark_page=dark_page==3?0:(en_playing?3:0);
    if(down & (1u<<B_SEL)) { dark_sel_at=plat_ms(); dark_sel_pending=1; }
    if(dark_sel_pending) {
        if((btn & (1u<<B_SEL)) && plat_ms()-dark_sel_at>=650u) {
            dark_sel_pending=0;
            dark_page=DARK_LIVE_MIX;
        } else if(!(btn & (1u<<B_SEL))) {
            dark_sel_pending=0;
            if(dark_in_live_tools()) dark_page=dark_page==DARK_COMPARE?DARK_LIVE_MIX:(uint8_t)(dark_page+1);
            else dark_page=dark_page==1?0:1;
        }
    }
    if(down & (1u<<B_ENV)) dark_page=dark_page==4?10:4;
    if(down & (1u<<B_LFO)) dark_page=dark_page==5?0:5;
    if(down & (1u<<B_ARP)) dark_page=dark_page==6?0:6;
    if(down & (1u<<B_SEQ)) {
        if(dark_page==7) dark_lane^=1;
        else dark_page=7;
    }
    if(down & (1u<<B_FX)) dark_page=dark_page==9?2:9;
    if(down & (1u<<B_GLO)) {
        ui.restart^=1;
        say("CHANGE",ui.restart?"Restart":"Blend");
    }
    if(down & (1u<<B_SAVE)) do_save();
    if(down & (1u<<B_REC)) { en_freeze(!en_frozen); say("HOLD",en_frozen?"OFF":"ON"); }
    if(down & (1u<<B_EDIT)) { dark_edit_at=plat_ms();dark_edit_pending=1; }
    if(dark_edit_pending) {
        if((btn & (1u<<B_EDIT)) && plat_ms()-dark_edit_at>=700u) {
            dark_edit_pending=0;
            en_regrow();say("RESTART",piece_name(proj.piece));
        } else if(!(btn & (1u<<B_EDIT))) {
            dark_edit_pending=0;
            if (dark_page == 8) dark_page = 11;
            else if (dark_page == 11) dark_page = 12;
            else if (dark_page == 12) dark_page = DARK_DRONE_LAYERS;
            else if (dark_page == DARK_DRONE_LAYERS) dark_page = DARK_DRONE_DETAIL;
            else dark_page = 8;
        }
    }
    for(unsigned k=0;k<NKEYS;k++) if(changed & (1u<<k)) {
        int step=0;
        while(step<15 && STEP_KEY[step]<k) step++;
        if(keys & (1u<<k)) { dark_key=(int)k; en_lead_key(step,1); }
        else if(dark_key==(int)k) {
            int released=step; dark_key=-1;
            for(int other=NKEYS-1;other>=0;other--) if(keys & (1u<<other)) {
                step=0;while(step<15 && STEP_KEY[step]<(unsigned)other) step++;
                dark_key=other;en_lead_key(step,1);break;
            }
            if(dark_key<0) en_lead_key(released,0);
        }
    }
    if(down & ((1u<<B_OCTDN)|(1u<<B_OCTUP))) {
        int delta=(int)((down>>B_OCTUP)&1u)-(int)((down>>B_OCTDN)&1u);
        knob_set(P_LOCT,proj.par[P_LOCT]+delta);
    }
    int32_t e=plat_enc(EN_SELECT), p=plat_enc(EN_PRESET);
    if(e) {
        dark_tension=(int)fm_clampf((float)(dark_tension+e),0.0f,100.0f);
        en_tension(dark_tension);
    }
    if(p) {
        set_piece_ring((int)p);
        dark_check_scene();
        dark_page=dark_page==2?0:dark_page;
    }
    e=plat_enc(EN_ALGO);
    if(e) {
        uint32_t variant=(uint32_t)(((int)project_variant_get(proj.piece)+e%64+64)%64);
        mac_home();
        if(dark_motif_keep) project_generate_pattern(variant, 1);
        else project_generate(variant);
        project_activate(ui.restart ? EN_SCENE_RESTART : EN_SCENE_BLEND, -1);
        oct_home_take();
        mark_dirty();
        undo_clear();
        say("GENERATE",en_variant_name(proj.piece,variant));
    }
    for(int k=0;k<4;k++) if((e=plat_enc(EN_K1+k))) {
        if(dark_page>=DARK_DRONE_LAYERS) dark_drone_knob((unsigned)k, (int)e);
        else if(dark_in_live_tools()) dark_tool_knob(k,e>0?1:-1);
        else {
            int param=dark_knob_param(k);
            knob_set(param,proj.par[param]+(int)e);
        }
        ui.touched=(int8_t)k; ui.touch_until=plat_ms()+1200;
    }
    if(btn||keys||down||changed||e||p) ui.act_t=plat_ms();
    midi_in();
}


/* ------------------------------------------------------------- screen --- */
/* three bands: the header (28 px), the main screen (144), the knobs (68) */
#define HDR_H 28
#define MAIN_Y 28
#define MAIN_H 144
#define KNB_Y 172
#define KNB_H 68

static uint32_t hash(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }

/* a rectangle with rounded corners (radius r, up to 6) */


/* a filled circle of radius r (0..6) centred on (cx, cy): HW[r][d] is the half width d rows from the middle */


/* anti-aliased drawing (X0X's): a pixel blended over the canvas, a disc, and a knob's ring */
static void px_blend(int32_t x, int32_t y, uint16_t c, uint32_t a)
{
    uint16_t *q;
    uint32_t bg;
    y += cv_oy;
    if ((uint32_t)x >= cv_w || y < cv_y0 || y >= cv_y1 || !a)
        return;
    q = &cv_px[(uint32_t)y * cv_w + (uint32_t)x];
    if (a >= 16u) {
        *q = swap16(c);
        return;
    }
    bg = swap16(*q);
    *q = swap16((uint32_t)(((((c >> 11) * a + (bg >> 11) * (16u - a)) >> 4) << 11) |
                           (((((c >> 5) & 63u) * a + ((bg >> 5) & 63u) * (16u - a)) >> 4) << 5) |
                           (((c & 31u) * a + (bg & 31u) * (16u - a)) >> 4)));
}

static void disc(float cx, float cy, float r, uint16_t c)
{
    int32_t x0 = (int32_t)fm_floorf(cx - r - 1.0f), x1 = (int32_t)(cx + r + 1.0f);
    int32_t y0 = (int32_t)fm_floorf(cy - r - 1.0f), y1 = (int32_t)(cy + r + 1.0f), x, y;
    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++) {
            float dx = (float)x + 0.5f - cx, dy = (float)y + 0.5f - cy, d = fm_sqrtf(dx * dx + dy * dy);
            px_blend(x, y, c, (uint32_t)(fm_clampf(r - d + 0.5f, 0.0f, 1.0f) * 16.0f + 0.5f));
        }
}

/* (AISLING) the triskele, Newgrange's triple spiral: three spirals, their centres R from (cx, cy), each winding `turns`
 * from its centre out to (cx, cy), where the three meet; a line th wide, each arm drawn to the fraction g (0..1) of
 * its length from its own centre (the launch screen grows it) */


/* (1.3, the user: "more Celtic") a rule as a plait: two strands crossing every PLAIT_P/2 pixels, each passing over
 * the other in turn (the one under broken either side of the crossing), from x0 to x1 about the row y. Under 2
 * crossings' room, a plain line, as before */
#define PLAIT_P 12


/* atan2 in turns, 0..1 from +x going clockwise on screen (y down) */
static float turns(float y, float x)
{
    float ax = fm_fabsf(x), ay = fm_fabsf(y), a = ax < ay ? ax / (ay + 1e-9f) : ay / (ax + 1e-9f), s = a * a, r;
    r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;   /* atan on [0, 1] */
    if (ay > ax)
        r = 1.57079637f - r;
    if (x < 0.0f)
        r = FM_PI - r;
    if (y < 0.0f)
        r = FM_TWO_PI - r;
    return r * (1.0f / FM_TWO_PI);
}

/* a knob: a 270-degree track from 7:30 to 4:30, anti-aliased, round ends; the value filled from
 * the start (or from the top, for a centred value) and a round handle */
static void arc_th(int32_t cx, int32_t cy, int32_t r, float th, float v, uint16_t track, uint16_t fill, uint16_t bg,
                   int bipolar)
{
    const float a0 = 0.375f, sweep = 0.75f;
    float ro = (float)r, ri = ro - th, rm = ro - th * 0.5f, fx = (float)cx + 0.5f, fy = (float)cy + 0.5f, lo, hi;
    int32_t x, y;
    v = fm_clampf(v, 0.0f, 1.0f);
    lo = bipolar ? (v < 0.5f ? v : 0.5f) : 0.0f;
    hi = bipolar ? (v < 0.5f ? 0.5f : v) : v;
    for (y = -r - 1; y <= r + 1; y++)
        for (x = -r - 1; x <= r + 1; x++) {
            float dx = (float)x, dy = (float)y, d = fm_sqrtf(dx * dx + dy * dy), t, a;
            a = fm_clampf(ro + 0.5f - d, 0.0f, 1.0f) * fm_clampf(d - ri + 0.5f, 0.0f, 1.0f);
            if (a <= 0.0f)
                continue;
            t = turns(dy, dx) - a0;
            if (t < 0.0f)
                t += 1.0f;
            t /= sweep;
            if (t > 1.0f)
                continue;
            px_blend(cx + x, cy + y, (t >= lo && t <= hi) ? fill : track, (uint32_t)(a * 16.0f + 0.5f));
        }
    {
        float e0 = a0 * FM_TWO_PI, e1 = (a0 + sweep) * FM_TWO_PI, ev = (a0 + sweep * v) * FM_TWO_PI;
        float el = (a0 + sweep * lo) * FM_TWO_PI;
        disc(fx + fm_cosf(e0) * rm - 0.5f, fy + fm_sinf(e0) * rm - 0.5f, th * 0.5f, lo <= 0.0f && hi > 0.0f ? fill : track);
        disc(fx + fm_cosf(e1) * rm - 0.5f, fy + fm_sinf(e1) * rm - 0.5f, th * 0.5f, hi >= 1.0f ? fill : track);
        if (hi > lo)
            disc(fx + fm_cosf(el) * rm - 0.5f, fy + fm_sinf(el) * rm - 0.5f, th * 0.5f, fill);
        disc(fx + fm_cosf(ev) * rm - 0.5f, fy + fm_sinf(ev) * rm - 0.5f, th * 0.5f + 1.3f, bg);
        disc(fx + fm_cosf(ev) * rm - 0.5f, fy + fm_sinf(ev) * rm - 0.5f, th * 0.5f + 0.6f, fill);
    }
}

static void arc(int32_t cx, int32_t cy, int32_t r, float v, uint16_t track, uint16_t fill, uint16_t bg, int bipolar)
{
    arc_th(cx, cy, r, 3.4f, v, track, fill, bg, bipolar);
}
/* a mark across a knob's ring at v (0..1 of its sweep), a little past both its edges: where a knob's behaviour changes
 * (Motion's regions, 40 and 70) */


static void caps(char *d, const char *s, int n)  /* s in capitals, at most n - 1 characters */
{
    int i;
    for (i = 0; i < n - 1 && s[i]; i++)
        d[i] = (char)(s[i] >= 'a' && s[i] <= 'z' ? s[i] - 32 : s[i]);
    d[i] = 0;
}

static uint16_t mix(uint16_t a, uint16_t b, int t)   /* t 0..16: a -> b */
{
    int r, g, bl;
    if (t <= 0)
        return a;
    if (t >= 16)
        return b;
    r = ((a >> 11) * (16 - t) + (b >> 11) * t) / 16;
    g = (((a >> 5) & 63) * (16 - t) + ((b >> 5) & 63) * t) / 16;
    bl = ((a & 31) * (16 - t) + (b & 31) * t) / 16;
    return (uint16_t)(r << 11 | g << 5 | bl);
}


/* the battery (dxsloop's thresholds on the divider's raw reading): three bars, 591 up, 561, 531; on USB
 * (powering and charging it: there is no charger line) the bars fill one, two, three in turn */

static int batt_pct(void)                        /* a rough charge, 521 .. 601 */
{
    int32_t p = (plat_battery() - 521) * 100 / 80;
    return p < 0 ? 0 : p > 100 ? 100 : (int)p;
}


/* the header: the piece in a tag, its root and mode; on the right, the tempo with a slow beat light
 * (a play triangle while resting) and a dot while there is something unsaved. Messages take its place
 * for a moment. */


/* (BERLIN) the main screen, Cosmic: a slow starfield; the chord a glowing body in the middle; each sequence note a
 * particle orbiting it (the Sequence inner and pink, Sequence 2 outer and cyan), a repeat a smaller one, each with a
 * fading trail. Around it: the section and its bars (top left), the page (top right), the five layers' meters (left),
 * the echo's level (right), and the two sequences' lanes (below), each with its own step */
#define CX 120
#define CY 67                                    /* (the user, 2026-10-28: down from 48, the chord, its orbits and
                                                  * its ring clear of the top bar, the page's name and the user's name, the
                                                  * meters, ECHO and the lanes: the layout scenario checks it) */
#define ORB_RX0 28.0f                            /* the orbits: the Sequence's across, Sequence 2's (31, 44 before the
                                                  * ring); their height */
#define ORB_RX1 40.0f
#define ORB_RY 0.68f
#define RING_RX 50.0f                            /* the chord's ring (its progress), outside them */
#define RING_RY 34.0f
/* the echo's output, as measured: its peak each frame, the last few frames (a repeat's level is the peak around
 * when it's due) */
#define EPK_N 16
static struct {
    uint32_t t;
    float pk;
} epk[EPK_N];
static uint8_t epk_w;


static const char *chord_now(char *nm)          /* the chord's name, as the screen shows it ("Em7") */
{
    int pcs[EN_NPAD + 1], k;
    if (en_chord_slot >= 0 && proj.par[P_CQ0 + en_chord_slot])   /* a slot's: its own name */
        return slot_label(en_chord_slot, nm);
    pcs[0] = en_chord_root;
    for (k = 0; k < EN_NPAD; k++)
        pcs[k + 1] = en_chord[k] % 12;
    return en_chord_name(pcs, EN_NPAD + 1, nm);
}

/* the echo's level this frame (its peak since the last): the ECHO meter */


static void line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c);

/* (BERLIN) the stars: a sparse field, dim, drifting left a pixel every few frames while it plays */
#define STAR_N 36
static uint8_t star_x[STAR_N], star_y[STAR_N], star_b[STAR_N];
static uint8_t star_init, star_t;


/* (BERLIN) the orbits: each note a particle round the chord, fading; its trail the last few places it was */
#define ORB_N 24
static struct {
    float a, life;
    uint8_t on, layer, rep;
} orb[ORB_N];
static uint32_t orb_hits[2], orb_reps[2];


/* (the user, 2026-10-28) the chord's progress: a ring of dots round it, in the orbits' style (their size, a glow on its
 * head), growing clockwise from 12 o'clock as the chord goes on (Drift's bars and the bar's sixteenths), full as it
 * changes, then from 12 again; it doesn't spin. Brighter in the chord's last bar (to play into the change); as it was
 * while held (REC: in the hold's red); none at Drift Hold */
#define RING_N 32
static int ring_dots(int *last)                  /* the dots lit, 0..RING_N (-1: no ring); *last: the chord's last bar */
{
    static int keep = -1, keep_last;
    const int db = en_drift_bars(proj.par[P_DRIFT]);
    int k;
    float p;
    *last = 0;
    if (!db)
        return -1;
    if (en_frozen && keep >= 0) {                /* (held: the engine counts on, the ring stays) */
        *last = keep_last;
        return keep;
    }
    k = (int)(en_drift * (float)db + 0.5f);      /* (the bars of this chord gone, the one playing not) */
    p = ((float)k + (float)(en_drum_pos[0] + 1u) * (1.0f / 16.0f)) / (float)db;
    keep = (int)(fm_clampf(p, 0.0f, 1.0f) * (float)RING_N);
    keep_last = *last = k >= db - 1;
    return keep;
}


static void line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)   /* Bresenham */
{
    int32_t dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y0 - y1 : y1 - y0, sx = x0 < x1 ? 1 : -1,
            sy = y0 < y1 ? 1 : -1, e = dx + dy;
    for (;;) {
        int32_t e2 = 2 * e;                      /* (taken before either step: else a short slope can overshoot) */
        cv_pset(x0, y0, c);
        if (x0 == x1 && y0 == y1)
            break;
        if (e2 >= dy) {
            e += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            e += dx;
            y0 += sy;
        }
    }
}


/* (BERLIN) below: the two sequences, a lane each, as long as it is, each with its own step (white): the steps that
 * play in its colour, the rests a dot; on a layer's page the other lane greyed */


/* the grid's cells, in its order (the host's gridfit checks each fits its 55 px) */
static const char *const GRID_CELL[EN_NFX] = {"Repeat", "Time", "Stop", "Shimmer", "Low", "High", "Sweep", "Phaser",
                                              "Reverb", "Ceo", "Freeze", "Wash", "Octave", "Return", "Fras",
                                              "Macalla"};
/* (the user, 2026-11-10: "more Irish") the flag's orange, the sea, heather, gorse, shamrock; shaded towards bainin */
#define K_SEA kpal[KC_SEA]
#define K_HEATHER kpal[KC_HEATHER]
#define K_GORSE kpal[KC_GORSE]
#define K_BAININ kpal[KC_BAININ]
/* (1.3.1; the user, 2026-11-11: "more of how it is shown now") the grid in PERFORM's look: its name in the uncial hand,
 * a colour a group (Echo the sea and Space heather, as PERFORM's; Filter gorse, Moves the flag's orange), a shade a
 * cell, a plaited rule after each group's name; a held cell its colour full, the lettering black, as the flash */


/* (1.3) PERFORM at rest: its keys' effects in the main area, as the grid shows its own. Four rows of white keys from
 * F3 up, a group a row, then the eleven black keys; a colour a group; an effect not built yet dim */
static uint16_t pkey_col(int k);
/* (1.3 step 5) the map's spare cell, after the eleventh black key's: the triskele, green, turning with the music (a
 * sixteenth, a forty-eighth of a turn: once round in three bars), still at rest. Lines, no picture; on its own
 * (own = 1) only its cell is drawn and sent, and only when its angle has moved */
#define PTR_X 179
#define PTR_Y 124
#define PTR_W 57
#define PTR_H 18
static uint8_t ptr_at;


/* (1.3) PERFORM's flash: an effect held, and the header and the main area are its colour, its name large, a line
 * saying what it does; two held, two bands; more, more bands (eight at most, the rest counted). A steady colour,
 * never a strobe; the knobs stay, for the hand that turns one while a key is held. A colour a group, a shade a key;
 * the lettering black on all of them (the host's pfcontrast: 4.5:1 or better). Latched keys aren't flashed once let
 * go: their keys blink, REC is lit. */
#define PF_H (HDR_H + MAIN_H)
#define PF_MAX 8
static const uint8_t PG_COL_I[PG_N] = {KC_EIRE_O, KC_SEA, KC_HEATHER, KC_GORSE, KC_EIRE};
#define PG_COL(g) kpal[PG_COL_I[g]]
static const char *const PLINE[PERF_N] = {
    "a slice, over and over", "fog rolling into the echo", "half the speed", "a burst of rain",
    "chopped to the beat", "the Sequence's filter swept", "a beat rolled faster", "the Sequence into the echo",
    "every filter opens", "the echo rings on and builds", "every filter closes", "the tape slowing down",
    "backwards", "the Sequence an octave up", "into the plate", "falling away", "the plate climbing an octave",
    "bells in it", "the cloud holds what it has", "everything into the echo", "dust and wobble", "a jet passing",
    "a ringing pipe", "a deep phaser", "warm overdrive", "both sequences out", "fewer bits",
};
static uint16_t pkey_col(int k)
{
    int i, n = 0;
    for (i = 0; i < k; i++)
        n += PKEY[i].g == PKEY[k].g;
    return mix(PG_COL(PKEY[k].g), K_BAININ, PKEY[k].g == PG_BLACK ? n : n * 3);
}
/* (1.4.1) the held effect's band: the key's colour; on the light screen a shade deeper, so the white lettering on
 * it reads (4.5:1, the host's expect pfcontrast) */
static uint16_t pflash_col(int k) { return screen_light() ? mix(pkey_col(k), K_BAININ, 4) : pkey_col(k); }
static int pflash_up(void) { return ui.perf && (ui.pheld | ui.pcc); }
/* (1.4) a key's amount under full, in 63rds (1..63), or 0: full, or not sounding. Only a CC makes less than full */
static int pk_under(int k)
{
    const uint32_t b = 1u << k;
    const int d = PKEY[k].d;
    if (!(ui.pcc & b) || (ui.pnow & ~ui.pcc & b) || (ui.perf && (ui.pheld | ui.platch) & b))
        return 0;
    if (d >= 200 || d == EN_FX_HALF || d == EN_FX_OCTAVE || d == EN_FX_FREEZE)   /* (the switches: on is on) */
        return 0;
    return ui.pamt[k] >= 64 && ui.pamt[k] < 127 ? ui.pamt[k] - 63 : 0;
}


static int pflash_showing(void) { return ui.sig[0] == 0x50464C41u; }

/* the Pattern page: the four lanes, sixteen steps each, the lane edited lit, the accents taller, the step
 * playing a column */


/* the Chords page: the eight slots, the one edited outlined, the one playing lit; an empty slot inside the
 * progression shows that the chord before it goes on */

/* (1.4) the Set list page: the eight pieces, two across. In: lit; out: dim, and marked OUT; the one playing in the
 * Drone's colour; the one the knobs are on ringed. The head: the stay (SELECT's, here as on Setup) */


/* the level ring (SELECT on a layer's page): over the middle, the layer's level as a big knob in its colour, the
 * number inside, its name under; the arc glides to the level, a step a brief brightening; muted, grey; it fades out
 * OCT_SHOW after the last turn */


/* a nudge's card: a rounded panel in the middle, outlined amber (a nudge) or red (a shake), the layer and its move
 * and what changed; it fades out CARD_SHOW after */


/* (0.5) a button's new page: its name, large, and its button's pages as dots, on the chord, for a moment (a card, which
 * says more, goes first) */




/* the knob strip (X0X's): a rule with the page's name and five page dots at its right end; under
 * it a cell a knob: its name, a ring (or pips, for a switch of a few positions), the value. The
 * knob being turned is drawn on a tint. Only redrawn when what it shows changes (the rings cost a
 * square root and an arctangent per pixel). */


static void leds(void)
{
    uint32_t b = 0, k = 0, i, ap = pool_abs();
    if (VIEW_BTN[page_of(ui.view)] != B_NONE && ((parent_of(ui.view) < 0 && ui.view != V_KEY && ui.view != V_ESND && ui.view != V_NSND2 && ui.view != V_AMOVE) || (plat_ms() / 300u) & 1u))
        b |= 1u << VIEW_BTN[page_of(ui.view)];   /* (a sound page, or Key: its button blinks) */
    if (en_playing)
        b |= 1u << B_PLAY;
    if (en_frozen)
        b |= 1u << B_REC;
    if (ui.view == V_PAT && !ui.perf && !grid_up()) {   /* the Pattern page: the lane's steps on the white keys */
        uint32_t p = lane_steps(ui.lane);
        for (i = 0; i < 16; i++)
            if (p >> i & 1u)
                k |= 1u << STEP_KEY[i];
    } else if (ui.view == V_CHORDS && !ui.perf && !grid_up()) {   /* the Chords page: the slot's root (if it has one) */
        if (!slot_is_gap(ui.slot)) {
            int r = proj.par[P_CR0 + ui.slot], q, x;
            if (slot_is_walk(ui.slot))
                walk_written(ui.slot, &r, &q, &x);
            for (i = 0; i < NKEYS; i++)
                if ((5u + i) % 12u == (uint32_t)r)
                    k |= 1u << i;
        }
    } else if (grid_up()) {                      /* the grid: each group's first key, and the effects held */
        for (i = 0; i < EN_NFX; i++)
            if (!(i & 3) || (ui.fx >> i & 1u))
                k |= 1u << FX_KEY[i];
    } else if (ui.perf) {                        /* PERFORM: each effect's key lit, dark while held, blinking latched */
        const int blink = (plat_ms() / 250u) & 1u;
        b |= 1u << B_SEL;
        for (i = 0; i < PERF_N; i++) {
            if (PKEY[i].d == PK_SOON || ((ui.pheld | ui.pcc) >> i & 1u))
                continue;
            if (!(ui.platch >> i & 1u) || blink)
                k |= 1u << i;
        }
    } else if (proj.leds) {                      /* (BERLIN) the white key of the note the Lead sounds */
        const int d = en_lead_deg;
        (void)ap;
        int bk;
        if (d >= 0 && d < 16)
            k |= 1u << STEP_KEY[d];
        for (bk = 0; bk < NBLACK; bk++)          /* (the user: the black keys lit, the effects apart from the Lead's
                                                  * white keys; one dark while its effect is held, as PERFORM's moves) */
            if (!(BLACK_DO[bk] >= 100 ? ui.mv & (BLACK_DO[bk] - 100) : ui.bfx >> BLACK_DO[bk] & 1u))
                k |= 1u << BLACK_KEY[bk];
    }
    /* Octave lights always describe the invitation/reply register, on every view. */
    if (proj.par[P_LOCT] < 0) b |= 1u << B_OCTDN;
    if (proj.par[P_LOCT] > 0) b |= 1u << B_OCTUP;
    b &= ~((1u<<B_HOME)|(1u<<B_SEL)|(1u<<B_ENV)|(1u<<B_LFO)|(1u<<B_ARP)|(1u<<B_SEQ)|(1u<<B_EDIT)|(1u<<B_FX));
    static const uint8_t page_button[]={
        B_HOME,B_SEL,B_FX,B_HOME,B_ENV,B_LFO,B_ARP,B_SEQ,B_EDIT,B_FX,B_ENV,B_EDIT,B_EDIT,
        B_SEL,B_SEL,B_SEL,B_SEL,B_EDIT,B_EDIT
    };
    b |= 1u << page_button[dark_page];
    plat_glow(proj.leds == 1);
    link_lit_b = b, link_lit_k = k;
    plat_leds(b, k);
}

/* AUTOSAVE: a few seconds after a change, while resting and quiet, nothing touched (a flash erase
 * silences the audio for a moment: never while the garden grows; SAVE saves then) */
#define AUTOSAVE_QUIET 4000u
static void autosave(void)
{
    uint32_t now = plat_ms();
    if (dark_protect_edits || !ui.dirty || en_playing || ui.btn || ui.keys || now - ui.act_t < AUTOSAVE_QUIET || en_pad_level > 0.01f)
        return;
    if (project_save() == 0) {
        ui.dirty = 0;
        ui.saved_t = now;
    }
}

/* ------------------------------------------------------ screen reader --- */
/* The screen as text for a screen reader on the computer (announce.c; fm1-reader): a page once it settles,
 * with its knobs; a knob's value as it turns; the chord as it moves (queued: the
 * garden moves it by itself, every 20 s at the quickest); growing and resting from MIDI, and a MIDI clock
 * arriving or going; what a button did (say). WHERE (the reader asks, or it has just started listening) is
 * the whole screen in two: the page, its knobs and the header, then the garden (the chord, the scale).
 * Nothing is built while no reader listens. */
static struct {
    uint8_t view, ext, started;
    int16_t val[4];
    uint32_t chord;                            /* the chord's name, hashed */
} sp;
static char sp_buf[ANN_MAX + 1];
static uint32_t sp_n;
/* (the user, 2026-10-28) Filter, Wet and Energy as the engine moves them (Motion's, or back to 0 for a new piece),
 * into their knobs once it has taken every turn sent (a turn in flight never undone): shown, not said (the reader's
 * copy moved with them) */

/* the chord names (en_chord_name's, after the root) in words: "m" and "M7" differ only in capitals, which
 * the words file ignores */
static const char *const CHORD_Q[][2] = {
    {"", "major"}, {"m", "minor"}, {"7", "7"}, {"M7", "major 7"}, {"m7", "minor 7"}, {"6", "6"},
    {"m6", "minor 6"}, {"add9", "add 9"}, {"madd9", "minor add 9"}, {"aug", "augmented"}, {"dim", "diminished"},
    {"dim7", "diminished 7"}, {"m7b5", "half diminished"}, {"mM7", "minor major 7"}, {"sus2", "suspended 2"},
    {"sus4", "suspended 4"}, {"7sus4", "7 suspended 4"}, {"5", "5"},
};
#define NCHORD_Q (sizeof CHORD_Q / sizeof CHORD_Q[0])

static void sp_cat(const char *s)
{
    while (*s && sp_n < ANN_MAX)
        sp_buf[sp_n++] = *s++;
    sp_buf[sp_n] = 0;
}
static void sp_int(uint32_t v)
{
    char t[12];
    itoa_u(v, t);
    sp_cat(t);
}
static int sp_same(const char *a, const char *b)
{
    while (*a && *a == *b)
        a++, b++;
    return *a == *b;
}

/* a value as it is said: as shown */
static void sp_value(int k)
{
    char t[16];
    knob_text(k, t);
    sp_cat(t);
}
static void sp_knob(int view, int i)           /* "Stabs 30": the name the page gives it, then its value */
{
    sp_cat(KNOB_LABEL[view][i]);
    sp_cat(" ");
    sp_value(VIEW_KNOB[view][i]);
}

static void sp_chord_q(int root, const char *q)   /* "E minor 7" */
{
    uint32_t i;
    sp_cat(EN_NOTE_NAME[root % 12]);
    sp_cat(" ");
    for (i = 0; i < NCHORD_Q; i++)
        if (sp_same(q, CHORD_Q[i][0])) {
            sp_cat(CHORD_Q[i][1]);
            return;
        }
    sp_cat(q);
}
static void sp_chord(void)                     /* the chord in the middle of the garden */
{
    char nm[16];
    const char *q = chord_now(nm), *r = EN_NOTE_NAME[en_chord_root % 12u];
    while (*r && *q == *r)
        q++, r++;
    sp_chord_q(en_chord_root % 12u, q);
}

/* the page: its name and its knobs; all: the header too (the piece, its key, the tempo, playing or resting) */
static void sp_page(int all)
{
    int i;
    sp_n = 0;
    sp_buf[0] = 0;
    sp_cat(VIEW_NAME[ui.view]);
    sp_cat(" page");
    if (atm_view(ui.view)) {
        sp_cat(", character ");
        sp_cat(EN_NCHAR_NAME[proj.par[P_NCHAR] % EN_NNCHAR]);
    } else if (view_voice(ui.view) >= 0) {
        char vn[12];
        en_param_text(view_voice(ui.view), proj.par[view_voice(ui.view)], vn);
        sp_cat(", voice ");
        sp_cat(vn);
    }
    if (ui.view == V_CHORDS) {
        sp_cat(", walk ");
        sp_cat(EN_WALK_NAME[(proj.par[P_PMODE] & 3) % EN_NWALK]);
    }
    if (ui.view == V_SETUP) {                    /* (1.1) the sleep timer */
        sp_cat(", ");
        sp_cat(SLEEP_SAID[sl.set]);
        sp_cat(", ");
        sp_cat(JR_SAID[jr.stay]);
    }
    if (ui.view == V_DUB && evb()) {             /* (1.2) Evolve's timing */
        sp_cat(", ");
        sp_cat(EVB_SAID[evb()]);
    }
    for (i = 0; i < 4; i++) {
        if (VIEW_KNOB[ui.view][i] == K_NONE)
            continue;
        sp_cat(i ? ", " : ": ");
        sp_knob(ui.view, i);
    }
    if (!all)
        return;
    sp_cat(". Piece ");
    sp_cat(piece_name(proj.piece));
    sp_cat(", ");
    sp_cat(EN_NOTE_NAME[proj.par[P_ROOT]]);
    sp_cat(" ");
    sp_cat(mode_name());
    if (en_ext) {
        sp_cat(", tempo EXT");
    } else if (ui.view != V_KEY) {             /* (the Key page's first knob says it) */
        sp_cat(", tempo ");
        sp_int((uint32_t)proj.par[P_TEMPO]);
    }
    sp_cat(sp_tp.playing ? ", playing" : ", resting");
    if (ui.dirty)
        sp_cat(", not saved yet");
    if (ui.view == V_SETUP) {
        sp_cat(". CPU ");
        sp_int(plat_cpu_pct());
        sp_cat("%, peak ");
        sp_int(plat_cpu_peak());
        sp_cat("%");
        if (plat_usb_power()) {
            sp_cat(", on USB power");
        } else if (plat_battery() >= 0) {
            sp_cat(", battery about ");
            sp_int((uint32_t)batt_pct());
            sp_cat("%");
        }
        if (plat_xruns()) {
            sp_cat(", ");
            sp_int(plat_xruns());
            sp_cat(" dropouts");
        }
    }
}

/* the main screen: the chord and how far to the next, the section, the scale from the root up ("F and F
 * sharp": one letter's two notes joined, so they are heard as two) */
static void sp_garden(void)
{
    uint32_t ap = pool_abs();
    int i, last = -1;
    sp_n = 0;
    sp_buf[0] = 0;
    sp_cat("Chord ");
    sp_chord();
    if (en_frozen) {
        sp_cat(", hold");
    } else if (en_drift_bars(proj.par[P_DRIFT])) {
        sp_cat(", next chord ");
        sp_int((uint32_t)(fm_clampf(en_drift, 0.0f, 1.0f) * 100.0f + 0.5f));
        sp_cat("% of the way");
    } else {
        sp_cat(", held");
    }
    sp_cat(". Section ");
    sp_cat(EN_SEC_NAME[en_section]);
    if (en_journey_stage < DJ_NSTAGE) {          /* (1.1) the Journey: which movement, which stage */
        static const char *const JN_NAME[DJ_NSTAGE] = {"Emergence", "Unfolding", "Development", "Summit", "Dissolution",
                                                       "Rest"};
        sp_cat(". Movement ");
        sp_int((uint32_t)en_journey_n + 1u);
        sp_cat(", ");
        sp_cat(JN_NAME[en_journey_stage]);
    }
    {   /* (BERLIN) on a sound page: where its brightness knob's filter is moved ("Cutoff moving darker, about -1 octave") */
        int layer;
        float per;
        const int k = bright_of(ui.view, &layer, &per);
        if (k >= 0 && fm_fabsf(en_fo[layer]) >= 0.25f) {
            const int oct = (int)(fm_fabsf(en_fo[layer]) + 0.5f);
            sp_cat(". ");
            sp_cat(KNOB_LABEL[ui.view][k]);
            sp_cat(en_fo[layer] < 0.0f ? " moving darker, about " : " moving brighter, about ");
            if (oct) {
                sp_cat(en_fo[layer] < 0.0f ? "-" : "+");
                sp_int((uint32_t)oct);
                sp_cat(oct == 1 ? " octave" : " octaves");
            } else {
                sp_cat("half an octave");
            }
        }
    }
    sp_cat(". Scale");
    for (i = 0; i < 12; i++) {
        int pc = (proj.par[P_ROOT] + i) % 12;
        if (ap >> pc & 1u) {
            sp_cat(last < 0 ? " " : EN_NOTE_NAME[last][0] == EN_NOTE_NAME[pc][0] ? " and " : ", ");
            sp_cat(EN_NOTE_NAME[pc]);
            last = pc;
        }
    }
}


static void sp_piece_text(void)                /* "PIECE Timewind, D Minor, tempo 96" */
{
    sp_n = 0;
    sp_buf[0] = 0;
    sp_cat("PIECE ");
    sp_cat(piece_name(proj.piece));
    sp_cat(", ");
    sp_cat(EN_NOTE_NAME[proj.par[P_ROOT]]);
    sp_cat(" ");
    sp_cat(mode_name());
    sp_cat(", tempo ");
    sp_int((uint32_t)proj.par[P_TEMPO]);
}
static void sp_piece(void)
{
    if (!ann_on())
        return;
    sp_piece_text();
    ann_say(sp_buf, 0, ANN_NOW);
    sp_said = 1;
}

static uint32_t sp_chord_sig(void)
{
    char nm[16];
    const char *s = chord_now(nm);
    uint32_t h = 2166136261u;
    while (*s)
        h = hash(h, (uint8_t)*s++);
    return h;
}
static void sp_snap(void)
{
    int i;
    for (i = 0; i < 4; i++)
        sp.val[i] = (int16_t)knob_get(VIEW_KNOB[ui.view][i]);
    sp.view = ui.view;
    sp.ext = en_ext;
    sp.chord = sp_chord_sig();
}

static void speak(void)
{
    uint32_t now = plat_ms(), c;
    int where = ann_where(), i, changed = -1;
    if (!ann_on()) {
        sp.started = 0;
        sp_said = 0;
        return;
    }
    if (!sp.started || where) {                       /* everything on the screen, in two */
        sp.started = 1;
        sp_snap();
        sp_page(1);
        ann_say(sp_buf, 0, ANN_NOW);
        sp_garden();
        ann_say(sp_buf, 0, 0);
        sp_said = 0;
        return;
    }
    if (sp_said) {                                    /* a button said what it did (and what it changed) */
        sp_said = 0;
        sp_snap();
        return;
    }
    if (en_playing != sp_tp.playing && now - sp_tp.play_t > 150u) {   /* MIDI start / stop */
        sp_tp.playing = en_playing;
        ann_say(en_playing ? "PLAYING" : "RESTING", 0, 0);
    }
    if (en_ext != sp.ext) {                           /* a MIDI clock arrived, or stopped */
        sp.ext = en_ext;
        sp_n = 0;
        sp_cat("Tempo ");
        if (en_ext)
            sp_cat("EXT");
        else
            sp_int((uint32_t)proj.par[P_TEMPO]);
        ann_say(sp_buf, 0, 0);
    }
    if (ui.view != sp.view) {                         /* a new page: said when it settles */
        sp_snap();
        sp_page(0);
        ann_later(sp_buf, ANN_NOW, 200u, now);
        return;
    }
    for (i = 0; i < 4; i++) {                         /* a knob turning */
        int v = knob_get(VIEW_KNOB[ui.view][i]);
        if (v != sp.val[i]) {
            sp.val[i] = (int16_t)v;
            if (changed < 0)
                changed = i;
        }
    }
    if (changed >= 0) {
        sp_n = 0;
        sp_knob(ui.view, changed);
        ann_later(sp_buf, ANN_NOW, 120u, now);
    }
    c = sp_chord_sig();
    if (c != sp.chord) {                              /* the chord moved: queued, after what is being said */
        sp.chord = c;
        sp_n = 0;
        sp_cat("Chord ");
        sp_chord();
        ann_say(sp_buf, 0, 0);
    }
}

#ifdef EN_HOST
/* every page, knob value, chord and message as a screen reader gets them (the "speakdump"
 * command): KIND <tab> the text sent (fm1-reader/tools/audit.mjs puts it in words with web/words/ and checks it) */
static void sp_print(const char *kind, const char *t) { printf("%s\t%s\n", kind, t); }
static void speak_dump(void)
{
    static const char *const MSG[][2] = {{"UPDATE MODE IN", "3.."}, {"UPDATE MODE", "CANCELLED"},
                                         {"NEXT CHORD", "ON THE BAR"}, {"NEXT CHORD", 0}, {"RESTING", 0},
                                         {"PLAYING", 0}, {"HOLD", "ON"}, {"HOLD", "OFF"}, {"SAVED", 0},
                                         {"PERFORM", "ON"}, {"PERFORM", "OFF"}};
    static const char *const WARN[][2] = {{"NOT SAVED", "FLASH ERROR"}};
    project_t keep = proj;
    uint8_t keep_view = ui.view, keep_dirty = ui.dirty, keep_play = sp_tp.playing;
    uint8_t keep_ext = en_ext, keep_frozen = en_frozen, keep_rest = en_pulse_rest, keep_sec = en_section;
    int v, i, x, lo, hi;
    char t[48];
    for (v = 0; v < NVIEWS; v++) {
        ui.view = (uint8_t)v;
        sp_page(0);
        sp_print("SCREEN", sp_buf);
        for (i = 0; i < 4; i++) {
            int k = VIEW_KNOB[v][i];
            knob_range(k, &lo, &hi);
            for (x = lo; x <= hi; x++) {
                if (k < P_NPARAMS)
                    proj.par[k] = (int16_t)x;
                else if (k == K_SLOT)
                    ui.slot = (uint8_t)x;
                else if (k == K_SCR)
                    proj.light = (uint8_t)((x + 2) % 3);
                else if (k == K_DAY)
                    ui.day = (uint8_t)(x == hi ? 0 : x);   /* (left off) */
                else if (k == K_JRP)
                    ui.jr_cur = (uint8_t)x;
                else if (k == K_JRIN)
                    ui.jr_out = (uint8_t)(x ? 0 : 1u << ui.jr_cur);
                else if (k == K_CQ || k == K_CX)
                    proj.par[(k == K_CQ ? P_CQ0 : P_CX0) + ui.slot] = (int16_t)x;
                else if (k == K_LANE)
                    ui.lane = (uint8_t)x;
                else if (k == K_LCH)
                    proj.par[P_SCH0 + lane_seq(ui.lane)] = (int16_t)x;
                else
                    proj.leds = (uint8_t)x;
                sp_n = 0;
                sp_knob(v, i);
                sp_print("KNOB", sp_buf);
            }
            proj = keep;
        }
    }
    for (x = 0; x < 8; x++) {                         /* WHERE: playing, resting, unsaved, a clock, held, custom */
        ui.view = (uint8_t)(x * 3 % NPAGES);
        sp_tp.playing = (uint8_t)(x & 1);
        ui.dirty = (uint8_t)(x >> 1 & 1);
        en_ext = (uint8_t)(x == 3);
        en_frozen = (uint8_t)(x == 5);
        en_pulse_rest = (uint8_t)(x == 2);
        en_section = (uint8_t)(x % EN_NSEC);
        proj.pool = x == 6 ? 0xFFFu : x == 7 ? 0x91u : keep.pool;
        proj.par[P_ROOT] = (int16_t)(x * 5 % 12);
        sp_page(1);
        sp_print("WHERE", sp_buf);
        sp_garden();
        sp_print("WHERE", sp_buf);
    }
    proj = keep;
    ui.dirty = keep_dirty;
    sp_tp.playing = keep_play;
    en_ext = keep_ext;
    en_frozen = keep_frozen;
    en_pulse_rest = keep_rest;
    en_section = keep_sec;
    ui.view = keep_view;
    for (x = 0; x < 12; x++)
        for (i = 0; i < (int)NCHORD_Q; i++) {
            sp_n = 0;
            sp_cat("Chord ");
            sp_chord_q(x, CHORD_Q[i][0]);
            sp_print("CHORD", sp_buf);
        }
    for (i = 0; i < (int)(sizeof MSG / sizeof MSG[0]); i++) {
        msg_text(MSG[i][0], MSG[i][1], t);
        sp_print("MSG", t);
    }
    for (i = 0; i < (int)(sizeof WARN / sizeof WARN[0]); i++) {
        msg_text(WARN[i][0], WARN[i][1], t);
        sp_print("WARN", t);
    }
    for (x = 10; x < LPERF_N; x++) {
        msg_text("SOLO", LPERF_NAME[x], t);
        sp_print("MSG", t);
        msg_text(LPERF_NAME[x], "SOLO OFF", t);
        sp_print("MSG", t);
    }
    msg_text("SOLO", "OFF", t);
    sp_print("MSG", t);
    for (x = 0; x < 10; x++) {
        msg_text(LPERF_NAME[x], x < 5 ? "OFF" : 0, t);
        sp_print("MSG", t);
        if (x < 5) {
            msg_text(LPERF_NAME[x], "ON", t);
            sp_print("MSG", t);
        }
    }
    for (x = 0; x < PERF_N; x++) {               /* (1.3) PERFORM's keys, the ones to come too */
        msg_text(PKEY[x].name, 0, t);
        sp_print("MSG", t);
    }
    msg_text("LATCH", "ON", t);
    sp_print("MSG", t);
    msg_text("LATCH", "OFF", t);
    sp_print("MSG", t);
    msg_text("LATCH", "CLEAR", t);
    sp_print("MSG", t);
    for (x = 0; x < EN_NMODES; x++) {
        msg_text("MODE", EN_MODE_NAME[MODE_ORDER[x]], t);
        sp_print("MSG", t);
    }
    for (x = 0; x < NSLEEP; x++)                 /* (1.1) the sleep timer: said in words, not the screen's */
        sp_print("MSG", SLEEP_SAID[x]);
    sp_print("MSG", "sleeping");
    sp_print("MSG", "awake");
    for (x = 0; x < NLAYER; x++) {                    /* OCT- / OCT+: a level, a mute */
        msg_text(LAYER_NAME[x], "55", t);
        sp_print("MSG", t);
        msg_text(LAYER_NAME[x], "MUTED", t);
        sp_print("MSG", t);
        msg_text(LAYER_NAME[x], "ON", t);
        sp_print("MSG", t);
    }
    for (x = 90; x <= 140; x += 25) {
        char o[8];
        itoa_u((uint32_t)x, o);
        msg_text("TEMPO", o, t);
        sp_print("MSG", t);
    }
    for (x = 0; x < NPIECES; x++) {
        project_piece(x);
        sp_piece_text();
        sp_print("MSG", sp_buf);
        msg_text("RESET", piece_name(x), t);
        sp_print("MSG", t);
    }
    proj = keep;
    sp_print("MSG", "Tempo EXT");
    sp_print("MSG", "Tempo 122");
}
#endif

void ui_init(void)
{
    memset(&ui, 0, sizeof ui);
    memset(&sl, 0, sizeof sl);                   /* (1.1) the sleep timer: off at every start */
    ui_gain_q12 = 4096u;
    plat_screen(1);
    ui.view=V_DUB; dark_page=0; dark_lane=0; dark_edit_pending=0; dark_key=-1; dark_tension=50;
    dark_sel_pending=dark_live_mutes=dark_live_solo=dark_motif_keep=dark_drone_selected=0;
    dark_compare_valid=dark_compare_side=dark_protect_edits=0;
    dark_tools_scene=proj.piece;
    memset(dark_reply,0,sizeof dark_reply);
    en_live_mix(0);
    en_keep_motif(0);
    en_reply_options(0,0,0,0);
    en_tension(dark_tension);
    ui.touched = -1;
    oct_home_take();
    undo_clear();
    lcd_fill(0, 0, 240, 240, K_BG);
    en_play(0);                                 /* FM1 Dark waits for Play. */
    sp_tp.playing = 0;
    sp_tp.play_t = plat_ms();
}

#include "link.c"

/* (1.1) the sleep timer (SLEEP, above), each frame */
static uint32_t later(uint32_t a, uint32_t b) { return (int32_t)(a - b) > 0 ? a : b; }

static void sleep_wake(void)
{
    const uint32_t now = plat_ms();
    sl.asleep = 0;
    sl.waking = 1;
    sl.quiet_t = now;
    ui.act_t = ui.turn_t = now;                  /* (the time starts again) */
    memset(ui.sig, 0, sizeof ui.sig);            /* every band drawn again */
    lcd_fill(0, 0, 240, 240, K_BG);              /* (drawn before the panel wakes: no old picture flashes up) */
    plat_screen(1);
    if (sl.was_playing && !en_playing) {         /* (as PLAY starts it) */
        sp_tp.playing = 1;
        sp_tp.play_t = now;
        en_seed(now);
        en_play(1);
    }
    if (ann_on()) {
        ann_say("awake", 0, ANN_NOW);
        sp_said = 1;
    }
}
/* the gain (the fade out, the fade back in) and falling asleep: 1 while asleep */

/* the touches while asleep, and just woken: 1, input() is not to see them. Asleep: a new press, key or turn wakes it;
 * MIDI is dropped. Woken: the touch that woke it, and any till nothing has been touched for WAKE_QUIET, held back
 * (the panel's state taken as it is, so its release does nothing either) */
static int sleep_input(void)
{
    uint32_t btn, keys, now;
    int k, turned = 0;
    if (!sl.asleep && !sl.waking)
        return 0;
    now = plat_ms();
    btn = plat_buttons() | link_v_btn, keys = plat_keys() | link_v_keys;
    for (k = 0; k < NE; k++)
        turned |= plat_enc(k) != 0;              /* (taken: a turn that wakes it moves nothing) */
    if (sl.asleep) {
        uint32_t pkt;
        while (plat_midi_in(&pkt))
            ;
        if ((btn & ~ui.btn) || (keys & ~ui.keys) || turned)
            sleep_wake();
    } else {
        midi_in();
        if (btn || keys || turned)
            sl.quiet_t = ui.act_t = now;
        else if (now - sl.quiet_t >= WAKE_QUIET)
            sl.waking = 0;
    }
    ui.btn = btn, ui.keys = keys;
    return 1;
}

static void pal_sync(void)
{
    const uint16_t *want = KPAL[screen_light()];
    if (kpal != want) {
        kpal = want;
        memset(ui.sig, 0, sizeof ui.sig);        /* every band drawn again */
    }
}
#include "dark_visual.h"
/* Editors share the scene caption and show exactly the four parameters under the hand. */
static void dark_editor_draw(uint16_t fg,uint16_t dim,uint16_t accent)
{
    static const char *const titles[9]={"Played voice ADSR","Motion LFO","Keyboard arpeggio","Pulse lane 1","Layer mixer","Echo + room","Lead pitch","Lead sound","Drone sound"};
    static const char *const labels[9][4]={
        {"Attack","Decay","Sustain","Release"}, {"Rate","Depth","Shape","Target"},
        {"Style","Division","Octaves","Gate"}, {"Tempo","Length","Chance","Evolve"},
        {"Drone","Lead","Sequence 1","Sequence 2"}, {"Echo","Cloud","Room","Feedback"},
        {"Glide mode","Glide time","Vibrato","Ornament"}, {"Cutoff","Resonance","Drive","Detune"},
        {"Cutoff","Resonance","Detune","Coupling"}
    };
    static const char *const shape[]={"Sine","Triangle","Rise","Steps","Wander"};
    static const char *const target[]={"Tone","Texture","Tremolo","Pan"};
    static const char *const style[]={"Off","Rise","Fall","Pendulum","Random"};
    static const char *const division[]={"1/4","1/8","1/16"};
    int page=dark_page-4;
    cv_text(12,85,&FONT_B,dark_page==7 && dark_lane?"Pulse lane 2":titles[page],accent);
    if(dark_page==4) {
        int a=8+proj.par[P_DENV_A]*36/100,d=8+proj.par[P_DENV_D]*36/100,r=8+proj.par[P_DENV_R]*36/100;
        int sy=129-proj.par[P_DENV_S]*22/100;
        cv_line(12,129,12+a,107,dim);cv_line(12+a,107,12+a+d,sy,dim);
        cv_line(12+a+d,sy,228-r,sy,dim);cv_line(228-r,sy,228,129,dim);
        int level=(int)(fm_clampf(en_dark_env,0.0f,1.0f)*22.0f);
        cv_rect(230,129-level,3,level+1,accent);
    } else if(dark_page==5) {
        int kind=proj.par[P_DLFO_SHAPE],py=118;
        for(int k=0;k<=108;k++) {
            float ph=(float)k/54.0f,cycle=ph-(float)(int)ph,v;
            if(kind==0) v=fm_sinf(ph*FM_TWO_PI);
            else if(kind==1) v=1.0f-4.0f*fm_fabsf(cycle-.5f);
            else if(kind==2) v=2.0f*cycle-1.0f;
            else if(kind==3) v=(float)((k/14)%4)*(2.0f/3.0f)-1.0f;
            else v=.55f*fm_sinf(ph*4.3f)+.3f*fm_sinf(ph*9.1f);
            int y=118-(int)(10.0f*v);
            if(k)cv_line(10+2*k,py,12+2*k,y,dim);
            py=y;
        }
        int live=118-(int)(fm_clampf(en_dark_lfo,-1.0f,1.0f)*10.0f);
        cv_rect(230,live-1,3,3,accent);
    } else if(dark_page==6) {
        if(!proj.par[P_DARP_STYLE]) cv_text(12,109,&FONT_S,"Off: keys invite a normal reply",dim);
        else {
            for(int k=0;k<12;k++) {
                int height=4+(k%4)*4;
                cv_rect(14+18*k,128-height,10,height,(en_dark_arp_step%12u)==(unsigned)k?accent:dim);
            }
        }
    } else if(dark_page==7) {
        int n=proj.par[dark_lane?P_SEQ2LEN:P_SEQLEN];
        for(int k=0;k<n;k++)cv_rect(12+216*k/n,111,216/n-3,13,(en_seq_lane[dark_lane]>>k)&1u?accent:dim);
    } else {
        static const char *const guide[] = {
            "Balance the four sound layers", "Shape the space and its tail",
            "Shape note transitions and pitch", "Shape the melody and keyboard",
            "Shape the sustained layers"
        };
        cv_text(12,110,&FONT_S,guide[dark_page-8],dim);
    }
    for(int k=0;k<4;k++) {
        int param=dark_knob_param(k),v=proj.par[param],y=138+19*k;
        char value[12];const char *text=value;
        itoa_u((uint32_t)v,value);
        if(param==P_DLFO_SHAPE)text=shape[v];
        else if(param==P_DLFO_DEST)text=target[v];
        else if(param==P_DARP_STYLE)text=style[v];
        else if(param==P_DARP_DIV)text=division[v];
        else if(dark_page>=10) en_param_text(param,v,value);
        cv_text(12,y,&FONT_B,labels[page][k],fg);
        cv_text(226-text_w(&FONT_B,text),y,&FONT_B,text,fg);
        const en_param_t *info=en_param_info(param);
        int width=48*(v-info->lo)/(info->hi-info->lo);
        cv_rect(110,y+7,48,2,dim);cv_rect(110,y+7,width,2,accent);
    }
    static const char *const footer[] = {
        "ENV: Lead pitch   HOME: back", "HOME: back   SELECT: Tension",
        "HOME: back   SELECT: Tension", "SEQ: other lane   HOME: back",
        "EDIT: Lead sound   Hold: restart", "FX: help   HOME: back",
        "ENV: Envelope   HOME: back", "EDIT: Drone sound   HOME: back",
        "EDIT: Drone layers   HOME: back"
    };
    cv_text(12,220,&FONT_S,footer[page],dim);
}
static void dark_tools_draw(uint16_t fg,uint16_t dim,uint16_t accent)
{
    static const char *const title[]={"Live mix","Motif and algorithm","Shape the reply","Compare and undo"};
    static const char *const guide[]={
        "Turn left to mute, right to solo", "Keep a motif; let Algorithm evolve",
        "Your keys stay in the scene's scale", "Turn a knob to act   SAVE to keep"
    };
    static const char *const layers[]={"Drone","Lead","Pulse 1","Pulse 2"};
    static const char *const reply_labels[]={"Mode","Wait","Frequency","Shape"};
    static const char *const reply_text[4][3]={
        {"Scene","Keys only"}, {"Scene","Soon","Long"}, {"Every","Half","Rare"}, {"Scene","Echo"}
    };
    static const char *const compare[]={"Capture A","Switch A/B","Undo edit","Redo edit"};
    const unsigned page=dark_page-DARK_LIVE_MIX;
    cv_text(12,85,&FONT_B,title[page],accent);
    cv_text(12,110,&FONT_S,guide[page],dim);
    for(unsigned k=0;k<4;k++) {
        const char *label="", *value="";
        if(page==0) {
            const unsigned bit=1u<<k;
            label=layers[k];
            value=dark_live_solo&bit?"Solo":dark_live_mutes&bit?"Muted":dark_live_solo?"Quiet":"Live";
        } else if(page==1 && k==0) {
            label="Keep";
            value=!dark_motif_keep?"Evolving":en_motif_held?"Held":"Waiting";
        } else if(page==1 && k==1) {
            label="Algorithm";
            value=dark_evolve_on?"Evolving":"Fixed";
        } else if(page==2) {
            label=reply_labels[k];
            value=reply_text[k][dark_reply[k]];
        } else if(page==3) {
            label=compare[k];
            if(k==1) value=!dark_compare_valid?"Set A first":dark_compare_side?"On B":"On A";
        }
        const int y=135+20*(int)k;
        cv_text(12,y,&FONT_B,label,fg);
        cv_text(226-text_w(&FONT_B,value),y,&FONT_B,value,accent);
    }
    cv_text(12,220,&FONT_S,"SEL: next tool   HOME: back",dim);
}

static void dark_drone_draw(uint16_t fg, uint16_t dim, uint16_t accent)
{
    const int detail = dark_page == DARK_DRONE_DETAIL;
    const unsigned count = en_drone_layer_count(proj.piece);
    const unsigned split = (count + 1u) / 2u;
    const char *const labels[2][4] = {{"Layer","Level","Tone","Motion"}, {"Layer","Beat","Room","Motion"}};
    const uint16_t tile = RGB(32,39,50), selected = RGB(83,43,47);
    char number[5];
    cv_text(12,86,&FONT_B,detail ? "Drone space and beat" : "Drone layers",accent);
    itoa_u(count,number);
    cv_text(222-text_w(&FONT_S,number),87,&FONT_S,number,dim);
    for (unsigned i = 0; i < count; i++) {
        const int x = i < split ? 10 : 123;
        const int y = 108 + (int)(i % split) * 19;
        const int hot = i == dark_drone_selected;
        const unsigned level = en_drone_layer_get(proj.piece,i,EN_DRONE_LEVEL);
        const char *value = "Off";
        if (level) {
            itoa_u(level,number);
            value = number;
        }
        cv_rect(x,y-1,107,17,hot ? selected : tile);
        if (hot) cv_rect(x,y-1,2,17,accent);
        cv_text(x+5,y,&FONT_S,en_drone_layer_name(proj.piece,i),hot ? fg : dim);
        cv_text(x+102-text_w(&FONT_S,value),y,&FONT_S,value,hot ? accent : fg);
    }
    for (unsigned k = 0; k < 4; k++) {
        const int x = 10 + (int)k*56;
        const unsigned value = !k ? dark_drone_selected + 1u : en_drone_layer_get(
            proj.piece,dark_drone_selected,dark_drone_controls[detail][k-1u]);
        itoa_u(value,number);
        cv_rect(x,188,52,32,tile);
        cv_text(x+(52-text_w(&FONT_XS,labels[detail][k]))/2,189,&FONT_XS,labels[detail][k],dim);
        cv_text(x+(52-text_w(&FONT_B,number))/2,203,&FONT_B,number,fg);
    }
    cv_text(12,225,&FONT_XS,detail ? "EDIT: mixer   HOME: back" : "EDIT: beat and room   HOME: back",dim);
}

/* FM1 Dark: one readable Play screen, a scene list and a short guide.
 * Draw in two strips to keep the platform's existing small framebuffer. */
static void dark_draw(void)
{
    static uint32_t previous;
    const uint32_t variant=project_variant_get(proj.piece);
    const char *palette=en_variant_name(proj.piece,variant);
    const int octave=proj.par[P_LOCT];
    uint32_t h=hash(0x4441524bu,(uint32_t)proj.piece | (uint32_t)en_playing<<8 |
        (uint32_t)dark_page<<9 | (uint32_t)ui.restart<<14 | (uint32_t)en_frozen<<15 | (uint32_t)(ui.keys!=0)<<16);
    h=hash(hash(hash(h,variant),(uint32_t)dark_tension),(uint32_t)(octave+2));
    for(int k=0;k<4;k++) h=hash(h,(uint32_t)proj.par[dark_knob_param(k)]);
    h=hash(h,dark_lane);
    h=hash(h,(uint32_t)dark_evolve_on<<8 | en_journey_stage);   /* (1.1.1) the stage's name redraws as it changes */
    if (dark_page >= DARK_DRONE_LAYERS) {
        h=hash(h,dark_drone_selected);
        for (unsigned i=0; i<en_drone_layer_count(proj.piece); i++)
            h=hash(h,en_drone_layer_get(proj.piece,i,EN_DRONE_LEVEL));
        for (unsigned k=EN_DRONE_TONE; k<EN_DRONE_CONTROLS; k++)
            h=hash(h,en_drone_layer_get(proj.piece,dark_drone_selected,k));
    } else if(dark_in_live_tools()) {
        h=hash(h,dark_live_mutes | (uint32_t)dark_live_solo<<4 | (uint32_t)dark_motif_keep<<8 |
            (uint32_t)en_motif_held<<9 | (uint32_t)dark_compare_valid<<10 | (uint32_t)dark_compare_side<<11);
        for(unsigned k=0;k<4;k++) h=hash(h,dark_reply[k]);
    }
    if(dark_page>=4 && dark_page<=7 && en_playing) h=hash(h,plat_ms()/100u);
    const uint32_t now=plat_ms();
    if(h==previous) {
        if(dark_page==3 && en_playing && now-dv_time>=100u) {
            dv_time=now; dark_visual_draw();
        }
        return;
    }
    previous=h;
    const uint16_t bg=RGB(15,19,26), fg=RGB(246,247,250), dim=RGB(182,196,211), accent=RGB(255,122,104);
    static const char *const families[]={"Alien & Meditative","Ritual & Haunted","Industrial & Cosmic","Solar"};
    static const char *const octaves[]={"-2","-1","0","+1"};
    for(int band=0;band<2;band++) {
        cv_begin(240,120,bg); cv_oy=-120*band;
        cv_text(12,5,&FONT_B,"FM1 DARK",accent);
        cv_text(147,5,&FONT_B,en_playing?(en_frozen?"HOLDING":"PLAYING"):"READY",fg);
        if(dark_page==1) {
            char page[4];itoa_u((uint32_t)proj.piece/8+1,page);
            cv_text(12,26,&FONT_B,"Scene library",fg);
            int x=cv_text(169,30,&FONT_S,page,accent);
            x=cv_text(x,30,&FONT_S," / ",dim);
            itoa_u((NPIECES+7)/8,page);
            cv_text(x,30,&FONT_S,page,dim);
            const int first=proj.piece/8*8;
            for(int row=0;row<8 && first+row<NPIECES;row++) {
                int k=first+row,y=45+row*18;
                if(k==proj.piece) cv_rect(8,y-1,224,18,RGB(111,43,37));
                char n[4]; itoa_u((uint32_t)k+1,n);
                cv_text(13,y,&FONT_B,n,accent);
                const char *name=piece_name(k);
                cv_text(37,y,text_w(&FONT_B,name)<=191?&FONT_B:&FONT_S,name,fg);
            }
            char value[5];itoa_u(variant+1,value);
            x=cv_text(12,198,&FONT_XS,"V",dim);
            x=cv_text(x,198,&FONT_XS,value,fg);
            x=cv_text(x,198,&FONT_XS,"/64 ",dim);
            x=cv_text(x,198,&FONT_XS,palette,fg);
            x=cv_text(x,198,&FONT_XS,"  Tension ",dim);
            itoa_u((uint32_t)dark_tension,value);x=cv_text(x,198,&FONT_XS,value,fg);
            x=cv_text(x,198,&FONT_XS,"  Oct ",dim);
            cv_text(x,198,&FONT_XS,octaves[octave+2],fg);
            cv_text(12,219,&FONT_S,"PRESETS: choose   HOME: back",dim);
        } else if(dark_page==2) {
            cv_text(12,27,&FONT_L,"Make it yours",fg);
            static const char *const lines[]={
                "PRESETS: scene   ALGO: drone voice", "SELECT: Tension   OCT: key range", "HOME: Activity / Grit / space / drift",
                "ENV: envelope / lead pitch", "LFO: rate / depth / shape / target", "ARP: held-key arpeggio",
                "SEQ: pulse controls; again lane 2", "EDIT: mixer / lead / drone", "FX: space; again this guide",
                "REC: hold   SAVE: keep edits", "Hold SEL: Live Tools"};
            for(int k=0;k<11;k++) cv_text(12,56+15*k,&FONT_S,lines[k],k<6?fg:dim);
            cv_text(12,221,&FONT_S,"HOME: Listen / controls",accent);
        } else {
            const char *name=piece_name(proj.piece);
            char ordinal[5]; itoa_u((uint32_t)proj.piece+1,ordinal);
            const felucca_font_t *font=&FONT_M;
            if(text_w(font,ordinal)+text_w(font,". ")+text_w(font,name)>216) font=&FONT_B;
            if(text_w(font,ordinal)+text_w(font,". ")+text_w(font,name)>216) font=&FONT_S;
            int hx=cv_text(12,25,font,ordinal,fg);
            hx=cv_text(hx,25,font,". ",fg);
            hx=cv_text(hx,25,font,name,fg);
            char total[4]; itoa_u(NPIECES,total);
            int tx=228-text_w(&FONT_XS,total)-text_w(&FONT_XS,"of ");
            if(hx+8<=tx) {
                tx=cv_text(tx,31,&FONT_XS,"of ",dim);
                cv_text(tx,31,&FONT_XS,total,dim);
            }
            char n[5];itoa_u(variant+1,n);
            int x=cv_text(12,49,&FONT_S,"V",dim);
            x=cv_text(x,49,&FONT_S,n,fg);
            x=cv_text(x,49,&FONT_S,"/64  ",dim);
            x=cv_text(x,49,&FONT_S,palette,fg);
            {   /* (1.1) Evolving: the Journey's stage in its place, at the right (if the palette leaves it room) */
                static const char *const STAGE[DJ_NSTAGE]={"Emerge","Unfold","Develop","Summit","Dissolve","Rest"};
                const char *mode=dark_evolve_on?"Evolve":ui.restart?"Restart":"Blend";
                int mx=184;
                if(dark_evolve_on && en_journey_stage<DJ_NSTAGE) {
                    const int w=text_w(&FONT_S,STAGE[en_journey_stage]);
                    if(228-w>=x+6) mode=STAGE[en_journey_stage], mx=228-w;
                }
                cv_text(mx,49,&FONT_S,mode,accent);
            }
            x=cv_text(12,66,&FONT_S,"Tension ",dim);
            itoa_u((uint32_t)dark_tension,n);cv_text(x,66,&FONT_S,n,fg);
            x=cv_text(139,66,&FONT_S,"Oct ",dim);
            cv_text(x,66,&FONT_B,octaves[octave+2],fg);
            if(dark_page>=DARK_DRONE_LAYERS) dark_drone_draw(fg,dim,accent);
            else if(dark_in_live_tools()) dark_tools_draw(fg,dim,accent);
            else if(dark_page>=4) dark_editor_draw(fg,dim,accent);
            else if(dark_page==3) {
                cv_text(12,187,&FONT_S,ui.keys?"Listening... let go for a reply":"Tap any key to invite a reply",accent);
                static const char *const label[4]={"Activity","Grit","Distance","Drift"};
                for(int k=0;k<4;k++) {
                    itoa_u((uint32_t)proj.par[P_DACT+k],n);
                    cv_text(12+55*k+(52-text_w(&FONT_S,label[k]))/2,205,&FONT_S,label[k],dim);
                    cv_text(12+55*k+(52-text_w(&FONT_B,n))/2,222,&FONT_B,n,fg);
                }
            } else {
                cv_text(12,85,&FONT_S,families[en_scene_family(proj.piece)],dim);
                static const char *const label[4]={"Activity","Grit","Distance","Drift"};
                static const char *const hint[4]={"more notes","rougher sound","more space","more movement"};
                for(int k=0;k<4;k++) {
                    int y=106+27*k,v=proj.par[P_DACT+k]; itoa_u((uint32_t)v,n);
                    cv_text(12,y,&FONT_B,label[k],fg);
                    cv_text(88,y+2,&FONT_S,hint[k],dim);
                    cv_text(224-text_w(&FONT_B,n),y,&FONT_B,n,fg);
                    cv_rect(12,y+19,212,3,RGB(53,64,77));
                    cv_rect(12,y+19,212*v/100,3,accent);
                }
                cv_text(12,220,&FONT_S,en_playing?"HOME: Listen   FX: help":"PLAY: begin   FX: help",dim);
            }
        }
        cv_blit(0,(uint32_t)(120*band));
    }
    if(dark_page==3) { dv_time=now; dark_visual_draw(); }
}

void ui_frame(void)
{
    pal_sync();
    input();
    dark_evolve_tick();
    {   /* (0.16.1) said when a computer starts or stops reading USB audio (the engine mutes the FM-1 meanwhile) */
        static uint8_t usb_was;
        if (en_dev_mute != usb_was) {
            usb_was = en_dev_mute;
            say("USB AUDIO", usb_was ? "FM-1 muted" : "FM-1 on");
        }
    }
    autosave();
    undo_tick();
    dark_draw();
    leds();
    speak();
    ann_tick(plat_ms());
    link_tick(plat_ms());
    ui.frame++;
}

void ui_input_only(void)
{
    if (!sleep_input())
        input();
}

/* (AISLING) the launch screen, the user's: a green triskele growing out from its three centres, then AISLING large under
 * it and "by S. CUMMINS" in orange (the flag's three colours, the name between), on black among a few stars, fading in;
 * the version small at the foot. Frame f of UI_SPLASH_N, drawn whole (two bands of 240 x 120) */


#include "dark_splash.h"

void ui_splash(int f) { dark_splash(f); }
