/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../../firmware/src/dsp/amb.c"

void en_midi_out(uint32_t a, uint32_t b, uint32_t c) { (void)a; (void)b; (void)c; }

static void frames(unsigned left)
{
    int32_t out[512];
    while (left) {
        const unsigned n = left < 256 ? left : 256;
        en_render(out, n, 2048);
        left -= n;
    }
}

static void scene(int i, int v, int transition)
{
    int16_t values[P_NPARAMS];
    uint16_t scale;
    en_piece_variant(i, (unsigned)v, values, &scale);
    en_scene_restore(i, (unsigned)v, values, scale, NULL, transition, -1);
    frames(4096);
}

static void check_live_mix(int preset)
{
    en_init();
    scene(preset, 0, EN_SCENE_GROW);
    en_play(1);
    frames(10u * 44100u);
    double signal = 0.0;
    for (int j = 0; j < BLK; j++) signal += fm_fabsf(drl[j]) + fm_fabsf(drr[j]);
    assert(signal > .001);
    const uint32_t earlier = sixteenth;
    int levels[] = {par[P_CHORD], par[P_LEAD], par[P_SEQ], par[P_SEQ2]};
    for (unsigned layer = 0; layer < 4; layer++) {
        en_live_mix(1u << layer);
        frames(256);
        assert(dark_mix_gain[layer] > 0.0f && dark_mix_gain[layer] < 1.0f);
        frames(4096);
        for (unsigned k = 0; k < 4; k++) assert(dark_mix_gain[k] == (k == layer ? 0.0f : 1.0f));
        if (!layer) for (int j = 0; j < BLK; j++) assert(drl[j] == 0.0f && drr[j] == 0.0f);
        en_live_mix(0);
        frames(4096);
    }
    assert(en_playing && sixteenth > earlier);
    assert(par[P_CHORD] == levels[0] && par[P_LEAD] == levels[1] &&
           par[P_SEQ] == levels[2] && par[P_SEQ2] == levels[3]);
}

static void played_figure(void)
{
    cp_n = cp_q = 0;
    cp_put(2, 4);
    cp_put(3, 3);
    cp_put(LD_REST, 4);
    cp_put(5, 8);
}

static void check_motif_and_replies(void)
{
    en_init();
    scene(EN_DEEP_FIRST, 0, EN_SCENE_GROW);
    en_keep_motif(1);
    frames(64);
    assert(!en_motif_held);
    played_figure();
    assert(ld_take() && en_motif_held);
    const ld_motif_t held = dark_held_motif;
    assert(held.n == 4 && held.off[3] == 5 && held.dur[3] == 8);
    scene(EN_DEEP_FIRST, 17, EN_SCENE_BLEND);
    assert(en_motif_held && !memcmp(&held, &dark_held_motif, sizeof held));
    en_keep_motif(0);
    en_reply_options(0, 1, 1, 1);
    frames(256);
    assert(!en_motif_held && reply_pace == 1);
    played_figure();
    assert(ld_take());
    lead_plan();
    assert(ld_role == LR_ANSWER && ld_n == 4 && ld_dg[2] == LD_REST);
    assert(ld_dg[0] == 2 && ld_dg[1] == 3 && ld_dg[3] == 5);
    assert(ld_dur[0] == 4 && ld_dur[3] == 8);
    played_figure();
    assert(!ld_take());
    played_figure();
    assert(ld_take());
    en_reply_options(1, 2, 0, 0);
    frames(128);
    assert(reply_mode && reply_pace == 2 && !ld_n && !(ld_cap & CP_ANS));
    en_play(1);
    en_lead_key(3, 1);
    frames(4096);
    assert(lead.on && ld_key == 3);
    en_lead_key(3, 0);
    const uint8_t phrases = en_lead_phr;
    frames(12u * 44100u);
    assert(!lead.on && en_lead_phr == phrases && !(ld_cap & CP_ANS));
}

int main(void)
{
    check_live_mix(0);
    check_live_mix(EN_DEEP_FIRST);
    check_motif_and_replies();
    puts("Live tools: isolation, ramps, running clock, motif retention, close echoes and Keys Only passed");
}
