/* SPDX-License-Identifier: GPL-3.0-only
 * Original FM1 Dark evolving texture layer. Design references and exact revisions:
 * docs/dark/SOUND-DESIGN.md and LIRA-STUDY.md. Frequency-proportional
 * rectified FM and linked LFO behavior studied from MikeMorenoDSP/LIRA-8;
 * original C implementation. Upstream BSD notice: licenses/LIRA-8-BSD.txt.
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
#include "dark_scenes.h"
static struct {
    uint32_t rng,half;
    int scene,engine;
#ifdef DARK_SAW
    unsigned voicing;
    float saw, pulse, width;
#endif
    float mix[EN_NTEXTURES],tension,target_tension,motion,detune,coupling;
    float ph[6],walk[4],sway,gain,hz,feedback,dc[2],prev[2],last[2],drift,grit;
    dark_texture_program_t program,target;
    float z[3][2],fm_phase[2],fm_bus[2],hyper[2];
} dt;
static float dt_random(void) {
    uint32_t x=dt.rng;x^=x<<13;x^=x>>17;x^=x<<5;dt.rng=x;
    return (float)(x>>8)*(1.0f/8388608.0f)-1.0f;
}
static void dark_texture_reset(void) {
    memset(&dt,0,sizeof dt);dt.rng=0x83A7B19Du;dt.hz=65.4064f;dt.program=dt.target=DARK_SCENES[0].texture;
    dt.mix[0]=1.0f;dt.tension=dt.target_tension=.5f;
    dt.ph[1]=.31f;dt.ph[2]=.57f;dt.ph[3]=.81f;dt.ph[4]=.13f;dt.ph[5]=.65f;
}
static void dark_texture_scene(int scene) { dt.scene=(unsigned)scene<EN_NPIECES?scene:0;dt.target=DARK_SCENES[dt.scene].texture; }
static void dark_texture_program(const dark_texture_program_t *p) { dt.target=*p; }
static void dark_texture_engine(int engine) { dt.engine=(unsigned)engine<EN_NTEXTURES?engine:0; }
#ifdef DARK_SAW
static void dark_texture_voicing(unsigned variant) { dt.voicing = variant; }
#endif
static void dark_texture_motion(float amount) {dt.motion=fm_clampf(amount,-1.0f,1.0f);}
static inline void dark_texture_sculpt(float detune,float coupling) {
    dt.detune=detune;dt.coupling=coupling;
}
static void dark_texture_tension(int amount) { dt.target_tension=fm_clampf((float)amount*.01f,0.0f,1.0f); }
static float dt_soft(float x) {
    x=fm_clampf(x,-1.4f,1.4f);
    return x*(1.0f-0.12f*x*x);
}
static void dark_texture_process(float *left,float *right,uint32_t n,float hz,float level,int drift,int grit)
{
    const dark_texture_program_t *target=&dt.target;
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
    m=fm_minf(elapsed/.22f,1.0f);
    dt.tension+=(dt.target_tension-dt.tension)*m;
    for(int e=0;e<EN_NTEXTURES;e++)dt.mix[e]+=((e==dt.engine?1.0f:0.0f)-dt.mix[e])*m;
    float tension=fm_clampf(2.0f*dt.tension-1.0f+.8f*dt.motion,-1.0f,1.0f);
    float pivot=.5f+.34f*fm_clampf(dt.tension+.3f*dt.motion,0.0f,1.0f),warp0=.5f/pivot,warp1=.5f/(1.0f-pivot);
    m=fm_minf(elapsed/.18f,1.0f);
    dt.drift+=(fm_clampf((float)drift*.01f,0.0f,1.0f)-dt.drift)*m;
    dt.grit+=(fm_clampf((float)grit*.01f,0.0f,1.0f)-dt.grit)*m;
    float d=dt.drift,g=dt.grit,th=elapsed/(22.0f-21.0f*d),kick=.60f*d*fm_sqrtf(th);
    float inc[6],amp[4],c[3][3],pan[4],shape;
    dt.hz+=(fm_clampf(hz,28.0f,220.0f)-dt.hz)*fm_minf(elapsed/1.8f,1.0f);
    dt.sway+=elapsed*(.005f+.35f*d*d);if(dt.sway>=1.0f)dt.sway-=1.0f;
    shape=.5f+.5f*d*DARK_SINE(dt.sway);
#ifdef DARK_SAW
    const dark_voicing_t *voice = &DARK_VOICINGS[dt.voicing & 7u];
    const dark_treatment_t *treatment = &DARK_TREATMENTS[dt.voicing >> 3];
    dt.saw += ((voice->wave == DV_SAW ? voice->weight : 0.0f) - dt.saw) * m;
    dt.pulse += ((voice->wave == DV_PULSE ? voice->weight : 0.0f) - dt.pulse) * m;
    dt.width += (voice->width + treatment->width - dt.width) * m;
#endif
    float old_power=0.0f,new_power=0.0f;
    for(int k=0;k<4;k++) {
        dt.walk[k]=fm_clampf(dt.walk[k]*(1.0f-th)+kick*(dt_random()+dt_random()),-1.0f,1.0f);
        float cents=(k?35.0f*d:0.0f)*dt.walk[k];
#ifdef DARK_SAW
        if (k) cents += (float)(k - 2) * 4.5f * voice->beat * treatment->beat;
#endif
        if (k) cents += (float)(k * 2 - 3) * 8.0f * dt.detune;
        float ratio=p->ratio[k];
        if(tension<0.0f) {
            float harmonic=(float)(int)(ratio*2.0f+.5f)*.5f;
            ratio+=(fm_maxf(harmonic,.5f)-ratio)*(-tension)*.85f;
        } else ratio*=1.0f+tension*(float)k*.03f;
        inc[k]=dt.hz*ratio*fm_exp2f(cents*(1.0f/1200.0f))*(1.0f/DT_RATE);
        amp[k]=p->weight[k]*(.78f+.22f*d*DARK_SINE(dt.sway+(float)k*.21f)+.55f*d*dt.walk[(k+1)&3]);
        old_power+=amp[k]*amp[k];
        amp[k]*=fm_exp2f(tension*(float)k*.35f);new_power+=amp[k]*amp[k];
        pan[k]=((k&1)?.5f:-.5f)*p->spread+.1f*d*dt.walk[k];
    }
    float spectral_gain=fm_sqrtf(old_power/(new_power+1e-12f));
    for(int k=0;k<4;k++)amp[k]*=spectral_gain;
    inc[4]=dt.hz*(1.0f/DT_RATE);inc[5]=inc[4]*p->fmratio;
    for(int k=0;k<3;k++) {
        float f=p->formant[k]*(.84f+.32f*shape+.1f*d*dt.walk[k])*(1.0f+tension*.09f*(float)(k-1));
        float w=FM_TWO_PI*f*(1.0f/DT_RATE),sn=fm_sinf(w),a=sn/(2.0f*(5.0f+12.0f*d)),inv=1.0f/(1.0f+a);
        c[k][0]=a*inv;c[k][1]=-2.0f*fm_cosf(w)*inv;c[k][2]=(1.0f-a)*inv;
    }
    float depth=p->fmdepth*(.65f+.45f*shape+.85f*g)*fm_clampf(1.0f+1.4f*dt.motion,.05f,2.4f);
    float coupling=.08f+.40f*g+.30f*dt.coupling;
    depth += .22f*dt.coupling;
    for(uint32_t j=0;j<n;j++) {
        if(!dt.half) {
            float l=0.0f,r=0.0f,foundation=0.0f;
            for(int k=0;k<4;k++) {
                float wave=DARK_SINE(dt.ph[k]);if(!k)foundation=wave;
#ifdef DARK_SAW
                if (k < 2) {
                    if (dt.saw > .001f) wave += dt.saw * (DARK_SAW(dt.ph[k], inc[k]) - wave);
                    if (dt.pulse > .001f) {
                        const float width = fm_clampf(dt.width + .045f * (2.0f * shape - 1.0f), .12f, .50f);
                        wave += dt.pulse * (.74f * DARK_PULSE(dt.ph[k], inc[k], width) - wave);
                    }
                }
#endif
                float x=amp[k]*wave;
                l+=x*(.5f-pan[k]*.5f);r+=x*(.5f+pan[k]*.5f);
            }
            float strand=0.0f;
            if(dt.mix[0]>.0001f) {
                float mod=DARK_SINE(dt.ph[5]+4.0f+coupling*dt.feedback);
                float fm=DARK_SINE(dt.ph[4]+4.0f+depth*mod);
                dt.feedback+=.35f*(fm-dt.feedback);
                strand=fm*(1.0f-p->ring)+fm*foundation*p->ring;
            }
            float noise=dt_random()*p->air*(.4f+.6f*shape),excite=.18f*(l+r)+noise;
            float breath_l=0.0f,breath_r=0.0f;
            for(int k=0;k<3;k++) {
                float y=c[k][0]*excite+dt.z[k][0];
                dt.z[k][0]=-c[k][1]*y+dt.z[k][1];dt.z[k][1]=-c[k][0]*excite-c[k][2]*y;
                if(k==1)breath_r+=2.4f*y;else breath_l+=1.6f*y;
            }
            float phase_a=0.0f,phase_b=0.0f;
            if(dt.mix[4]>.0001f || dt.engine==4) {
                float pa=dt.ph[4],pb=dt.ph[5];
                pa=pa<pivot?pa*warp0:.5f+(pa-pivot)*warp1;
                pb=pb<pivot?pb*warp0:.5f+(pb-pivot)*warp1;
                phase_a=DARK_SINE(pa);phase_b=DARK_SINE(pb);
            }
            float hl=.78f*(l+breath_l)+.28f*strand,hr=.78f*(r+breath_r)+.28f*strand;
            float spectral_l=l+.06f*foundation+.1f*breath_l,spectral_r=r+.06f*foundation+.1f*breath_r;
            float hollow_l=.38f*l+2.3f*breath_l+.20f*foundation+.14f*noise;
            float hollow_r=.38f*r+2.3f*breath_r+.20f*foundation-.14f*noise;
            float network_l=strand,network_r=strand;
            if(dt.mix[3]>.0001f || dt.engine==3) {
                /* LIRA-8-inspired behavior: frequency-proportional, rectified FM between
                 * a pair and a linked bipolar LFO. Original implementation, not a patch port. */
                float square_a=dt.hyper[0]<.5f?1.0f:-1.0f,square_b=dt.hyper[1]<.5f?1.0f:-1.0f;
                float linked=.5f*(square_a+square_b),product=square_a*square_b;
                float hyper=linked+(product-linked)*dt.tension;
                float u=fm_clampf(.20f+.65f*dt.tension+.15f*g+.08f*d*hyper+.18f*dt.motion,0.0f,1.0f);
                float u2=u*u,fm_depth=2.0f*u2*u2;
                float a=1.0f-4.0f*fm_fabsf(dt.fm_phase[0]-.5f);
                float b=1.0f-4.0f*fm_fabsf(dt.fm_phase[1]-.5f);
                float a_soft=dt_soft(4.0f*a),b_soft=dt_soft(4.0f*b);
                a+=(a_soft-a)*(.25f+.55f*g);b+=(b_soft-b)*(.25f+.55f*g);
                float da=fm_minf(fm_fabsf(inc[4]*(1.0f+fm_depth*dt.fm_bus[1])),.35f);
                float db=fm_minf(fm_fabsf(inc[5]*(1.0f+fm_depth*dt.fm_bus[0])),.35f);
                dt.fm_bus[0]=a;dt.fm_bus[1]=b;
                dt.fm_phase[0]+=da;dt.fm_phase[1]+=db;
                if(dt.fm_phase[0]>=1.0f)dt.fm_phase[0]-=1.0f;
                if(dt.fm_phase[1]>=1.0f)dt.fm_phase[1]-=1.0f;
                dt.hyper[0]+=(.07f+.53f*d)/DT_RATE;
                dt.hyper[1]+=(.13f+.71f*d)*(1.0f+.5f*dt.tension*square_a)/DT_RATE;
                if(dt.hyper[0]>=1.0f)dt.hyper[0]-=1.0f;
                if(dt.hyper[1]>=1.0f)dt.hyper[1]-=1.0f;
                network_l=.65f*a+.35f*b;network_r=.65f*b-.35f*a;
            }
            float feedback_l=.20f*l+.58f*network_l+.5f*breath_l;
            float feedback_r=.20f*r+.58f*network_r+.5f*breath_r;
            float phase_l=.18f*l+.44f*phase_a+.26f*phase_b,phase_r=.18f*r+.44f*phase_a-.26f*phase_b;
            l=dt.mix[0]*hl+dt.mix[1]*spectral_l+dt.mix[2]*hollow_l+dt.mix[3]*feedback_l+dt.mix[4]*phase_l;
            r=dt.mix[0]*hr+dt.mix[1]*spectral_r+dt.mix[2]*hollow_r+dt.mix[3]*feedback_r+dt.mix[4]*phase_r;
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
