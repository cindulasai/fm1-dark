/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "../../firmware/src/dsp/amb.c"
void en_midi_out(uint32_t s,uint32_t a,uint32_t b){(void)s;(void)a;(void)b;}
static uint32_t bytes(uint32_t h,const void *p,size_t n) {
    const uint8_t *v=p;while(n--)h=(h^*v++)*16777619u;return h;
}
int main(int argc,char **argv) {
    (void)argv;
    en_init();
    assert(fabsf(sine(-1e-8f))<.0001f);
    assert(fabsf(sine(nextafterf(0.0f,-1.0f)))<.0001f);
    for(int i=-20000;i<=20000;i++) {
        float phase=(float)i*.001f;
        assert(fabsf(sine(phase)+sine(-phase))<.0001f);
        assert(fabsf(sine(phase))<=1.0001f);
    }
    if(argc>1) { puts("production signed sine boundaries pass");return 0; }
    /* More requests than the old two-slot handoff: ordered IDs survive intact. */
    en_scene_patch_seed(0,1);en_scene_patch_seed(13,2);en_scene_patch_seed(26,3);
    int32_t audio[512];
    q_w=1;en_render(audio,256,2048);assert(voice_active.scene==0 && voice_active.engine==3);
    q_w=2;en_render(audio,256,2048);assert(voice_active.scene==13 && voice_active.engine==4);
    q_w=3;en_render(audio,256,2048);
    assert(voice_active.scene==26 && voice_active.engine==en_variant_engine(26,3));
    int16_t expected[P_NPARAMS];uint16_t expected_pool;dark_voice_t expected_voice={0};
    dark_variant(26,3,expected,&expected_pool,&expected_voice);
    assert(!memcmp(voice_active.patch,expected_voice.patch,EN_PATCH_N));
    static const uint32_t legacy[32*32] = {
#include "dark07-variant-hashes.inc"
    };
    uint32_t hashes[EN_NPIECES*32];unsigned count=0,families[4]={0};
    for(int scene=0;scene<EN_NPIECES;scene++) {
        families[en_scene_family(scene)]++;
        int8_t lead_patches[32][EN_PATCH_N];
        for(unsigned variant=0;variant<32;variant++) {
            int16_t p[P_NPARAMS],again[P_NPARAMS];uint16_t pool,pool2;
            dark_voice_t v={0},repeat={0};dark_variant(scene,variant,p,&pool,&v);
            dark_variant(scene,variant,again,&pool2,&repeat);
            assert(!memcmp(p,again,sizeof p)&&pool==pool2&&!memcmp(&v,&repeat,sizeof v));
            for(int k=0;k<P_NPARAMS;k++)assert(p[k]>=PARAMS[k].lo&&p[k]<=PARAMS[k].hi);
            assert(v.n>0&&v.n<=16&&v.engine<EN_NTEXTURES&&v.scene==scene);
            for(unsigned k=0;k<variant;k++)assert(memcmp(lead_patches[k],v.patch,EN_PATCH_N));
            memcpy(lead_patches[variant],v.patch,EN_PATCH_N);
            for(int k=0;k<v.n;k++) {
                int pc=(v.motif[k]%12+12)%12;assert(pool&(1u<<pc));assert(v.dur[k]>0);
            }
            if (scene < EN_SOLAR_FIRST) {
                for(int k=0;k<4;k++)assert(isfinite(v.texture.ratio[k])&&v.texture.ratio[k]>0);
                for(int k=0;k<3;k++)assert(isfinite(v.texture.formant[k])&&v.texture.formant[k]>0&&v.texture.formant[k]<9000);
                uint32_t frozen=bytes(2166136261u,p,P_DGLIDE_MODE * sizeof *p);
                frozen=bytes(frozen,&pool,sizeof pool);
                frozen=bytes(frozen,v.patch,sizeof v.patch); frozen=bytes(frozen,v.motif,sizeof v.motif);
                frozen=bytes(frozen,v.dur,sizeof v.dur); frozen=bytes(frozen,&v.n,1);
                frozen=bytes(frozen,&v.scene,1); frozen=bytes(frozen,&v.engine,1);
                assert(bytes(frozen,&v.texture,sizeof v.texture)==legacy[32*scene+variant]);
            }
            uint32_t h=bytes(2166136261u,p,sizeof p);h=bytes(h,&v,sizeof v);
            for(unsigned k=0;k<count;k++)assert(h!=hashes[k]);hashes[count++]=h;
        }
    }
    /* Exercise the production table lookup with the largest generated FM case. */
    int16_t full[P_NPARAMS];uint16_t full_pool;
    en_piece_variant(26,2,full,&full_pool);en_scene_patch_seed(26,2);
    for(int k=P_DACT;k<=P_DDRIFT;k++)full[k]=100;
    for(int k=0;k<P_NPARAMS;k++)en_set(k,full[k]);
    en_pool(full_pool);en_tension(100);en_regrow();en_play(1);
    for(int b=0;b<10*44100/256;b++) {
        en_render(audio,256,2048);
        for(int k=0;k<512;k++)assert(abs(audio[k])<=8300000);
    }
    assert(families[0]==8&&families[1]==12&&families[2]==12&&families[3]==EN_NPIECES-32);
    printf("%u deterministic distinct payloads, including all 1024 frozen legacy hashes\n",count);
}
