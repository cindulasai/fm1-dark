/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "amb.h"
static int note_order[256];
static unsigned notes,bad;static uint16_t scale;static int root,lowest=127,highest;
void en_midi_out(uint32_t st,uint32_t n,uint32_t vel) {
    if(st==0x92 && vel) {
        if(notes<256)note_order[notes]=(int)n;notes++;if(!(scale&(1u<<((n+120u-(unsigned)root)%12u))))bad++;
        if((int)n<lowest)lowest=(int)n;if((int)n>highest)highest=(int)n;
    }
}
static void render(int ms) { int32_t b[512];for(int i=0;i<ms*44100/1000;i+=256)en_render(b,256,2048); }
int main(void) {
    assert(P_DGLIDE_MODE==149); /* Appended controls retain all137 existing parameter identities. */
    int16_t p[P_NPARAMS];en_init();en_piece(0,p,&scale);en_scene_patch(0);root=p[P_ROOT];
    for(int k=0;k<P_NPARAMS;k++)en_set(k,p[k]);en_pool(scale);
    en_set(P_DACT,0);en_set(145,1);en_set(146,2);en_set(147,2);en_set(148,50);
    en_regrow();en_play(1);render(100);notes=bad=0;lowest=127;highest=0;
    en_lead_key(0,1);render(8000);
    assert(notes>=20 && highest-lowest>=12 && !bad);
    unsigned before=notes;en_lead_key(0,0);render(20000);assert(notes>before && !bad);
    en_play(0);render(1000);before=notes;render(3000);assert(notes==before);
    for(int style=1;style<=4;style++) {
        en_init();en_piece(0,p,&scale);en_scene_patch(0);root=p[P_ROOT];
        for(int k=0;k<P_NPARAMS;k++)en_set(k,p[k]);en_pool(scale);
        en_set(P_DACT,0);en_set(P_DARP_STYLE,style);en_set(P_DARP_DIV,2);en_set(P_DARP_OCT,2);
        en_regrow();en_play(1);render(100);notes=bad=0;lowest=127;highest=0;
        en_lead_key(0,1);render(12000);assert(notes>=32&&!bad&&highest-lowest>=12);
        if(style==1)assert(note_order[2]>note_order[1]);
        if(style==2)assert(note_order[2]<note_order[1]);
        if(style==3) {
            unsigned rises=0,falls=0;for(unsigned k=2;k<notes&&k<256;k++) {
                rises+=note_order[k]>note_order[k-1];falls+=note_order[k]<note_order[k-1];
            }
            assert(rises>3&&falls>3);
        }
        en_set(P_DARP_STYLE,0);render(100);before=notes;render(3000);assert(notes==before);
        en_set(P_DARP_STYLE,style);render(3000);assert(notes>before);
        en_play(0);render(100);before=notes;render(3000);assert(notes==before);
        en_lead_key(0,0);render(100);
    }
    en_init();en_piece(0,p,&scale);en_scene_patch(0);root=p[P_ROOT];
    for(int k=0;k<P_NPARAMS;k++)en_set(k,p[k]);en_pool(scale);
    en_set(P_DACT,0);en_set(P_DARP_STYLE,1);en_set(P_DARP_DIV,2);en_regrow();en_play(1);
    en_lead_midi(60,1);render(4000);en_lead_midi(-1,0);render(20000);before=notes;en_play(0);render(3000);assert(notes==before);
    puts("Four arp styles/order, scale, octaves, disable/re-enable, release answer, held-key Stop and MIDI all-notes-off passed");
}
