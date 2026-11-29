/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#define DARK_SINE(t) fm_sinf((t)*FM_TWO_PI)
#include "amb.h"
#include "dark_texture.h"
static float l[256],r[256];
static int test_tension=50,test_engine;
static uint32_t render(int scene,int drift,int grit,int seconds) {
    dark_texture_reset();dark_texture_scene(scene);
    dark_texture_program(&DARK_SCENES[scene].texture);dark_texture_motion(0.0f);dark_texture_tension(test_tension);dark_texture_engine(test_engine);uint32_t hash=2166136261u;
    double sum=0,power=0;unsigned samples=0;
    for(int b=0;b<seconds*44100/256;b++) {
        memset(l,0,sizeof l);memset(r,0,sizeof r);
        dark_texture_process(l,r,256,65.4064f,0.3f,drift,grit);
        for(int k=0;k<256;k++) {
            assert(isfinite(l[k]) && isfinite(r[k]));assert(fabsf(l[k])<1.0f && fabsf(r[k])<1.0f);
            sum+=l[k]+r[k];power+=(double)l[k]*l[k]+(double)r[k]*r[k];samples+=2;
            hash=(hash^(uint32_t)(int32_t)(l[k]*1000000.0f))*16777619u;
        }
    }
    assert(power/samples>1e-6);assert(fabs(sum/samples)<0.005);
    return hash;
}
int main(void) {
    uint32_t hash[EN_SOLAR_FIRST];
    for(int i=0;i<EN_SOLAR_FIRST;i++) { hash[i]=render(i,50,40,20);assert(hash[i]==render(i,50,40,20));
        assert(render(i,0,40,8)!=render(i,100,40,8));
        assert(render(i,50,0,8)!=render(i,50,100,8));
        for(int j=0;j<i;j++)assert(hash[j]!=hash[i]);
        uint32_t engines[EN_NTEXTURES];
        test_tension=0;uint32_t calm=render(i,50,40,8);
        test_tension=100;assert(calm!=render(i,50,40,8));test_tension=50;
        for(int e=0;e<EN_NTEXTURES;e++) {
            test_engine=e;engines[e]=render(i,50,40,8);
            assert(engines[e]==render(i,50,40,8));
            for(int previous=0;previous<e;previous++)assert(engines[e]!=engines[previous]);
        }
        test_engine=0;
        printf("texture %d: deterministic, distinct, bounded, low DC, responsive\n",i);
    }
}
