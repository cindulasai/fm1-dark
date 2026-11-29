/* SPDX-License-Identifier: GPL-3.0-only */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <amb.c>

void en_midi_out(uint32_t status, uint32_t d1, uint32_t d2)
{
    (void)status;
    (void)d1;
    (void)d2;
}

enum { FRAMES = 65536, GLIDE_START = 8820, GLIDE_LEN = 22050 };

static float osc(int kind, float phase, float dt, float width)
{
    if (kind == 0)
        return blep_saw(phase, dt);
    if (kind == 1)
        return blep_pulse(phase, dt, width);
    return sine(phase);
}

static float naive(int kind, float phase, float width)
{
    if (kind == 0)
        return 2.0f * phase - 1.0f;
    if (kind == 1)
        return phase < 1.0f - width ? -2.0f * width : 2.0f * (1.0f - width);
    return sinf(FM_TWO_PI * phase);
}

static void periodic(int kind, uint32_t bin, float width, float cutoff)
{
    float coef[4], state_a[2] = {0}, state_b[2] = {0};
    float frames[256][4];
    const float dt = (float)bin / (float)FRAMES;
    svf_coefs(coef, cutoff, 1.2f);
    for (uint32_t n = 0; n < 2 * FRAMES; n++) {
        float phase = ((float)((n * bin) & (FRAMES - 1)) + 0.5f) / (float)FRAMES;
        float a = osc(kind, phase, dt, width), b = naive(kind, phase, width), band;
        float a_lp = svf_lp(coef, state_a, a, &band), b_lp = svf_lp(coef, state_b, b, &band);
        if (n >= FRAMES) {
            float *row = frames[n & 255];
            row[0] = a;
            row[1] = b;
            row[2] = a_lp;
            row[3] = b_lp;
            if ((n & 255) == 255 && fwrite(frames, sizeof frames, 1, stdout) != 1)
                exit(1);
        }
    }
}

static void glide(int kind, float f0, float f1, float w0, float w1)
{
    float phase = 0.31921f, reset_phase = phase;
    for (int n = 0; n < (int)EN_SR; n++) {
        float mix = fm_clampf((float)(n - GLIDE_START) / (float)GLIDE_LEN, 0.0f, 1.0f);
        float dt = (f0 + (f1 - f0) * mix) / EN_SR, width = w0 + (w1 - w0) * mix;
        if (n == GLIDE_START)
            reset_phase = 0.0f;
        float row[] = {phase, dt, width, osc(kind, phase, dt, width), osc(kind, reset_phase, dt, width)};
        if (fwrite(row, sizeof row, 1, stdout) != 1)
            exit(1);
        phase += dt;
        reset_phase += dt;
        if (phase >= 1.0f)
            phase -= 1.0f;
        if (reset_phase >= 1.0f)
            reset_phase -= 1.0f;
    }
}

static double realized(float hz)
{
    const float dt = hz / EN_SR;
    float phase = 0.31921f;
    unsigned turns = 0;
    for (int n = 0; n < 60 * (int)EN_SR; n++) {
        phase += dt;
        if (phase >= 1.0f) {
            phase -= 1.0f;
            turns++;
        }
    }
    return ((double)turns + phase - (double)0.31921f) / 60.0;
}

int main(int argc, char **argv)
{
    if (argc == 4 && !strcmp(argv[1], "beat")) {
        float hz = strtof(argv[2], NULL), beat = strtof(argv[3], NULL);
        printf("%.9f %.9f\n", realized(hz), realized(hz + beat));
        return 0;
    }
    if (argc < 3)
        return 2;
    en_init();
    int kind = atoi(argv[2]);
    if (argc == 6 && !strcmp(argv[1], "periodic")) {
        periodic(kind, (uint32_t)atoi(argv[3]), strtof(argv[4], NULL), strtof(argv[5], NULL));
        return 0;
    }
    if (argc == 7 && !strcmp(argv[1], "glide")) {
        glide(kind, strtof(argv[3], NULL), strtof(argv[4], NULL), strtof(argv[5], NULL), strtof(argv[6], NULL));
        return 0;
    }
    return 2;
}
