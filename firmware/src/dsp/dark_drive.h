/* SPDX-License-Identifier: GPL-3.0-only
 * FM1 Dark drive adapted from Niagara Drift, Evan Yerburgh, drone_fx.c and drone.c
 * revision 887c3d7aa5dcb78eca2778dd910a637096438e4f (2026).
 * Retains its biased rational clip, 26 dB drive, power matching and ~5 Hz DC removal.
 * The follower uses the previous block so the firmware only visits each output sample once.
 */
#ifndef FM1_DARK_DRIVE_H
#define FM1_DARK_DRIVE_H
#include "fastmath.h"
typedef struct {
    float mix, gain, match, dm, dg, da, dc[2], pi, pw, in, wet;
    uint32_t count;
} dark_drive_t;
static float dark_sat(float x) {
    x=fm_clampf(x,-3.0f,3.0f);
    float x2=x*x;
    return x*(27.0f+x2)/(27.0f+9.0f*x2);
}
static void dark_drive_set(dark_drive_t *s,float amount,uint32_t n) {
    if (!n) return;
    float a=fm_minf((float)s->count/(0.3f*EN_SR),1.0f);
    s->pi+=(s->in-s->pi)*a; s->pw+=(s->wet-s->pw)*a;
    float match=s->pw>1e-12f ? fm_clampf(fm_sqrtf(s->pi/s->pw),0.02f,1.0f) : 1.0f;
    s->dm=(fm_minf(amount*5.0f,1.0f)-s->mix)/(float)n;
    s->dg=(fm_exp2f(amount*4.32192809f)-s->gain)/(float)n;
    s->da=(match-s->match)/(float)n;
    s->in=s->wet=0.0f; s->count=0;
}
static void dark_drive_tick(dark_drive_t *s,float *l,float *r) {
    float x[2]={*l,*r}, y[2];
    s->mix+=s->dm; s->gain+=s->dg; s->match+=s->da;
    for(int c=0;c<2;c++) {
        y[c]=dark_sat(s->gain*x[c]+0.2f)-dark_sat(0.2f);
        s->in+=x[c]*x[c]; s->wet+=y[c]*y[c];
        s->dc[c]+=(y[c]-s->dc[c])*0.0007f;
        y[c]=x[c]+((y[c]-s->dc[c])*s->match-x[c])*s->mix;
    }
    s->count++;
    *l=y[0]; *r=y[1];
}
#endif
