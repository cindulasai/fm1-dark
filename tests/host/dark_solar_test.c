/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include "../../firmware/src/dsp/amb.c"

static unsigned drone_notes, answers, bad_notes, late_calls;
static float first_call;
void en_midi_out(uint32_t st, uint32_t note, uint32_t velocity)
{
    if (st == 0x90 && velocity) drone_notes++;
    if (st == 0x92 && velocity) {
        if (en_lead_role == LR_ANSWER) answers++;
        if (!first_call) first_call = (float)solar_seconds + (float)solar_frames / 44100.0f;
        if (solar_seconds >= 180) late_calls++;
        if (!(pool & (1u << ((note + 120u - par[P_ROOT]) % 12)))) bad_notes++;
    }
}
static void select_scene(int scene, int variant, int mode)
{
    int16_t values[P_NPARAMS];
    uint16_t scale;
    en_piece_variant(scene, variant, values, &scale);
    en_scene_restore(scene, variant, values, scale, NULL, mode, 127);
}
static void render_frames(unsigned frames)
{
    int32_t out[512];
    while (frames) {
        unsigned n = frames > 256 ? 256 : frames;
        en_render(out, n, 2048);
        frames -= n;
    }
}
static double source_level(void)
{
    double sum = 0;
    for (int i = 0; i < BLK; i++) {
        assert(isfinite(drl[i]) && isfinite(drr[i]));
        sum += fabs(drl[i]) + fabs(drr[i]);
    }
    return sum / (2 * BLK);
}
static void hold_score(void)
{
    select_scene(32, 0, EN_SCENE_GROW);
    en_play(1);
    render_frames(16 * 44100);
    assert(solar_seconds == 16 && !solar_frames && !en_solar_level[2]);
    unsigned bars = en_bars;
    float phase = solar_pairs[0].phase[0];
    en_freeze(1);
    en_lead_key(2, 1);
    render_frames(1);
    assert(ld_key == 2 && lead.on && solar_pairs[0].phase[0] != phase);
    en_lead_key(2, 0);
    render_frames(12 * 44100 - 1);
    fprintf(stderr, "Hold at 16 s after 12 s: score %u, Eb level %u\n", solar_seconds, en_solar_level[2]);
    assert(en_frozen && en_bars > bars && ld_key < 0);
    assert(solar_seconds == 16 && !solar_frames && !en_solar_level[2]);
    en_freeze(0);
    render_frames(12 * 44100);
    assert(solar_seconds == 28 && solar_pairs[2].note == 51 && en_solar_level[2] > 80);
    render_frames(12 * 44100);
    en_freeze(1);
    render_frames(14 * 44100);
    assert(solar_seconds == 40 && solar_pairs[2].note == 51);
    en_freeze(0);
    render_frames(14 * 44100);
    assert(solar_seconds == 54 && solar_pairs[2].note == 50);
    /* Exercise the first private return just before its clock boundary. */
    solar_seconds = solar_late_start - 1;
    solar_frames = 44099;
    en_freeze(1);
    render_frames(256);
    assert(!solar_late_voice && solar_frames == 44099);
    en_freeze(0);
    render_frames(1);
    assert(solar_late_voice && solar_seconds == solar_late_start && !solar_frames);
    en_play(0);
    render_frames(44100);
}

static void transport_start(int from_stop)
{
    select_scene(32, 0, EN_SCENE_GROW);
    en_play(1);
    render_frames(16 * 44100);
    if (from_stop) {
        en_play(0);
        render_frames(2000);
    }
    en_lead_key(3, 1);
    /* Ask for Start on an audible sample, away from a zero crossing. */
    for (unsigned i = 0; i < 512; i++) {
        render_frames(1);
        if (fabsf(drl[0]) >= .07f) break;
    }
    assert(fabsf(drl[0]) >= .07f);
    float last = drl[0];
    if (from_stop) en_play(1);
    else en_clock(EN_CLK_START);
    drain();
    assert(en_playing && !sixteenth && !pulse && !en_bars && ld_key == 3 && lead.on);
    en_clock(EN_CLK_TICK);
    render_frames(1);
    fprintf(stderr, "%s restart adjacent samples %.6f -> %.6f, score %u\n",
            from_stop ? "Panel" : "MIDI", last, drl[0], solar_seconds);
    assert(pulse == 1 && solar_seconds == 16 && fabsf(drl[0] - last) < .02f);
    render_frames(310);
    unsigned remaining = source_gain;
    assert(remaining == SOURCE_FADE - 311);
    en_clock(EN_CLK_START);
    en_clock(EN_CLK_TICK);
    render_frames(remaining - 1);
    assert(source_gain == 1 && pulse == 1 && solar_seconds == 16);
    render_frames(1);
    assert(!source_gain && !drl[0] && !drr[0] && !solar_seconds && !solar_frames);
    assert(ld_key == 3 && lead.on);
    render_frames(256);
    assert(source_gain == 256 && solar_frames == 256);
    en_lead_key(3, 0);
    render_frames(44100);
    en_clock(EN_CLK_START);
    en_play(0);
    render_frames(SOURCE_FADE + 256);
    assert(!en_playing && !solar_transport && !solar_frames && source_level() == 0);
    en_play(1);
    render_frames(44100);
    en_clock(EN_CLK_START);
    en_panic();
    render_frames(SOURCE_FADE + 256);
    assert(solar_quiet && !solar_transport && !solar_frames && source_level() == 0);
    en_play(0);
    render_frames(44100);
}

static void restart_and_retune(void)
{
    select_scene(32, 0, EN_SCENE_RESTART);
    render_frames(256);
    en_play(1);
    render_frames(23 * 44100);
    float phase = solar_pairs[0].phase[0], inc = solar_pairs[0].dt[0];
    unsigned frames = solar_frames, seconds = solar_seconds;
    select_scene(32, 5, EN_SCENE_BLEND);
    render_frames(1);
    assert(fabsf(solar_pairs[0].phase[0] - frac1(phase + inc)) < .00001f);
    assert(solar_seconds == seconds && solar_frames == frames + 1);
    en_set(P_ROOT, 7);
    en_pool(1);
    phase = solar_pairs[0].phase[0];
    render_frames(1);
    assert(fabsf(solar_pairs[0].phase[0] - frac1(phase + inc)) < .00001f);
    for (int i = 0; i < 6; i++) assert((solar_pairs[i].note - 7) % 12 == 0);
    select_scene(32, 0, EN_SCENE_RESTART);
    render_frames(1);
    assert(solar_seconds == seconds && source_waiting);
    render_frames(1023);
    assert(solar_seconds == 0 && solar_frames == 0 && source_gain == 0 && !source_waiting);
    render_frames(1);
    assert(drl[0] == 0 && drr[0] == 0 && solar_frames == 1);
    en_panic();
    render_frames(512);
    assert(source_level() == 0);
    en_play(0);
    render_frames(256);
}
static void transitions(void)
{
    select_scene(0, 0, EN_SCENE_GROW);
    render_frames(256);
    en_play(1);
    render_frames(44100);
    select_scene(32, 1, EN_SCENE_BLEND);
    render_frames(17);
    uint8_t capture[EN_SEQ_N] = {0};
    assert(voice_active.scene == 0 && !en_seq_capture(capture, 1));
    int previous_root = par[P_ROOT];
    select_scene(32, 7, EN_SCENE_BLEND);
    render_frames(1);
    assert(par[P_ROOT] == previous_root);
    en_set(P_DGRIT,73);
    en_set(P_DENV_A,19);
    en_set(P_DLFO_DEPTH,61);
    render_frames(4410);
    assert(voice_active.scene == 32 && en_seq_capture(capture, 1));
    assert(par[P_DGRIT] == 73 && par[P_DENV_A] == 19 && par[P_DLFO_DEPTH] == 61);
    render_frames(3*44100);
    assert(par[P_DGRIT] == 73 && par[P_DENV_A] == 19 && par[P_DLFO_DEPTH] == 61);
    en_lead_key(3, 1);
    render_frames(44100);
    select_scene(0, 0, EN_SCENE_BLEND);
    render_frames(32);
    select_scene(32, 2, EN_SCENE_BLEND);
    render_frames(4410);
    assert(voice_active.scene == 32 && ld_key == 3 && lead.on);
    select_scene(0, 0, EN_SCENE_BLEND);
    render_frames(4410);
    assert(voice_active.scene == 0 && ld_key == 3);
    select_scene(32,0,EN_SCENE_BLEND);
    render_frames(100);
    en_play(0);
    en_panic();
    render_frames(1200);
    assert(!en_playing && voice_active.scene == 32 && !source_waiting && !lead.on);
    render_frames(256);
    assert(source_level() == 0 && !dr_on[0] && !dr_on[1]);
    en_scene_patch(0);
    render_frames(256);
    en_play(1);
    render_frames(44100);
    en_scene_patch(32);
    en_set(P_ROOT,7);
    en_pool(1);
    en_regrow();
    render_frames(4096);
    assert(solar_active() && par[P_ROOT] == 7 && pool == 1 && !source_waiting);
    en_panic();
    en_play(0);
    render_frames(256);
}
enum { PROBE_FRAMES = 256 };
typedef struct { float source[PROBE_FRAMES], mix[PROBE_FRAMES]; } probe_t;
static void control_probe(int param, int value, int dest, probe_t *probe)
{
    /* Each fork inherits identical score time, phases, phrase memory and wet history. */
    int fd[2], status;
    assert(!pipe(fd));
    pid_t pid = fork();
    assert(pid >= 0);
    if (!pid) {
        close(fd[0]);
        if (dest >= 0) {
            en_set(P_DLFO_SHAPE, 2);
            en_set(P_DLFO_DEST, dest);
        }
        if (param < 0) en_tension(value);
        else en_set(param,value);
        render_frames(44100);
        /* Place one ordinary 256-frame block between external clock ticks. */
        int32_t audio[2*PROBE_FRAMES];
        en_clock(EN_CLK_CONTINUE);
        en_render(audio,PROBE_FRAMES,2048);
        for (int j = 0; j < PROBE_FRAMES; j++) {
            probe->source[j] = drl[j];
            probe->mix[j] = (float)audio[2*j] / 8300000;
        }
        assert(write(fd[1],probe,sizeof *probe) == sizeof *probe);
        close(fd[1]);
        _exit(0);
    }
    close(fd[1]);
    assert(read(fd[0],probe,sizeof *probe) == sizeof *probe);
    close(fd[0]);
    assert(waitpid(pid,&status,0) == pid && WIFEXITED(status) && !WEXITSTATUS(status));
}
static void controls(void)
{
    select_scene(32,0,EN_SCENE_GROW);
    en_play(1);
    render_frames(27 * 44100);
    const int p[] = {P_DACT,P_DGRIT,P_DDIST,P_DDRIFT,-1,P_DLFO_DEPTH,P_DLFO_DEPTH,P_DLFO_DEPTH};
    const int destinations[] = {-1,-1,-1,-1,-1,0,1,3};
    for (unsigned i = 0; i < sizeof p/sizeof p[0]; i++) {
        probe_t low, high;
        control_probe(p[i],0,destinations[i],&low);
        control_probe(p[i],100,destinations[i],&high);
        double sd = 0, sa = 0, md = 0, ma = 0;
        for (int j = 0; j < PROBE_FRAMES; j++) {
            sd += pow(high.source[j]-low.source[j],2);
            sa += pow(low.source[j],2);
            md += pow(high.mix[j]-low.mix[j],2);
            ma += pow(low.mix[j],2);
        }
        assert(sa > .001 && ma > .001 && sqrt(sd/sa) > .001 && sqrt(md/ma) > .001);
        printf("Control %d destination %d relative RMS difference source %.5f mix %.5f\n",
               p[i],destinations[i],sqrt(sd/sa),sqrt(md/ma));
    }
    for (int dest = 0; dest < 4; dest++) {
        en_set(P_DLFO_DEST,dest);
        en_set(P_DLFO_DEPTH,100);
        render_frames(44100);
        en_set(P_DLFO_DEPTH,0);
        render_frames(2*44100);
        assert(dark_lfo.value == 0 && dark_tone_mod == 0 && dark_texture_lfo == 0 && dark_pan == 0 && dark_pulse == 1.0f);
    }
    en_play(0);
    render_frames(44100);
}
static void mixer_and_motifs(void)
{
    int8_t semi[16] = {0,7,3};
    uint8_t dur[16] = {7,9,11};
    select_scene(32,0,EN_SCENE_GROW);
    en_set(P_DACT,100);
    en_set(P_SCH0,0);
    en_set(P_SCH1,0);
    en_play(1);
    render_frames(6 * 44100);
    unsigned p0 = en_seq_hits[0], p1 = en_seq_hits[1];
    assert(ld_bank[0].n == 6 && ld_bank[0].dur[2] == 18);
    for (unsigned i = 0; i < 6; i++)
        assert(steps[ld_bank[0].off[i]] == DARK_SCENES[32].motif[i]);
    en_air_set(semi,dur,3);
    assert(en_air(32,semi,dur) == 3);
    en_set(P_AIR,33);
    drain();
    ld_air();
    assert(ld_bank[0].n == 3 && ld_bank[0].dur[2] == 11);
    en_set(P_AIR,2);
    drain();
    ld_air();
    assert(ld_bank[0].n == DARK_SCENES[1].motif_n && ld_bank[0].dur[0] == DARK_SCENES[1].rhythm[0]);
    en_set(P_AIR,0);
    drain();
    ld_air();
    assert(!ld_bank[0].n);
    en_set(P_AIR,1);
    drain();
    ld_air();
    assert(ld_bank[0].n == 6);
    for (int i = 0; i < 256; i++) mixl[i] = mixr[i] = esend[i] = rsend[i] = 0;
    render_drone(256);
    float dry = 0, echo = 0, plate = 0;
    for (int i = 0; i < 256; i++) {
        assert(mixl[i] == drl[i] && mixr[i] == drr[i]);
        dry += fabsf(drl[i]);
        echo += fabsf(esend[i]);
        plate += fabsf(rsend[i]);
    }
    assert(dry > 1 && echo > .1f && plate > .1f);
    en_mute(EN_M_CHORD);
    render_frames(44100);
    assert(source_level() == 0 && solar_meter == 0 && !en_solar_level[0]);
    en_mute(0);
    render_frames(44100);
    assert(en_seq_hits[0] == p0 && en_seq_hits[1] == p1 && source_level() > .01);
    en_play(0);
    render_frames(44100);
}
static void scored_lead(void)
{
    select_scene(32,0,EN_SCENE_GROW);
    en_play(1);
    late_calls = 0;
    first_call = 0;
    render_frames(249 * 44100);
    fprintf(stderr,"First scored call %.3f s, %u post-opening Lead notes\n",first_call,late_calls);
    assert(first_call >= 40.99f && first_call < 41.26f && late_calls);
    en_play(0);
    render_frames(44100);
}
static void alternate_program(void)
{
    /* Private fixture. Bank 4 sustains, bank 0 supplies the dry moving note, and Lead enters at 3 s. */
    static const solar_event_t events[] = {{0, -5, 2, 8, 1, 1}};
    static const solar_lead_window_t lead_windows[] = {{3,5},{7,9}};
    static const solar_palette_t palette[] = {
        {"Fixture", {SOL_PULSE,SOL_SINE,SOL_SINE,SOL_SINE,SOL_SAW,SOL_SINE},
         {.4f,.5f,.5f,.5f,.3f,.5f}, .28f,1,1}
    };
    static const solar_role_t roles[6] = {
            {.interval=-5, .a=SOL_SAW, .level=.15f, .cutoff=800, .beat=.25f, .dry=1, .dry_interval=-5},
            {.level=.1f, .cutoff=700}, {.level=.1f, .cutoff=700}, {.level=.1f, .cutoff=700},
            {.interval=-12, .a=SOL_PULSE, .level=.22f, .cutoff=900, .onset=1, .attack=.5f}, {.level=.1f, .cutoff=700}
    };
    static const solar_program_t program = {
        .roles = roles,
        .events=events, .event_count=1, .palettes=palette, .palette_count=1,
        .base_note=48, .opening=10, .first_return=12, .return_banks={0}, .return_count=1,
        .lead_windows=lead_windows, .lead_count=2, .motion_min=2, .motion_spread=0,
        .max_gain=.04f, .filter_base=450, .filter_min=400, .filter_max=500
    };
    select_scene(32, 0, EN_SCENE_GROW);
    en_play(1);
    drain();
    solar_configure(&program, 0);
    solar_reset();
    first_call = 0;
    render_frames(44100);
    assert(!en_solar_level[0] && !en_solar_level[4]);
    render_frames(4 * 44100);
    assert(solar_pairs[0].note == 43 && solar_pairs[4].note == 36);
    assert(en_solar_level[0] && !en_solar_level[1] && en_solar_level[4]);
    assert(solar_pairs[4].a == SOL_PULSE && solar_pairs[4].b == SOL_SAW);
    assert(fabsf((solar_pairs[0].dt[1] - solar_pairs[0].dt[0]) * EN_SR - .25f) < .002f);
    assert(solar_room == 0 && solar_cut >= 400 && solar_cut <= 500.01f);
    assert(solar_pairs[4].left > .02f && solar_pairs[4].left < .03f);
    assert(solar_pairs[4].motion_left <= 2 * 44100);
    assert(first_call >= 3 && first_call < 3.26f);
    assert(!solar_lead_window());
    render_frames(2 * 44100);
    assert(solar_lead_window() == 8);
    render_frames(7 * 44100);
    assert(en_solar_level[0] && en_solar_level[4] && !en_solar_level[3]);
    float phase = solar_pairs[4].phase[0];
    solar_configure(&SOLAR_PROGRAMS[0], 0);
    render_frames(1);
    assert(fabsf(solar_pairs[4].phase[0] - frac1(phase + solar_pairs[4].dt[0])) < .00001f);
    render_frames(44100);
    assert(solar_pairs[4].a == SOL_SINE && solar_pairs[4].b == SOL_SAW && solar_seconds == 15);
    en_play(0);
    render_frames(44100);
    select_scene(32, 0, EN_SCENE_GROW);
    drain();
}

static void distinct_arrangements(void)
{
    uint32_t fingerprints[32];
    for (unsigned v = 0; v < 32; v++) {
        solar_configure(&SOLAR_PROGRAMS[0], v);
        solar_reset();
        uint32_t h = 2166136261u;
        for (unsigned second = 0; second < 180; second++) {
            solar_seconds = second;
            for (unsigned i = 0; i < 6; i++) {
                int interval = solar_program->roles[i].interval;
                float env = solar_score(i,(float)second,&interval);
                solar_pair(i,1,1u,1.0f,(float)second,0,.38f,0,1);
                solar_pair_t *p = &solar_pairs[i];
                unsigned entry = (unsigned)(env*100) + ((unsigned)p->note << 8) + ((unsigned)p->b << 16);
                assert(p->note < 100 && (i > 1 || p->note == (i ? 43 : 36)));
                h = (h ^ entry) * 16777619u;
            }
        }
        for (unsigned j = 0; j < v; j++) assert(fingerprints[j] != h);
        fingerprints[v] = h;
    }
    puts("32 distinct source scores from notes, envelopes and oscillator shapes");
}
static void authored_scene_table(void)
{
    static const char *const expected[] = {
        "Palimpsest Hall", "Buried Switchyard", "Quartz Mourning", "Vacant Conduit",
        "Prism Undertow", "Husk Receiver", "Unclaimed Transit", "Unlit Current",
        "Interior Vast", "Salt Effigy", "Patient Voltage", "Ochre Absence",
        "Veiled Relay", "Porcelain Dread", "Second Burial", "Bronze Wake",
        "Below the Mantle", "Teeth of the Relay", "Hymn in Negative", "Cold Ignition",
        "Ash Behind the Veil", "Gravitational Choir", "Signal Under Ice", "End of the Flood",
        "Abyssal Lung", "Mercury Trench", "Drowning Sun", "The Weight Below", "Obsidian Tide", "Night Core",
        "Throat of Stone", "Vesper Undertow", "Antechamber", "Velvet Eclipse", "Soot Prayer", "Hollow Witness",
        "Null Beacon", "Event Ash", "Static Moon", "Afterimage Well", "Copper Dream", "Far Between"
    };
    uint32_t fingerprints[EN_NPIECES - EN_SOLAR_FIRST];
    assert(sizeof expected / sizeof expected[0] == EN_NPIECES - EN_SOLAR_FIRST);
    for (unsigned i=0;i<sizeof expected / sizeof expected[0];i++) {
        const solar_program_t *program=solar_program_for((int)i+EN_SOLAR_FIRST);
        assert(program && en_scene_family((int)i+EN_SOLAR_FIRST)==3);
        if (i + EN_SOLAR_FIRST >= EN_DEEP_FIRST) {
            assert(program->topology == 1 + (i + EN_SOLAR_FIRST - EN_DEEP_FIRST) / 6);
            assert(program->lead_count == 3);
        } else {
            assert(program->topology == SOL_CLASSIC);
        }
        assert(!strcmp(en_piece_name((int)i+EN_SOLAR_FIRST),expected[i]));
        assert(program->event_count>=4 && program->opening>0 && program->first_return>program->opening);
        assert(program->roles[0].attack>0 && program->roles[1].attack>0);
        uint32_t h=2166136261u;
        for(unsigned bank=0;bank<6;bank++) {
            const solar_role_t *r=&program->roles[bank];
            h=(h^(uint8_t)r->interval)*16777619u;
            h=(h^r->a)*16777619u;
            h=(h^(uint8_t)(r->beat*100))*16777619u;
        }
        for(unsigned k=0;k<program->event_count;k++) {
            const solar_event_t *e=&program->events[k];
            assert(e->bank<6 && e->start<e->end && e->end<=program->opening);
            h=(h^e->bank)*16777619u;h=(h^(uint8_t)e->interval)*16777619u;
            h=(h^e->start)*16777619u;h=(h^e->end)*16777619u;
        }
        for(unsigned k=0;k<i;k++) assert(h!=fingerprints[k]);
        fingerprints[i]=h;
        int16_t values[P_NPARAMS];uint16_t scale;
        en_piece_variant((int)i+EN_SOLAR_FIRST,0,values,&scale);
        assert(values[P_DACT]>=0 && values[P_DACT]<=100);
        assert(values[P_DGRIT]>=0 && values[P_DGRIT]<=100);
        assert(values[P_DDIST]>=0 && values[P_DDIST]<=100);
        assert(values[P_DDRIFT]>=0 && values[P_DDRIFT]<=100);
        assert(scale==EN_MODE_POOL[values[P_MODE]]);
    }
    puts("All authored drone scenes have distinct scores, valid scales and bounded controls");
}
static void authored_scene_audio(void)
{
    for(int scene=EN_SOLAR_FIRST;scene<EN_NPIECES;scene++) {
        en_init();
        select_scene(scene,0,EN_SCENE_GROW);
        en_play(1);
        render_frames(10u*44100u);
        unsigned active=0;
        for(unsigned i=0;i<6;i++) active+=en_solar_level[i]>0;
        assert(active>=2);
        assert(source_level()>1e-4);
    }
    puts("All authored drone scenes render at least two sustained banks");
    en_play(0);
    render_frames(2048);
    en_init();
    drone_notes = answers = bad_notes = late_calls = 0;
}
static void early_palettes(void)
{
    double color[5][3], levels[5];
    for (int v = 0; v < 5; v++) {
        select_scene(32,v,EN_SCENE_GROW);
        en_play(1);
        drain();
        /* Remove seed and phase as explanations for timbral discrimination. */
        solar_rng = 8128903u;
        for (int i = 0; i < 6; i++) {
            solar_pairs[i].phase[0] = .18f;
            solar_pairs[i].phase[1] = .203f;
        }
        double re[4] = {0}, im[4] = {0}, power = 0;
        const int harmonics[] = {1,2,3,4};
        for (int block = 0; block < 2400; block++) {
            control(147);
            solar_process(147);
            if (block < 1800) continue;
            for (int j = 0; j < 147; j++) {
                int sample = (block - 1800) * 147 + j;
                double time = sample / 44100.0, x = (drl[j] + drr[j]) * .5;
                double w = .5 - .5 * cos(2 * 3.141592653589793 * sample / 88200);
                power += x*x;
                for (unsigned h = 0; h < 4; h++) {
                    double p = 2 * 3.141592653589793 * solar_pairs[0].hz * harmonics[h] * time;
                    re[h] += x * w * cos(p);
                    im[h] += x * w * sin(p);
                }
            }
        }
        levels[v] = sqrt(power/88200.0);
        for (int h = 0; h < 3; h++) color[v][h] = hypot(re[h+1],im[h+1])/hypot(re[0],im[0]);
        fprintf(stderr,"%s dyad RMS %.5f, H2/H1 %.4f H3/H1 %.4f H4/H1 %.4f\n",
                en_variant_name(32,v),levels[v],color[v][0],color[v][1],color[v][2]);
        for (int prev = 0; prev < v; prev++) {
            double diff = 0;
            for (int h = 0; h < 3; h++) diff += pow(color[v][h]-color[prev][h],2);
            assert(sqrt(diff) > .012 && fabs(20*log10(levels[v]/levels[prev])) < 3.0);
        }
        en_play(0);
        render_frames(44100);
    }
}
static void deep_scene_transition(void)
{
    select_scene(EN_DEEP_FIRST, 0, EN_SCENE_GROW);
    en_play(1);
    render_frames(4u * 44100u);
    assert(solar_seconds == 4);
    select_scene(EN_DEEP_FIRST, 11, EN_SCENE_BLEND);
    render_frames(2 * SOURCE_FADE);
    assert(solar_seconds == 4 && solar_variant == 11);
    select_scene(EN_DEEP_FIRST + 6, 0, EN_SCENE_BLEND);
    render_frames(2 * SOURCE_FADE + 256);
    assert(en_playing && solar_seconds == 0 && solar_program->topology == SOL_REED);
    en_play(0);
    render_frames(2u * 44100u);
}

static void score(FILE *pcm)
{
    en_play(0);
    select_scene(32, 0, EN_SCENE_GROW);
    render_frames(256);
    en_play(1);
    drain();
    unsigned saw_late = 0, previous_late = 0;
    double measured_beat = 0;
    double total = 0, mono = 0, left_power = 0, right_power = 0, peak = 0;
    int16_t stereo[294];
    for (int second = 0; second < 250; second++) {
        for (int chunk = 0; chunk < 300; chunk++) {
            float before = solar_pairs[2].phase[1] - solar_pairs[2].phase[0];
            control(147);
            solar_process(147);
            if (second >= 19 && second < 39) {
                double advance = solar_pairs[2].phase[1] - solar_pairs[2].phase[0] - before;
                measured_beat += advance - round(advance);
            }
            for (unsigned j = 0; j < 147; j++) {
                float l = drl[j], r = drr[j];
                assert(isfinite(l) && isfinite(r));
                total += l + r;
                mono += .25 * (l + r) * (l + r);
                left_power += (double)l*l;
                right_power += (double)r*r;
                peak = fmax(peak, fmax(fabs(l),fabs(r)));
                stereo[2*j] = (int16_t)(l * 32767);
                stereo[2*j+1] = (int16_t)(r * 32767);
            }
            if (pcm) assert(fwrite(stereo,sizeof stereo,1,pcm)==1);
        }
        assert(solar_seconds == (unsigned)second + 1 && solar_frames == 0);
        assert(!dr_on[0] && !dr_on[1]);
        for (int i = 0; i < 6; i++) {
            float beat = 44100.0f * (solar_pairs[i].dt[1] - solar_pairs[i].dt[0]);
            if (i == 2 && second < 40) assert(fabsf(beat - .12f) < .002f);
            else if (i != 2 || second > 42) assert(fabsf(beat) < .002f);
        }
        if (second < 17 || (second >= 42 && second < 52))
            assert(solar_pairs[2].left == 0);
        if (second == 27) assert(solar_pairs[2].note == 51 && en_solar_level[2] > 80);
        if (second == 49) assert(solar_pairs[3].note == 58 && en_solar_level[3] > 80);
        if (second == 57) assert(solar_pairs[2].note == 50 && en_solar_level[2] > 80 && solar_room == 0);
        if (second == 82) assert(en_solar_level[4] > 80);
        if (second == 117 || second == 158) assert(en_solar_level[5] > 65);
        if (second > 8) assert(solar_pairs[0].left > .08f && solar_pairs[1].left > .04f);
        if (!previous_late && solar_late_voice) saw_late++;
        previous_late = solar_late_voice;
    }
    double frames = 250.0 * 44100.0;
    double dc = total / (frames * 2), rms = sqrt((left_power+right_power)/(frames * 2));
    double mono_ratio = sqrt(mono / (.5 * (left_power+right_power)));
    measured_beat /= 20;
    printf("Eb3 pair separation from independent phases over 20 s: %.6f Hz\n",measured_beat);
    assert(fabs(measured_beat - .12) < .003);
    assert(fabs(dc) < .0001 && peak < .7 && rms > .05 && mono_ratio > .93 && saw_late >= 2);
    printf("250 s dry source: RMS %.6f, peak %.6f, DC %+.8f, mono/stereo RMS %.6f, %u late entrances\n",
           rms,peak,dc,mono_ratio,saw_late);
    en_play(0);
    render_frames(44100);
}
int main(int argc, char **argv)
{
    en_init();
    authored_scene_table();
    authored_scene_audio();
    en_play(0);
    render_frames(2 * 44100);
    deep_scene_transition();
    en_init();
    assert(!strcmp(en_piece_name(32), "Palimpsest Hall"));
    select_scene(32, 0, EN_SCENE_GROW);
    render_frames(256);
    assert(source_level() < 1e-8 && en_scene_family(32) == 3);
    en_play(1);
    render_frames(7 * 44100);
    assert(!dr_on[0] && !dr_on[1] && !drone_notes && hm_n == 0);
    assert(en_layer_act[0] > .02f && source_level() > .01);
    en_set(P_DACT, 0);
    en_lead_key(2, 1);
    render_frames(44100);
    en_lead_key(2, 0);
    render_frames(10 * 44100);
    assert(answers && !bad_notes);
    en_play(0);
    render_frames(256);
    assert(source_level() > .001);
    render_frames(9 * 44100);
    assert(source_level() == 0);
    FILE *pcm = argc == 2 ? fopen(argv[1], "wb") : NULL;
    assert(argc == 1 || pcm);
    score(pcm);
    if (pcm) assert(!fclose(pcm));
    distinct_arrangements();
    early_palettes();
    mixer_and_motifs();
    scored_lead();
    controls();
    restart_and_retune();
    transitions();
    hold_score();
    transport_start(0);
    transport_start(1);
    alternate_program();
    puts("Solar drone, transport, scale and manual reply passed");
}
