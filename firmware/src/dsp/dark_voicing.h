/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef FM1_DARK_VOICING_H
#define FM1_DARK_VOICING_H

/* Eight oscillator/filter combinations. The low register stays anchored
 * while the upper voices, passband and resonance change together. */
enum { DV_SINE, DV_SAW, DV_PULSE };
typedef struct {
    unsigned wave;
    float weight, width, cut, damping, band, beat, echo, room, trim;
} dark_voicing_t;
static const dark_voicing_t DARK_VOICINGS[8] = {
    {DV_SAW,   .34f, .43f, .85f, 1.18f, .06f,  .65f, .8f, 1.05f, 1.00f},
    {DV_PULSE, .76f, .24f, .94f,  .78f, .66f, 1.40f, 1.0f, .85f, 1.05f},
    {DV_SAW,   .81f, .48f, 1.55f, 1.00f, .12f, 2.30f, .75f, .92f, 1.10f},
    {DV_SINE,  .86f, .50f, .48f, 1.35f, .02f,  .45f, .45f, 1.18f, 1.11f},
    {DV_PULSE, .66f, .16f, 1.36f, .66f, .84f, 2.70f, 1.30f, .78f, 1.38f},
    {DV_SAW,   .68f, .35f, .67f,  .54f, .36f,  .80f, 1.46f, 1.02f, 1.04f},
    {DV_PULSE, .60f, .39f, 1.08f, .90f, .27f, 3.50f, .92f, 1.22f, 1.06f},
    {DV_SINE,  .70f, .50f, 1.52f, .70f, .93f, 1.90f, 1.20f, 1.34f, 1.18f},
};
typedef struct { float cut, beat, wet, width; } dark_treatment_t;
static const dark_treatment_t DARK_TREATMENTS[4] = {
    {1.00f, 1.00f, 1.00f, .00f},
    { .56f,  .65f,  .58f, .07f},
    {1.38f, 1.65f,  .86f,-.04f},
    { .84f, 2.10f, 1.28f, .04f},
};

static unsigned dark_voicing_index(int scene, unsigned variant)
{
    /* Voice at the first detent, in preset order. Each scene still offers all eight. */
    static const unsigned char first[] = {
        0,7,3,1,5,3,2,6, 7,1,3,0,7,5,1,3,
        0,7,3,4,5,7,2,3, 6,0,5,4,7,1,2,6,
        0,2,3,1,7,4,2,5, 3,1,5,0,6,7,2,3,
        3,4,7,2,1,6,5,0
    };
    unsigned start = (unsigned)scene < sizeof first ? first[scene] : 0;
    return (variant & 24u) + ((variant + start) & 7u);
}

static const char *const DARK_VOICING_NAMES[32] = {
    "Ember", "Reed", "Brass", "Sub", "Wire", "Moor", "Swarm", "Halo",
    "Ember Low", "Reed Low", "Brass Low", "Sub Low", "Wire Low", "Moor Low", "Swarm Low", "Halo Low",
    "Ember Edge", "Reed Edge", "Brass Edge", "Sub Edge", "Wire Edge", "Moor Edge", "Swarm Edge", "Halo Edge",
    "Ember Veil", "Reed Veil", "Brass Veil", "Sub Veil", "Wire Veil", "Moor Veil", "Swarm Veil", "Halo Veil",
};
#endif
