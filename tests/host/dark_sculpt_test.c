/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <math.h>
#include <stdio.h>

#include <stdlib.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include "../../firmware/src/dsp/amb.c"

void en_midi_out(uint32_t a, uint32_t b, uint32_t c) { (void)a; (void)b; (void)c; }

static void samples(unsigned count)
{
    int32_t out[512];
    assert(count <= 256);
    en_render(out, count, 2048);
}

static void start(int mode, int time)
{
    en_init();
    en_set(P_LEAD, 90);
    en_set(P_DENV_A, 0);
    en_set(P_DGLIDE_MODE, mode);
    en_set(P_GLIDE, time);
    en_set(P_VIB, 0);
    en_set(P_ORN, 0);
    en_lead_key(0, 1);
    samples(256);
}

static void check_pitch(int mode, int time, int detached, int slides)
{
    start(mode, time);
    const int first = lead.note;
    if (detached) {
        en_lead_key(0, 0);
        samples(16);
        assert(!lead.on && lead.env > 0.05f);
    }
    en_lead_key(5, 1);
    samples(16);
    assert(lead.note != first);
    if (slides) {
        assert(fabsf(lead.cur - (float)first) < 0.08f);
        for (unsigned b = 0; b < 220; b++) samples(256);
        assert(fabsf(lead.cur - (float)lead.note) < 0.03f);
    } else {
        assert(lead.cur == (float)lead.note);
        assert(!orn.n && par[P_VIB] == 0);
    }
}

static void check_scoped(int setting, int scene)
{
    float (*dry)[2][32][256] = mmap(0, 2 * sizeof *dry, PROT_READ | PROT_WRITE,
                                     MAP_SHARED | MAP_ANON, -1, 0);
    assert(dry != MAP_FAILED);
    for (int run = 0; run < 2; run++) {
        /* Both renders start with the same static synth and scheduler state. */
        const pid_t child = fork();
        assert(child >= 0);
        if (child) {
            int status;
            assert(waitpid(child, &status, 0) == child && WIFEXITED(status) && !WEXITSTATUS(status));
            continue;
        }
        en_init();
        int16_t controls[P_NPARAMS];
        uint16_t pool;
        en_piece(scene, controls, &pool);
        for (int p = 0; p < P_NPARAMS; p++) en_set(p, controls[p]);
        en_scene_patch_seed(scene, 0);
        en_pool(pool);
        if (run) en_set(setting, setting == P_DDRONE_CUT || setting == P_DLEAD_CUT ? 18 : 100);
        en_play(1);
        en_lead_key(0, 1);
        for (int b = 0; b < 96; b++) {
            samples(256);
            if (b < 64) continue;
            memset(mixl, 0, sizeof mixl);
            render_lead(256);
            memcpy(dry[run][0][b - 64], mixl, sizeof mixl);
            memcpy(dry[run][1][b - 64], drl, sizeof drl);
        }
        _exit(0);
    }
    const int affected = setting >= P_DDRONE_CUT;
    double delta = 0.0, baseline = 0.0;
    for (int b = 0; b < 32; b++) for (int j = 0; j < 256; j++) {
        const double x = dry[0][affected][b][j];
        const double diff = x - dry[1][affected][b][j];
        baseline += x * x;
        delta += diff * diff;
    }
    printf("Scene %d parameter %d relative RMS %.3f\n", scene, setting, sqrt(delta / baseline));
    assert(baseline > 0.0 && delta > 0.0001 * baseline);
    assert(!memcmp(dry[0][!affected], dry[1][!affected], sizeof dry[0][0]));
    assert(!munmap(dry, 2 * sizeof *dry));
}

int main(void)
{
    check_pitch(EN_GLIDE_OFF, 65, 0, 0);
    check_pitch(EN_GLIDE_OFF, 65, 1, 0);
    check_pitch(EN_GLIDE_LEGATO, 65, 0, 1);
    check_pitch(EN_GLIDE_LEGATO, 65, 1, 0);
    check_pitch(EN_GLIDE_LEGATO, 0, 0, 0);
    check_pitch(EN_GLIDE_SCENE, 65, 1, 1);
    for (int p = P_DLEAD_CUT; p <= P_DDRONE_COUPLE; p++) {
        check_scoped(p, 0);
        check_scoped(p, EN_SOLAR_FIRST);
    }
    puts("Lead articulation and isolated lead/drone DSP pass on both drone paths");
    return 0;
}
