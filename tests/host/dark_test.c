/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "amb.h"
static unsigned lead_notes, bad_notes;
static uint16_t scale;
static int root;
void en_midi_out(uint32_t st, uint32_t n, uint32_t vel) {
    if (st == 0x92 && vel) {
        lead_notes++;
        if (!(scale & (1u << ((n + 120u - (unsigned)root) % 12u)))) bad_notes++;
    }
}
static int param(const char *name) {
    for (int p=0;p<P_NPARAMS;p++) if (!strcmp(en_param_info(p)->name,name)) return p;
    return -1;
}
static int32_t audio[512];
static double render(int seconds) {
    double power=0;
    for(int b=0;b<seconds*44100/256;b++) {
        en_render(audio,256,2048);
        for(int j=0;j<512;j++) { assert(abs(audio[j]) <= 8300000); power+=(double)audio[j]*audio[j]; }
    }
    return power;
}
int main(void) {
    assert(!strcmp(en_piece_name(0),"Glass Orbit"));
    const char *names[]={"Activity","Grit","Distance","Drift"};
    int ids[4];
    for(int k=0;k<4;k++) { ids[k]=param(names[k]); assert(ids[k]>=0); }
    for(int s=0;s<8;s++) {
        int16_t pp[P_NPARAMS]; uint16_t pool;
        en_init(); en_piece(s,pp,&pool); scale=pool; root=pp[P_ROOT]; lead_notes=bad_notes=0;
        for(int p=0;p<P_NPARAMS;p++) { assert(pp[p]>=en_param_info(p)->lo && pp[p]<=en_param_info(p)->hi); en_set(p,pp[p]); }
        en_pool(pool); en_regrow(); en_play(1);
        assert(render(12)>1e10);
        en_lead_key(0,1); render(1); en_lead_key(0,0);
        unsigned before=lead_notes; render(20); assert(lead_notes>before); assert(!bad_notes);
        for(int k=0;k<4;k++) { en_set(ids[k],100); assert(render(2)>1e10); en_set(ids[k],0); render(1); }
        en_play(0); render(4);
        printf("scene %d %s: bounded audio, reply, scale and control extremes passed\n",s,en_piece_name(s));
    }
    puts("FM1 Dark host checks passed");
}
