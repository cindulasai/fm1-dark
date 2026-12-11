/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include "amb.h"
static unsigned sequence_notes;
void en_midi_out(uint32_t s,uint32_t a,uint32_t b){(void)a;if(s==0x91&&b)sequence_notes++;}
typedef struct {double early,held,tail;uint32_t hash;} result_t;
static result_t run(int parameter,int value,int target,int lead_only) {
    en_init();int16_t p[P_NPARAMS];uint16_t pool;en_piece(0,p,&pool);en_scene_patch(0);
    p[P_DDIST]=0;p[P_DGRIT]=0;p[P_DDRIFT]=0;p[P_DACT]=0;
    if(lead_only) {p[P_CHORD]=p[P_SEQ]=p[P_SEQ2]=p[P_CRACKLE]=0;p[P_LEAD]=90;}
    p[parameter]=(int16_t)value;p[P_DLFO_DEST]=(int16_t)target;p[P_DLFO_RATE]=75;
    for(int i=0;i<P_NPARAMS;i++)en_set(i,p[i]);en_pool(pool);en_regrow();en_play(1);
    result_t r={0,0,0,2166136261u};int32_t b[512];
    for(int block=0;block<14*44100/256;block++) {
        if(block==44100/256)en_lead_key(0,1);
        if(block==9*44100/256) {
            /* Stop the phrase clock when measuring the envelope tail alone;
             * an invited answer would otherwise mask the release measurement. */
            if(lead_only)en_play(0);
            en_lead_key(0,0);
        }
        en_render(b,256,128);   /* (0.15.1: MASTER -24 dB, so the scene level and limiter leave the envelope's shape alone) */
        for(int j=0;j<512;j++) {
            assert(abs(b[j])<=8300000);double x=(double)b[j]/8388608.0;
            if(block>=44100/256&&block<2*44100/256)r.early+=x*x;
            if(block>=7*44100/256&&block<9*44100/256)r.held+=x*x;
            if(block>=11*44100/256)r.tail+=x*x;
            r.hash=(r.hash^(uint32_t)b[j])*16777619u;
        }
    }
    return r;
}
static result_t render(int p,int v,int target,int lead_only) {
    int f[2],status;assert(!pipe(f));pid_t id=fork();assert(id>=0);result_t result;
    if(!id) {close(f[0]);result=run(p,v,target,lead_only);assert(write(f[1],&result,sizeof result)==sizeof result);close(f[1]);_exit(0);}
    close(f[1]);assert(read(f[0],&result,sizeof result)==sizeof result);close(f[0]);assert(waitpid(id,&status,0)==id&&WIFEXITED(status)&&!WEXITSTATUS(status));return result;
}
int main(void) {
    pid_t chance_child=fork();assert(chance_child>=0);
    if(!chance_child) {
    en_init();int16_t pattern[P_NPARAMS];uint16_t pattern_pool;en_piece(0,pattern,&pattern_pool);en_scene_patch(0);
    pattern[P_DACT]=100;pattern[P_SCH0]=0;pattern[P_SEQ2]=0;
    for(int k=0;k<P_NPARAMS;k++)en_set(k,pattern[k]);en_pool(pattern_pool);en_regrow();en_play(1);
    int32_t quiet[512];sequence_notes=0;
    for(int k=0;k<20*44100/256;k++)en_render(quiet,256,2048);
    assert(sequence_notes==0);
    _exit(0);
    }
    int chance_status;assert(waitpid(chance_child,&chance_status,0)==chance_child&&WIFEXITED(chance_status)&&!WEXITSTATUS(chance_status));
    result_t base=render(P_DENV_A,0,0,1),slow=render(P_DENV_A,100,0,1);
    assert(base.hash==render(P_DENV_A,0,0,1).hash);assert(slow.early<base.early*.5);
    result_t sustain=render(P_DENV_S,20,0,1);assert(sustain.held<base.held*.1);
    result_t release=render(P_DENV_R,100,0,1);assert(release.tail>base.tail*10);
    for(int target=0;target<4;target++) {
        result_t off=render(P_DLFO_DEPTH,0,target,0),on=render(P_DLFO_DEPTH,100,target,0);
        assert(off.hash!=on.hash);printf("LFO target%d changes real mixed audio\n",target);
    }
    printf("Envelope early-power ratio %.4f, sustain ratio %.4f, long-release tail ratio %.2f\n",slow.early/base.early,sustain.held/base.held,release.tail/base.tail);
}
