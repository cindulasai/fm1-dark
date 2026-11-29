/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#ifndef DARK_ENGINE_SOURCE
#define DARK_ENGINE_SOURCE "../../firmware/src/dsp/amb.c"
#endif
#include DARK_ENGINE_SOURCE
void en_midi_out(uint32_t s,uint32_t a,uint32_t b){(void)s;(void)a;(void)b;}
static void capture(int depth,int32_t *result) {
    int f[2],status;assert(!pipe(f));pid_t child=fork();assert(child>=0);
    if(!child) {
        close(f[0]);en_init();int16_t p[P_NPARAMS];uint16_t pool;en_piece(0,p,&pool);en_scene_patch(0);
        p[P_DACT]=p[P_DDIST]=p[P_DGRIT]=p[P_DDRIFT]=p[P_CRACKLE]=p[P_CHORD]=p[P_SEQ]=p[P_SEQ2]=0;
        p[P_LEAD]=90;p[P_DLFO_DEST]=2;
        for(int i=0;i<P_NPARAMS;i++)en_set(i,p[i]);en_pool(pool);en_play(1);en_lead_key(0,1);
        int32_t audio[512];for(int i=0;i<2*44100/256;i++)en_render(audio,256,2048);
        en_set(P_DLFO_DEPTH,depth);en_render(result,32,2048);
        assert(write(f[1],result,64*sizeof *result)==64*sizeof *result);close(f[1]);_exit(0);
    }
    close(f[1]);assert(read(f[0],result,64*sizeof *result)==64*sizeof *result);close(f[0]);assert(waitpid(child,&status,0)==child&&WIFEXITED(status)&&!WEXITSTATUS(status));
}
int main(void) {
    int32_t base[64],moved[64];capture(0,base);capture(100,moved);double power=0,difference=0;
    for(int i=0;i<64;i++) {double x=base[i],d=(double)moved[i]-x;power+=x*x;difference+=d*d;}
    assert(power>1e6);double ratio=sqrt(difference/power);printf("First32 frames after depth0→100: relative audio difference %.6f\n",ratio);fflush(stdout);
    assert(ratio<.03);
}
