/* SPDX-License-Identifier: GPL-3.0-only
 * Original FM1 Dark evolving texture layer. Design references and exact revisions:
 * docs/dark/SOUND-DESIGN.md. No source or sound data copied from those engines.
 * Four independently wandering partials, a coupled phase-modulation strand and
 * three shared breath resonances. Half-rate synthesis, linearly reconstructed;
 * a private random stream never consumes the generative scheduler’s dice.
 */
#ifndef FM1_DARK_TEXTURE_H
#define FM1_DARK_TEXTURE_H
#include <stdint.h>
#include "fastmath.h"
#ifndef DARK_SINE
#define DARK_SINE(t) sine(t)
#endif
#define DT_RATE 22050.0f
typedef struct {
    float ratio[4],weight[4],formant[3];
    float fmratio,fmdepth,air,ring,body,spread;
} dark_texture_program_t;
static const dark_texture_program_t DT_PROGRAM[8]={
    {{1,2.003f,3.51f,5.02f},{.72f,.27f,.14f,.10f},{420,910,1800},1.99f,.12f,.02f,.12f,.65f,.75f},
    {{1,.501f,1.007f,2.01f},{.65f,.30f,.26f,.12f},{330,810,1610},1.003f,.23f,.10f,.17f,.70f,.60f},
    {{1,2.001f,3.003f,5.002f},{.72f,.24f,.17f,.10f},{470,1120,2200},.501f,.10f,.025f,.08f,.65f,.80f},
    {{1,1.498f,2.01f,3.98f},{.66f,.28f,.20f,.12f},{380,990,2450},1.498f,.42f,.23f,.28f,.80f,.75f},
    {{1,2.37f,3.91f,5.43f},{.64f,.30f,.18f,.12f},{280,740,1690},2.37f,.65f,.17f,.42f,.78f,.70f},
    {{1,.501f,2.002f,3.006f},{.66f,.35f,.25f,.15f},{470,900,2300},1.007f,.34f,.18f,.20f,.76f,.65f},
    {{1,1.414f,2.76f,4.83f},{.72f,.28f,.17f,.14f},{210,650,1530},2.71f,1.12f,.20f,.63f,.85f,.65f},
    {{1,1.997f,3.17f,6.31f},{.69f,.27f,.20f,.12f},{310,830,2100},3.37f,.86f,.09f,.50f,.82f,.90f}
};
static struct {
    uint32_t rng,half;
    int scene;
    float ph[6],walk[4],sway,gain,hz,feedback,dc[2],prev[2],last[2],drift,grit;
    dark_texture_program_t program;
    float z[3][2];
} dt;
static float dt_random(void) {
    uint32_t x=dt.rng;x^=x<<13;x^=x>>17;x^=x<<5;dt.rng=x;
    return (float)(x>>8)*(1.0f/8388608.0f)-1.0f;
}
static void dark_texture_reset(void) {
    memset(&dt,0,sizeof dt);dt.rng=0x83A7B19Du;dt.hz=65.4064f;dt.program=DT_PROGRAM[0];
    dt.ph[1]=.31f;dt.ph[2]=.57f;dt.ph[3]=.81f;dt.ph[4]=.13f;dt.ph[5]=.65f;
}
static void dark_texture_scene(int scene) { dt.scene=(unsigned)scene<8u?scene:0; }
static float dt_soft(float x) {
    x=fm_clampf(x,-1.4f,1.4f);
    return x*(1.0f-0.12f*x*x);
}
static void dark_texture_process(float *left,float *right,uint32_t n,float hz,float level,int drift,int grit)
{
    const dark_texture_program_t *target=&DT_PROGRAM[dt.scene];
    dark_texture_program_t *p=&dt.program;
    float elapsed=(float)n*(1.0f/44100.0f),m=fm_minf(elapsed/.75f,1.0f);
    for(int k=0;k<4;k++) {
        p->ratio[k]+=(target->ratio[k]-p->ratio[k])*m;
        p->weight[k]+=(target->weight[k]-p->weight[k])*m;
    }
    for(int k=0;k<3;k++)p->formant[k]+=(target->formant[k]-p->formant[k])*m;
#define DT_GLIDE(field) p->field+=(target->field-p->field)*m
    DT_GLIDE(fmratio);DT_GLIDE(fmdepth);DT_GLIDE(air);DT_GLIDE(ring);DT_GLIDE(body);DT_GLIDE(spread);
#undef DT_GLIDE
    m=fm_minf(elapsed/.18f,1.0f);
    dt.drift+=(fm_clampf((float)drift*.01f,0.0f,1.0f)-dt.drift)*m;
    dt.grit+=(fm_clampf((float)grit*.01f,0.0f,1.0f)-dt.grit)*m;
    float d=dt.drift,g=dt.grit,th=elapsed/(22.0f-17.0f*d),kick=0.33f*fm_sqrtf(th);
    float inc[6],amp[4],c[3][3],pan[4],shape;
    dt.hz+=(fm_clampf(hz,28.0f,220.0f)-dt.hz)*fm_minf(elapsed/1.8f,1.0f);
    dt.sway+=elapsed*(.008f+.021f*d);if(dt.sway>=1.0f)dt.sway-=1.0f;
    shape=.5f+.5f*DARK_SINE(dt.sway);
    for(int k=0;k<4;k++) {
        dt.walk[k]=fm_clampf(dt.walk[k]*(1.0f-th)+kick*(dt_random()+dt_random()),-1.0f,1.0f);
        float cents=(2.0f+13.0f*d)*dt.walk[k];
        inc[k]=dt.hz*p->ratio[k]*fm_exp2f(cents*(1.0f/1200.0f))*(1.0f/DT_RATE);
        amp[k]=p->weight[k]*(.78f+.22f*DARK_SINE(dt.sway+(float)k*.21f)+.18f*d*dt.walk[(k+1)&3]);
        pan[k]=((k&1)?.5f:-.5f)*p->spread+.1f*d*dt.walk[k];
    }
    inc[4]=dt.hz*(1.0f/DT_RATE);inc[5]=inc[4]*p->fmratio;
    for(int k=0;k<3;k++) {
        float f=p->formant[k]*(.84f+.32f*shape+.1f*d*dt.walk[k]);
        float w=FM_TWO_PI*f*(1.0f/DT_RATE),sn=fm_sinf(w),a=sn/(2.0f*(5.0f+12.0f*d)),inv=1.0f/(1.0f+a);
        c[k][0]=a*inv;c[k][1]=-2.0f*fm_cosf(w)*inv;c[k][2]=(1.0f-a)*inv;
    }
    float depth=p->fmdepth*(.65f+.45f*shape+.85f*g);
    float coupling=.08f+.40f*g;
    for(uint32_t j=0;j<n;j++) {
        if(!dt.half) {
            float l=0.0f,r=0.0f;
            for(int k=0;k<4;k++) {
                float x=amp[k]*DARK_SINE(dt.ph[k]);
                l+=x*(.5f-pan[k]*.5f);r+=x*(.5f+pan[k]*.5f);
            }
            float mod=DARK_SINE(dt.ph[5]+4.0f+coupling*dt.feedback);
            float fm=DARK_SINE(dt.ph[4]+4.0f+depth*mod);
            dt.feedback+=.35f*(fm-dt.feedback);
            float foundation=DARK_SINE(dt.ph[0]),strand=fm*(1.0f-p->ring)+fm*foundation*p->ring;
            float noise=dt_random()*p->air*(.4f+.6f*shape),excite=.18f*(l+r)+noise;
            for(int k=0;k<3;k++) {
                float y=c[k][0]*excite+dt.z[k][0];
                dt.z[k][0]=-c[k][1]*y+dt.z[k][1];dt.z[k][1]=-c[k][0]*excite-c[k][2]*y;
                if(k==1)r+=2.4f*y;else l+=1.6f*y;
            }
            l=.78f*l+.28f*strand;r=.78f*r+.28f*strand;
            dt.dc[0]+=.0015f*(l-dt.dc[0]);dt.dc[1]+=.0015f*(r-dt.dc[1]);
            dt.prev[0]=dt.last[0];dt.prev[1]=dt.last[1];
            dt.last[0]=dt_soft(l-dt.dc[0]);dt.last[1]=dt_soft(r-dt.dc[1]);
            for(int k=0;k<6;k++) { dt.ph[k]+=inc[k];if(dt.ph[k]>=1.0f)dt.ph[k]-=1.0f; }
        }
        dt.gain+=(level-dt.gain)*.00025f;
        float l=dt.half?.5f*(dt.prev[0]+dt.last[0]):dt.prev[0];
        float r=dt.half?.5f*(dt.prev[1]+dt.last[1]):dt.prev[1];
        left[j]=left[j]*(1.0f-.45f*p->body)+dt.gain*p->body*l;
        right[j]=right[j]*(1.0f-.45f*p->body)+dt.gain*p->body*r;
        dt.half^=1u;
    }
}
#endif
