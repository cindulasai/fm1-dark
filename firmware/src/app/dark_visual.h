/* SPDX-License-Identifier: GPL-3.0-only
 * Original FM1 Dark visual treatments. Scope is the actual mixed output; layer meters
 * add slow shape response. Fixed bounds, no audio-thread work and no flashing fields.
 */
#ifndef FM1_DARK_VISUAL_H
#define FM1_DARK_VISUAL_H
static float dv_energy, dv_lead, dv_pulse;
static uint8_t dv_phrase;
static uint32_t dv_time;
static unsigned dv_frames;
static uint16_t dark_visual_color(int scene)
{
    static const uint16_t colors[8]={RGB(243,131,170),RGB(162,149,240),RGB(117,204,218),
        RGB(224,160,103),RGB(211,117,106),RGB(157,177,207),RGB(244,130,83),RGB(153,201,242)};
    return colors[(unsigned)scene<8u?scene:(en_scene_family(scene)==0?2:en_scene_family(scene)==1?3:7)];
}
static void dv_ring(float radius,float aspect,float phase,float bend,uint16_t color)
{
    int px=0,py=0;
    for(int k=0;k<=64;k++) {
        float a=(float)k*(FM_TWO_PI/64.0f);
        float r=radius+bend*fm_sinf(3.0f*a+phase);
        int x=108+(int)(r*fm_cosf(a)),y=49+(int)(aspect*r*fm_sinf(a));
        if(k) cv_line(px,py,x,y,color);
        px=x;py=y;
    }
}
static void dark_visual_draw(void)
{
    const uint16_t bg=RGB(15,19,26), color=dark_visual_color(proj.piece);
    const uint16_t trace=mix(bg,color,7), faint=mix(bg,color,3);
    uint32_t w=en_scope_w; float peak=0.0f;
    for(unsigned k=0;k<128;k++) {
        float a=fm_fabsf((float)en_scope[(w-1u-k)&(EN_SCOPE_N-1u)])*(1.0f/1800.0f);
        if(a>peak) peak=a;
    }
    peak=fm_clampf(peak,0.0f,1.0f);
    dv_energy+=(peak-dv_energy)*(peak>dv_energy?0.4f:0.12f);
    dv_lead+=(en_layer_act[2]-dv_lead)*0.3f;
    if(ui.keys || en_lead_phr!=dv_phrase) dv_pulse=1.0f;
    dv_phrase=en_lead_phr; dv_pulse*=0.89f;
    float t=(float)(plat_ms()%1200000u)*0.001f;
    float drift=(float)proj.par[P_DDRIFT]*0.01f,grit=(float)proj.par[P_DGRIT]*0.01f;
    float move=t*(0.12f+0.24f*drift);
    cv_begin(216,98,bg);
    if(en_scene_family(proj.piece)==0) { /* orbital traces: quiet curvature and a moving output ribbon */
        for(unsigned k=0;k<22;k++) {
            int x=(int)((k*71u+proj.piece*23u+(uint32_t)(t*(1.0f+drift)))%216u);
            int y=(int)((k*37u+11u)%98u);
            cv_pset(x,y,faint);
        }
        for(int k=0;k<3;k++) {
            float r=24.0f+27.0f*(float)k+4.0f*dv_energy;
            float aspect=0.31f+0.12f*(float)k+0.07f*fm_sinf(move+(float)k);
            dv_ring(r,aspect,move,1.5f+2.0f*dv_lead,faint);
            float a=move*(0.6f+0.23f*(float)k)+(float)k*2.1f;
            int x=108+(int)(r*fm_cosf(a)),y=49+(int)(aspect*r*fm_sinf(a));
            cv_rect(x-1,y-1,3,3,color);
        }
        dv_ring(8.0f+5.0f*dv_energy+10.0f*dv_pulse,0.85f,move,1.0f,trace);
        int py=49;
        for(unsigned k=0;k<108;k++) {
            float sample=(float)en_scope[(w-216u+2u*k)&(EN_SCOPE_N-1u)]*(1.0f/200.0f);
            int y=49+(int)fm_clampf(sample,-12.0f,12.0f);
            if(k)cv_line((int)(2*k)-2,py,(int)(2*k),y,trace);
            py=y;
        }
    } else if(en_scene_family(proj.piece)==1) { /* ember halos: slow irregular rings and ascending motes */
        for(int k=0;k<3;k++) {
            float radius=19.0f+12.0f*(float)k+3.0f*dv_energy;
            dv_ring(radius,0.9f,move+(float)k,2.0f+5.0f*dv_lead,k==1?trace:faint);
        }
        for(unsigned k=0;k<24;k++) {
            int y=97-(int)((k*19u+(uint32_t)(t*(3.0f+4.0f*drift)))%98u);
            int x=16+(int)((k*43u+proj.piece*7u)%184u)+(int)(3.0f*fm_sinf(move+(float)k));
            cv_rect(x,y,1+(int)(k%3u==0),2,k%4u?faint:trace);
        }
        cv_line(108,37-(int)(dv_energy*8.0f),108,62+(int)(dv_lead*10.0f),color);
        dv_ring(6.0f+19.0f*dv_pulse,1.0f,move,0.0f,trace);
    } else if(en_scene_family(proj.piece)==3) {
        /* Six doorways open with the six sounding bank envelopes. The line across
         * the floor follows the actual stereo mix, including the player's reply. */
        for(int i=0;i<6;i++) {
            float level=(float)en_solar_level[i]*(1.0f/255.0f);
            int x=10+i*34, height=6+(int)(level*70.0f);
            uint16_t ink=mix(bg,color,3+(int)(level*11.0f));
            cv_line(x,80,x,80-height,ink);
            cv_line(x,80-height,x+20,75-height,ink);
            cv_line(x+20,75-height,x+20,75,ink);
        }
        int py=84;
        for(unsigned k=0;k<72;k++) {
            int y=84+(int)fm_clampf((float)en_scope[(w-216u+3u*k)&(EN_SCOPE_N-1u)]/90.0f,-11,11);
            if(k)cv_line((int)k*3-3,py,(int)k*3,y,trace);
            py=y;
        }
    } else { /* broken horizons: staggered ribs, waveform and slow moving machine depth */
        for(int k=0;k<10;k++) {
            int x=(int)((unsigned)(k*25)+(uint32_t)(t*(2.0f+drift)))%216;
            cv_line(x,8,x,90,faint);
        }
        for(int row=0;row<4;row++) {
            int px=0,py=12+24*row;
            for(unsigned k=0;k<=12;k++) {
                float sample=(float)en_scope[(w-1u-17u*k)&(EN_SCOPE_N-1u)]*(1.0f/300.0f);
                float bend=fm_sinf(move+0.8f*(float)k+(float)row)*(2.0f+grit*6.0f);
                int x=(int)k*18,y=12+24*row+(int)fm_clampf(sample+bend,-10.0f,10.0f);
                if(k)cv_line(px,py,x,y,row==1?color:trace);
                if(k%3u==1u)cv_rect(x-1,y-2,3,5,trace);
                px=x;py=y;
            }
        }
        cv_rect(102-(int)(dv_pulse*22.0f),43,12+(int)(dv_pulse*44.0f),2,color);
    }
    cv_blit(12,82);
    dv_frames++;
}
#endif
