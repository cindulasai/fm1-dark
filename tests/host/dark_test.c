/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include "amb.h"
static unsigned lead_notes, bad_notes, answers;
static uint16_t scale;
static int root;
void en_midi_out(uint32_t st, uint32_t n, uint32_t vel) {
    if (st == 0x92 && vel) {
        lead_notes++;
        if(en_lead_role==LR_ANSWER) answers++;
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
static uint32_t fingerprint_render(int scene,int control,int value) {
    int16_t pp[P_NPARAMS];uint16_t pool;uint32_t h=2166136261u;
    en_init();en_scene_patch(scene);en_piece(scene,pp,&pool);
    scale=pool;root=pp[P_ROOT];
    for(int p=0;p<P_NPARAMS;p++) en_set(p,pp[p]);
    en_pool(pool);en_set(control,value);en_regrow();en_play(1);
    for(int b=0;b<12*44100/256;b++) {
        en_render(audio,256,2048);
        for(int j=0;j<512;j++) h=(h^(uint32_t)audio[j])*16777619u;
    }
    return h;
}
/* Each comparison starts with the identical process state. AISLING en_init is a boot
 * initializer, not a complete reset of every static oscillator/filter history. */
static uint32_t fingerprint(int scene,int control,int value) {
    int fd[2],status; uint32_t hash=0;assert(pipe(fd)==0);
    pid_t child=fork();assert(child>=0);
    if(child==0) {
        close(fd[0]);hash=fingerprint_render(scene,control,value);
        assert(write(fd[1],&hash,sizeof hash)==sizeof hash);close(fd[1]);_exit(0);
    }
    close(fd[1]);assert(read(fd[0],&hash,sizeof hash)==sizeof hash);close(fd[0]);
    assert(waitpid(child,&status,0)==child && WIFEXITED(status) && WEXITSTATUS(status)==0);
    return hash;
}
int main(void) {
    assert(!strcmp(en_piece_name(0),"Glass Orbit"));
    assert(!strcmp(en_piece_name(7),"Star Foundry"));
    const char *names[]={"Activity","Grit","Distance","Drift"};
    int ids[4];
    for(int k=0;k<4;k++) { ids[k]=param(names[k]); assert(ids[k]>=0); }
    for(int s=0;s<EN_NPIECES;s++) {
        int16_t pp[P_NPARAMS]; uint16_t pool;
        en_init(); en_scene_patch(s); en_piece(s,pp,&pool); scale=pool; root=pp[P_ROOT]; lead_notes=bad_notes=answers=0;
        for(int p=0;p<P_NPARAMS;p++) { assert(pp[p]>=en_param_info(p)->lo && pp[p]<=en_param_info(p)->hi); en_set(p,pp[p]); }
        en_pool(pool); en_regrow(); en_play(1);
        assert(render(12)>1e10);
        en_lead_key(0,1); render(1); en_lead_key(0,0);
        unsigned before=lead_notes, ans_before=answers; render(20); assert(lead_notes>before); assert(answers>ans_before); assert(!bad_notes);
        for(int k=0;k<4;k++) { en_set(ids[k],100); assert(render(2)>1e10); en_set(ids[k],0); render(1); }
        /* Activity zero leaves the drone, but a deliberate invitation still gets an answer. */
        en_set(P_DACT,0);en_lead_key(2,1);render(1);en_lead_key(2,0);
        unsigned quiet_answers=answers;render(20);assert(answers>quiet_answers);
        unsigned bar=en_bar_no;
        en_scene_begin(0); en_set(P_CHORD,10); en_scene_end(0); render(1);
        assert(en_playing && en_bar_no >= bar);
        render(3); assert(en_heard(P_CHORD)==10);
        en_scene_begin(1); en_scene_end(1); render(1); assert(en_playing);
        if (s < EN_SOLAR_FIRST) { assert(en_lead_air()); assert(en_section==EN_SEC_EMERGE); }
        en_play(0); render(4);
        printf("scene %d %s: bounded audio, reply, scale and control extremes passed\n",s,en_piece_name(s));
    }
    for(int scene=0;scene<EN_NPIECES;scene++) for(int k=0;k<4;k++) {
        uint32_t low=fingerprint(scene,ids[k],0);
        assert(low==fingerprint(scene,ids[k],0));
        assert(low!=fingerprint(scene,ids[k],100));
        en_set(ids[k],-10);en_render(audio,256,2048);assert(en_heard(ids[k])==0);
        en_set(ids[k],110);en_render(audio,256,2048);assert(en_heard(ids[k])==100);
    }
    printf("%d scene/control pairs change audio; parameter bounds clamp correctly\n",EN_NPIECES*4);
    puts("FM1 Dark host checks passed");
}
