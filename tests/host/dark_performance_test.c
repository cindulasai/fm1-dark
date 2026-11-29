/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#define EN_SR 44100
#include "dark_performance.h"
static void defaults(void) {
    dp_env_t env={0};float old=0;
    dp_env_set(&env,0,50,100,0,.0007f,.000075f);
    for(int i=0;i<EN_SR*3;i++) {
        int gate=i<EN_SR || i>EN_SR*2;
        old+=((gate?1.0f:0.0f)-old)*(gate?.0007f:.000075f);
        assert(dp_env_tick(&env,gate)==old);
    }
}
static void envelopes(void) {
    dp_env_t e={0};dp_env_set(&e,1,0,25,1,.001f,.0001f);
    for(int i=0;i<80;i++)dp_env_tick(&e,1);
    assert(e.level>.99f && e.stage==DP_ATTACK);
    for(int i=0;i<EN_SR;i++)dp_env_tick(&e,1);
    assert(fabsf(e.level-.25f)<.001f);
    float held=e.level;for(int i=0;i<100;i++)assert(dp_env_tick(&e,1)==held);
    dp_env_set(&e,1,0,80,1,.001f,.0001f);
    for(int i=0;i<EN_SR;i++)dp_env_tick(&e,1);
    assert(fabsf(e.level-.8f)<.001f);
    for(int i=0;i<EN_SR;i++)dp_env_tick(&e,0);
    assert(e.level<.00001f);
    dp_env_set(&e,100,100,50,100,.001f,.0001f);
    for(int i=0;i<EN_SR;i++)dp_env_tick(&e,1);
    assert(e.level>.4f && e.level<.5f);
    for(int i=0;i<EN_SR*12;i++)dp_env_tick(&e,1);
    assert(e.level>.7f && e.level<=1.0f);
    e.level=1.0f;
    for(int i=0;i<EN_SR*10;i++)dp_env_tick(&e,0);
    assert(e.level>.095f && e.level<.105f);
    float falling=e.level;dp_env_tick(&e,1);assert(e.level>falling);
}
static void lfos(void) {
    assert(fabsf(dp_lfo_hz(0)-.003f)<.000001f);
    assert(fabsf(dp_lfo_hz(100)-5.0f)<.00001f);
    assert(dp_lfo_hz(50)>dp_lfo_hz(25));
    float signatures[5]={0};
    for(int shape=0;shape<5;shape++) {
        dp_lfo_t a={0},b={0};dp_lfo_reset(&a,123);dp_lfo_reset(&b,123);
        float last=0;
        for(int block=0;block<800;block++) {
            dp_lfo_block(&a,147,100,100,shape);dp_lfo_block(&b,147,100,100,shape);
            for(int i=0;i<147;i++) {
                float x=dp_lfo_tick(&a);assert(x==dp_lfo_tick(&b));
                assert(isfinite(x)&&fabsf(x)<=1.00001f);
                assert(fabsf(x-last)<=2.0f/(.03f*EN_SR)+.000001f);last=x;
                signatures[shape]+=x*(float)((block*147+i)%113);
            }
        }
        for(int previous=0;previous<shape;previous++)assert(fabsf(signatures[shape]-signatures[previous])>1);
        assert(dp_lfo_tick(&a)==a.value);
    }
    dp_lfo_t lfo={0};dp_lfo_reset(&lfo,9);
    for(int block=0;block<100;block++) {
        dp_lfo_block(&lfo,256,25,0,4);
        for(int i=0;i<256;i++)assert(dp_lfo_tick(&lfo)==0);
    }
    lfo.phase=.25f;dp_lfo_block(&lfo,1,0,100,0);
    assert(dp_lfo_tick(&lfo)>0 && lfo.value<=1.0f/(.03f*EN_SR)+.000001f);
    uint32_t running_rng=lfo.rng;float running_phase=lfo.phase;
    for(int block=0;block<500;block++) {
        dp_lfo_block(&lfo,256,100,0,4);
        for(int i=0;i<256;i++)dp_lfo_tick(&lfo);
    }
    assert(lfo.value==0 && lfo.step==0);
    assert(lfo.phase!=running_phase && lfo.rng!=running_rng);
    dp_lfo_block(&lfo,256,100,0,4);assert(lfo.remaining==256 && lfo.value==0 && lfo.step==0);
    for(int i=0;i<256;i++)assert(dp_lfo_tick(&lfo)==0);
    float phase=lfo.phase,value=lfo.value;dp_lfo_block(&lfo,0,100,100,4);
    assert(lfo.phase==phase && lfo.value==value);
    float cycle[8820];dp_lfo_reset(&lfo,9);
    for(int block=0;block<180;block++) {
        dp_lfo_block(&lfo,147,100,100,0);
        for(int i=0;i<147;i++) {
            float x=dp_lfo_tick(&lfo);
            if(block>=60 && block<120)cycle[(block-60)*147+i]=x;
            if(block>=120)assert(fabsf(x-cycle[(block-120)*147+i])<.003f);
        }
    }
}
static uint32_t property_rng=0x5A3C9271u;
static uint32_t property_random(void) { property_rng=property_rng*1664525u+1013904223u;return property_rng; }
static void bounds_properties(void) {
    dp_env_t env={0};dp_lfo_t lfo={0};
    dp_lfo_reset(&lfo,9);lfo.value=.9f;lfo.phase=.25f-dp_lfo_hz(0)*4096.0f/EN_SR;
    dp_lfo_block(&lfo,4096,0,100,0);
    for(int i=0;i<4096;i++)assert(fabsf(dp_lfo_tick(&lfo))<=1.00001f);
    const uint32_t lengths[]={1,32,147,256,512,1024,4096};
    for(int block=0;block<12000;block++) {
        int a=(int)(property_random()%121)-10,d=(int)(property_random()%121)-10;
        int sustain=(int)(property_random()%121)-10,r=(int)(property_random()%121)-10;
        dp_env_set(&env,a,d,sustain,r,.0007f,.000075f);
        uint32_t n=lengths[property_random()%7];int gate=(int)(property_random()>>31);
        int rate=(int)(property_random()%121)-10,depth=(int)(property_random()%121)-10,shape=(int)(property_random()%5);
        dp_lfo_block(&lfo,n,rate,depth,shape);
        for(uint32_t i=0;i<n;i++) {
            float e=dp_env_tick(&env,gate),v=dp_lfo_tick(&lfo);
            assert(isfinite(e)&&e>=0 && e<=1.00001f);
            assert(isfinite(v)&&fabsf(v)<=1.00001f);
        }
    }
}
int main(void) { bounds_properties(); assert(sizeof(dp_env_t)<=96 && sizeof(dp_lfo_t)<=32);defaults();envelopes();lfos();printf("state bytes: envelope %zu, LFO %zu\n",sizeof(dp_env_t),sizeof(dp_lfo_t));puts("performance: exact defaults, ADSR timing/legato/release, bounded deterministic LFOs and slew passed"); }
