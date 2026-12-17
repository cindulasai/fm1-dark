/* SPDX-License-Identifier: GPL-3.0-only */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "amb.h"
static FILE *midi_log;
static unsigned frames;
void en_midi_out(uint32_t st,uint32_t a,uint32_t b) {
    if(midi_log && (st&0xf0)==0x90 && b) fprintf(midi_log,"%.3f,%u,%u,%u,%u\n",(double)frames/44100.,st&15,a,b,en_lead_role);
}
static void le(FILE *f,uint32_t n,int bytes) { while(bytes--) { fputc(n&255,f);n>>=8; } }
int main(int argc,char **argv) {
    if(argc<5 || argc>8) { fprintf(stderr,"usage: render_dark SCENE SECONDS WAV MIDI.csv [VARIANT [CONTROL VALUE]]\n");return 2; }
    int scene=atoi(argv[1]),seconds=atoi(argv[2]);
    if(scene<0||scene>=EN_NPIECES||seconds<1||seconds>14400) return 2;   /* (1.1: up to 4 h, the Journey's movements) */
    FILE *f=fopen(argv[3],"wb");midi_log=fopen(argv[4],"w");if(!f||!midi_log) return 1;
    fprintf(midi_log,"seconds,channel,note,velocity,lead_role\n");
    fwrite("RIFF",1,4,f);le(f,36+seconds*44100*4,4);fwrite("WAVEfmt ",1,8,f);le(f,16,4);le(f,1,2);le(f,2,2);
    le(f,44100,4);le(f,44100*4,4);le(f,4,2);le(f,16,2);fwrite("data",1,4,f);le(f,seconds*44100*4,4);
    int16_t pp[P_NPARAMS];uint16_t pool;int32_t b[512];
    int variant=argc>=6?atoi(argv[5]):0;
    en_init();
    /* (1.1) DARK_JOURNEY=0: the Journey held neutral (1.0's sound, for the calibrations and the tests that pin it);
     * DARK_JOURNEY_FIX=I: the curve held at I on every layer, DARK_JOURNEY_RAW: without the swell (journey_levels.py) */
    if(getenv("DARK_JOURNEY") && !atoi(getenv("DARK_JOURNEY"))) en_journey_hold(1);
    if(getenv("DARK_JOURNEY_FIX")) en_test_journey_fix((float)atof(getenv("DARK_JOURNEY_FIX")),getenv("DARK_JOURNEY_RAW")!=0);
    en_scene_patch_seed(scene,(uint32_t)variant);en_piece_variant(scene,(uint32_t)variant,pp,&pool);
    if(argc==8) { int control=atoi(argv[6]);if(control<P_DACT||control>P_DDRIFT)return 2;pp[control]=(int16_t)atoi(argv[7]); }
    for(int p=0;p<P_NPARAMS;p++) en_set(p,pp[p]);
    en_pool(pool);en_regrow();en_play(1);
    if(getenv("DARK_MUTE")) en_mute((uint32_t)atoi(getenv("DARK_MUTE")));   /* (survey: hear one layer alone) */
    while(frames<(unsigned)seconds*44100) {
        unsigned n=(unsigned)seconds*44100-frames;if(n>256)n=256;
        if(frames/256==45*44100/256) en_lead_key(4,1);
        if(frames/256==46*44100/256) en_lead_key(4,0);
        en_render(b,n,2048);
        for(unsigned j=0;j<n*2;j++) { assert(abs(b[j])<=8300000);le(f,(uint16_t)(int16_t)(b[j]>>8),2); }
        frames+=n;
    }
    fclose(f);fclose(midi_log);printf("%d %s: %d seconds rendered\n",scene,en_piece_name(scene),seconds);
    return 0;
}
