/* SPDX-License-Identifier: GPL-3.0-only
 * Original FM1 Dark performance DSP. Concept study: docs/dark/PERFORMANCE-SOURCES.md.
 * No GR!MM, FRASIL or Prysm implementation copied. No heap or audio delay buffers.
 */
#ifndef FM1_DARK_PERFORMANCE_H
#define FM1_DARK_PERFORMANCE_H
#include "fastmath.h"
enum { DP_IDLE,DP_ATTACK,DP_DECAY,DP_SUSTAIN,DP_RELEASE };
typedef struct {
    float level,attack,decay,sustain,release,residual,base_attack,base_release;
    int stage,lastgate,control[4],configured,legacy;
} dp_env_t;
typedef struct {
    float phase,value,step,held,from,end;
    uint32_t rng,remaining;
} dp_lfo_t;
static inline int dp_control(int x) { return x<0?0:x>100?100:x; }
/* Explicit envelope times describe a 60 dB approach; compute only when edited. */
static inline float dp_env_coefficient(float seconds) {
    return 1.0f-fm_expf(-6.90775528f/((float)EN_SR*seconds));
}
static inline void dp_env_set(dp_env_t *s,int a,int d,int sustain,int r,float base_attack,float base_release) {
    a=dp_control(a);d=dp_control(d);sustain=dp_control(sustain);r=dp_control(r);
    if(s->configured && s->control[0]==a && s->control[1]==d && s->control[2]==sustain && s->control[3]==r &&
       s->base_attack==base_attack && s->base_release==base_release)return;
    float old_sustain=s->sustain;
    s->base_attack=base_attack;s->base_release=base_release;
    s->attack=a?dp_env_coefficient(.002f*fm_exp2f(12.5507468f*(float)(a-1)/99.0f)):fm_clampf(base_attack,0,1);
    s->decay=dp_env_coefficient(.02f*fm_exp2f(9.22881869f*(float)d*.01f));
    s->release=r?dp_env_coefficient(.3f*fm_exp2f(6.64385619f*(float)(r-1)/99.0f)):fm_clampf(base_release,0,1);
    s->sustain=(float)sustain*.01f;s->legacy=!a && sustain==100 && !r;
    s->control[0]=a;s->control[1]=d;s->control[2]=sustain;s->control[3]=r;s->configured=1;
    s->level=fm_clampf(s->level,0,1);
    if(s->stage==DP_SUSTAIN && old_sustain!=s->sustain)s->stage=DP_DECAY;
    s->residual=s->stage==DP_ATTACK?1.0f-s->level:s->level-s->sustain;
}
static inline float dp_env_tick(dp_env_t *s,int gate) {
    gate=gate!=0;
    if(gate!=s->lastgate) {
        s->stage=gate?DP_ATTACK:DP_RELEASE;
        s->residual=1.0f-s->level;
        s->lastgate=gate;
    }
    if(s->legacy) {
        s->level+=((gate?1.0f:0.0f)-s->level)*(gate?s->attack:s->release);
        return s->level;
    }
    switch(s->stage) {
    case DP_ATTACK:
        /* Track distance separately: a 12-second float attack must reach its end. */
        s->residual*=1.0f-s->attack;s->level=1.0f-s->residual;
        if(s->residual<=.001f) { s->level=1;s->stage=DP_DECAY;s->residual=1.0f-s->sustain; }
        break;
    case DP_DECAY:
        s->residual*=1.0f-s->decay;s->level=s->sustain+s->residual;
        if(fm_fabsf(s->residual)<=.001f) { s->level=s->sustain;s->stage=DP_SUSTAIN; }
        break;
    case DP_SUSTAIN: s->level=s->sustain;break;
    case DP_RELEASE:
        s->level+=(0.0f-s->level)*s->release;
        if(s->level<.000001f) { s->level=0;s->stage=DP_IDLE; }
        break;
    default:s->level=0;break;
    }
    return s->level; /* Coefficients and starting level are bounded by dp_env_set. */
}
static inline float dp_lfo_hz(int rate) {
    return .003f*fm_exp2f(10.7027499f*(float)dp_control(rate)*.01f);
}
static inline float dp_lfo_random(dp_lfo_t *s) {
    uint32_t x=s->rng;x^=x<<13;x^=x>>17;x^=x<<5;s->rng=x;
    return (float)(x>>8)*(1.0f/8388608.0f)-1.0f;
}
static inline void dp_lfo_reset(dp_lfo_t *s,uint32_t seed) {
    *s=(dp_lfo_t){0};s->rng=seed?seed:0x4D503146u;
    s->from=dp_lfo_random(s);s->held=dp_lfo_random(s);
}
static inline void dp_lfo_block(dp_lfo_t *s,uint32_t n,int rate,int depth,int shape) {
    if(!n)return;
    if(!s->rng)dp_lfo_reset(s,0);
    s->value=fm_clampf(s->value,-1,1);
    s->phase+=dp_lfo_hz(rate)*(float)n/(float)EN_SR;
    while(s->phase>=1.0f) { s->phase-=1.0f;s->from=s->held;s->held=dp_lfo_random(s); }
    float target,p=s->phase;
    switch(shape) {
    case 1:target=1.0f-4.0f*fm_fabsf(p-.5f);break;
    case 2:target=2.0f*p-1.0f;break;
    case 3:target=s->held;break;
    case 4:target=s->from+(s->held-s->from)*p*p*(3.0f-2.0f*p);break;
    default:target=fm_sinf(FM_TWO_PI*p);break;
    }
    depth=dp_control(depth);
    if(!depth && fm_fabsf(s->value)<.000001f) {
        s->value=s->step=s->end=0;s->remaining=n;return;
    }
    target=fm_clampf(target,-1,1)*(.01f*(float)depth);
    /* At least 30 ms of slew for shape/depth edits and discontinuous wave edges. */
    s->step=(target-s->value)/fm_maxf((float)n,.03f*(float)EN_SR);
    s->end=fm_clampf(s->value+s->step*(float)n,-1,1);s->remaining=n;
}
static inline float dp_lfo_tick(dp_lfo_t *s) {
    /* Derive each point from the bounded end: no accumulated float rounding drift. */
    if(s->remaining) { s->remaining--;s->value=s->end-s->step*(float)s->remaining; }
    return s->value;
}
#endif
