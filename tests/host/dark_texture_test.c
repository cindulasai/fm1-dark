/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#define DARK_SINE(t) fm_sinf((t)*FM_TWO_PI)
#include "dark_texture.h"
static float l[256],r[256];
static uint32_t render(int scene,int drift,int grit,int seconds) {
    dark_texture_reset();dark_texture_scene(scene);uint32_t hash=2166136261u;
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
    uint32_t hash[8];
    for(int i=0;i<8;i++) { hash[i]=render(i,50,40,20);assert(hash[i]==render(i,50,40,20));
        assert(render(i,0,40,8)!=render(i,100,40,8));
        assert(render(i,50,0,8)!=render(i,50,100,8));
        for(int j=0;j<i;j++)assert(hash[j]!=hash[i]);
        printf("texture %d: deterministic, distinct, bounded, low DC, responsive\n",i);
    }
}
