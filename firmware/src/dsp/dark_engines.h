/* SPDX-License-Identifier: GPL-3.0-only
 * FM1 Dark 0.15: ALGORITHM 33-64 select one of 32 analog-voiced drone engines.
 * Research and design: docs/dark/research/. Original implementation.
 * This header holds the identity of each engine; the DSP is in dark_engines_impl.h. */
#ifndef FM1_DARK_ENGINES_H
#define FM1_DARK_ENGINES_H
#include <stdint.h>

#define DK_ENGINES 32
#define DK_FIRST_VARIANT 32u
#define DK_VARIANTS 64u
#define DK_VOICES 10

/* One sounding drone note: frequency, linear gain (envelope applied), pan -1..1. */
typedef struct { float hz, amp, pan; } dk_voice_t;

/* What the scene asks of the engine this block. Slots are stable across calls:
 * legacy scenes use slot bank*5 + voice (pedal is voice 4), Solar scenes slot = pair. */
typedef struct {
    dk_voice_t v[DK_VOICES];
    unsigned n;
    float root_hz;                       /* the scene's tonic, for engines that voice one centre */
    float grit, drift, tension, distance, activity, color, motion;   /* 0..1, color/motion -1..1 */
    uint32_t seed;                       /* the scene's unit: tolerances and character */
} dk_ctx_t;

static const char *const DK_NAMES[DK_ENGINES] = {
    "Negistor Choir", "Srapa Siren", "Organism", "Standing Wave",
    "Iron Throat", "Rungler", "Twin Scream", "Ring Matrix",
    "Mixtur", "Undertow", "Timbre Fold", "Vactrol Rite",
    "Sideband", "Dusk Brass", "Vector Wraith", "Still Partials",
    "Jawari", "Bowl Beat", "Tam-tam Bloom", "Ash Organ",
    "Kargyraa", "Earth Pipe", "Spectral Bank", "Sympathetic",
    "Transformer", "Ventilation", "Iron Bells", "Shortwave",
    "Risset Descent", "Disintegration", "Grain Cathedral", "Seismic",
};

/* -1 for the original 32 positions, else the engine 0..31. */
static inline int dark_engine_of(uint32_t variant)
{
    variant %= DK_VARIANTS;
    return variant < DK_FIRST_VARIANT ? -1 : (int)(variant - DK_FIRST_VARIANT);
}

static inline const char *dark_engine_name(unsigned engine)
{
    return DK_NAMES[engine < DK_ENGINES ? engine : 0];
}
#endif
