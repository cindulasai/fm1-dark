/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#define EN_SR 44100
#include "dark_drive.h"
typedef struct { double rms,dc,thd,peak; } result_t;
static result_t render(float amplitude,float amount) {
    dark_drive_t state={0};
    double sum=0,power=0,re[10]={0},im[10]={0},peak=0;
    const int total=EN_SR*5,start=EN_SR*3;
    for(int i=0;i<total;) {
        int n=total-i<256?total-i:256;
        dark_drive_set(&state,amount,(uint32_t)n);
        for(int j=0;j<n;j++,i++) {
            double phase=6.283185307179586*(double)(i%441)/441.0;
            float l=amplitude*(float)sin(phase),r=l;
            dark_drive_tick(&state,&l,&r);
            assert(isfinite(l)&&isfinite(r));
            if(i>=start) {
                sum+=l;power+=(double)l*l;if(fabs(l)>peak)peak=fabs(l);
                for(int k=1;k<10;k++) { re[k]+=l*cos(k*phase);im[k]+=l*sin(k*phase); }
            }
        }
    }
    double harmonic=0;for(int k=2;k<10;k++)harmonic+=re[k]*re[k]+im[k]*im[k];
    result_t out={sqrt(power/(total-start)),sum/(total-start),sqrt(harmonic/(re[1]*re[1]+im[1]*im[1])),peak};
    return out;
}
static void transition(void) {
    dark_drive_t state={0};float peak=0;
    for(int i=0;i<EN_SR*3;) {
        int n=256;
        float amount=i<EN_SR?0.0f:i<EN_SR*2?1.0f:0.0f;
        dark_drive_set(&state,amount,(uint32_t)n);
        for(int j=0;j<n;j++,i++) {
            float l=.005f*(float)sin(6.283185307179586*(double)(i%441)/441.0),r=l;
            dark_drive_tick(&state,&l,&r);
            assert(isfinite(l)&&isfinite(r));
            if(fabsf(l)>peak)peak=fabsf(l);
        }
    }
    printf("0→100→0 Grit quiet-input transition peak %.6f\n",peak);fflush(stdout);
    assert(peak<.02f);
}
static void silence_and_dc(void) {
    dark_drive_t state={0};
    dark_drive_set(&state,1.0f,0);
    for(int b=0;b<600;b++) {
        dark_drive_set(&state,1.0f,256);
        for(int j=0;j<256;j++) {
            float l=0,r=0;dark_drive_tick(&state,&l,&r);
            assert(l==0 && r==0);
        }
    }
    for(int b=0;b<600;b++) {
        dark_drive_set(&state,1.0f,256);
        for(int j=0;j<256;j++) {
            float l=.1f,r=-.05f;dark_drive_tick(&state,&l,&r);
            assert(isfinite(l)&&isfinite(r));
            if(b>550)assert(fabsf(l)<.00002f && fabsf(r)<.00002f);
        }
    }
}
static void settled_gain(void) {
    const float amounts[]={0,.12f,.4f,1};
    for(unsigned a=0;a<4;a++) {
        dark_drive_t state={0};
        for(int b=0;b<10;b++) {
            dark_drive_set(&state,amounts[a],256);
            for(int j=0;j<256;j++){float l=.005f,r=.005f;dark_drive_tick(&state,&l,&r);}
        }
        dark_drive_set(&state,amounts[a],256);
        assert(state.dg==0 && state.gain==1.0f+255.0f*amounts[a]*amounts[a]);
    }
}
int main(void) {
    settled_gain();
    silence_and_dc();transition();
    const float amplitude[]={.001f,.005f,.02f,.1f,.5f};
    for(unsigned i=0;i<sizeof amplitude/sizeof *amplitude;i++) {
        result_t clean=render(amplitude[i],0),grit=render(amplitude[i],1);
        double input_rms=amplitude[i]/sqrt(2.0);
        printf("amp %.3g clean THD %.5f grit THD %.5f RMS/input %.3f DC %.6f\n",amplitude[i],clean.thd,grit.thd,grit.rms/input_rms,grit.dc);
        fflush(stdout);
        assert(clean.thd<.0001);
        assert(fabs(clean.rms/input_rms-1)<.001);
        assert(grit.rms/input_rms>.75 && grit.rms/input_rms<1.2);
        assert(fabs(grit.dc)<amplitude[i]*.02);
        assert(grit.peak<1.5);
        if(amplitude[i]>=.005f) assert(grit.thd>.05);
    }
    puts("dark drive: quiet-signal harmonics, matched RMS, bounded peak and DC passed");
}
