/* SPDX-License-Identifier: GPL-3.0-only
 * FM1 Dark drive adapted from Niagara Drift, Evan Yerburgh, drone_fx.c and drone.c
 * revision 887c3d7aa5dcb78eca2778dd910a637096438e4f (2026).
 * Retains its biased rational clip, power matching and ~5 Hz DC removal;
 * extends drive to 48 dB so quiet FM1 textures reach audible saturation.
 * The follower uses the previous block so the firmware only visits each output sample once.
 */
#ifndef FM1_DARK_DRIVE_H
#define FM1_DARK_DRIVE_H
#include "fastmath.h"
typedef struct {
    float mix, gain, match, ceiling, flat_match, dm, dg, da, dc[2], pi, pw, in, wet;
    uint32_t count;
} dark_drive_t;
static float dark_sat(float x) {
    x=fm_clampf(x,-3.0f,3.0f);
    float x2=x*x;
    return x*(27.0f+x2)/(27.0f+9.0f*x2);
}
static void dark_drive_set(dark_drive_t *s,float amount,uint32_t n) {
    if (!n) return;
    amount=fm_clampf(amount,0.0f,1.0f);
    float gain=1.0f+255.0f*amount*amount;
    /* Finish sub-ulp ramps so steady gain can use the cached limit. */
    if(fm_fabsf(gain-s->gain)<.00001f*fm_maxf(gain,1.0f))s->gain=gain;
    float a=fm_minf((float)s->count/(0.3f*EN_SR),1.0f);
    s->pi+=(s->in-s->pi)*a; s->pw+=(s->wet-s->pw)*a;
    /* Carry the power estimate to the new drive, capped by the clip's range. */
    if(s->count && s->gain>0.0f) {
        float scale=gain/s->gain;
        s->pw=fm_minf(s->pw*scale*scale,2.88f*(float)s->count);
    }
    float match=s->pw>1e-12f ? fm_clampf(fm_sqrtf(s->pi/s->pw),0.001f,1.0f) : 1.0f/gain;
    /* Linear gain and inverse-gain ramps otherwise form a loud midpoint hump. */
    s->ceiling=fm_maxf(s->match*s->gain,match*gain);
    s->flat_match=s->ceiling/fm_maxf(s->gain,1.0f);
    s->dm=(amount-s->mix)/(float)n;
    s->dg=(gain-s->gain)/(float)n;
    s->da=(match-s->match)/(float)n;
    s->in=s->wet=0.0f; s->count=0;
}
static void dark_drive_tick(dark_drive_t *s,float *l,float *r) {
    float x[2]={*l,*r}, y[2];
    s->mix+=s->dm; s->gain+=s->dg; s->match+=s->da;
    /* Steady drive has one reciprocal per block; moved gain retains the safe sample ramp. */
    float limit=s->dg==0.0f?s->flat_match:s->ceiling/fm_maxf(s->gain,1.0f);
    float match=fm_minf(s->match,limit);
    for(int c=0;c<2;c++) {
        y[c]=dark_sat(s->gain*x[c]+0.2f)-dark_sat(0.2f);
        s->in+=x[c]*x[c]; s->wet+=y[c]*y[c];
        s->dc[c]+=(y[c]-s->dc[c])*0.0007f;
        y[c]=x[c]+((y[c]-s->dc[c])*match-x[c])*s->mix;
    }
    s->count++;
    *l=y[0]; *r=y[1];
}
#endif
