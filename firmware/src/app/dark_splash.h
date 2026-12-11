/* SPDX-License-Identifier: GPL-3.0-only
 * (0.15.2) FM1 Dark's welcome screen, also the Firmware Hub card: a black sun in eclipse, its corona
 * igniting rose into violet among faint stars, standing drone waves beneath it, and the name.
 * Frame f of UI_SPLASH_N: the corona and waves rise, the words fade in; the last frame stays.
 * Drawn per pixel in two bands of 240 x 120 (about 10 ms a frame at 160 MHz). */
#ifndef FM1_DARK_SPLASH_H
#define FM1_DARK_SPLASH_H

#define DS_CX 120.0f                 /* the eclipse */
#define DS_CY 80.0f
#define DS_R 31.0f

static float ds_smooth(float p) { p = fm_clampf(p, 0.0f, 1.0f); return p * p * (3.0f - 2.0f * p); }

static int32_t ds_x, ds_y;            /* the pixel being shaded, for the dither */

static uint16_t ds_rgb(float r, float g, float b)
{
    /* ordered dither (4 x 4 Bayer) below the panel's 5-6-5 steps: a smooth glow, no rings */
    static const uint8_t bayer[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
    const float t = ((float)bayer[(ds_y & 3) * 4 + (ds_x & 3)] + 0.5f) * (1.0f / 16.0f) - 0.5f;
    r += 8.0f * t, g += 4.0f * t, b += 8.0f * t;
    return RGB((int)fm_clampf(r, 0.0f, 255.0f), (int)fm_clampf(g, 0.0f, 255.0f), (int)fm_clampf(b, 0.0f, 255.0f));
}

static int32_t ds_width(const felucca_font_t *f, const char *s, int32_t track)
{
    int32_t w = 0;
    for (; *s; s++)
        w += f->adv[glyph(f, (uint8_t)*s)] + track;
    return w - track;
}

static void ds_text(int32_t y, const felucca_font_t *f, const char *s, int32_t track, uint16_t c)
{
    int32_t x = (240 - ds_width(f, s, track)) / 2;
    char one[2] = {0, 0};
    for (; *s; s++) {
        one[0] = *s;
        x = cv_text(x, y, f, one, c) + track;
    }
}

/* one pixel of sky, corona and disc; light 0..1 is how far the corona has ignited */
static uint16_t ds_sky(int32_t x, int32_t y, float light)
{
    ds_x = x, ds_y = y;
    const float fy = (float)y, dx = (float)x - DS_CX, dy = fy - DS_CY;
    const float v = fm_clampf(fy * (1.0f / 150.0f), 0.0f, 1.0f);
    float r = 4.0f + 14.0f * v, g = 4.0f + 6.0f * v, b = 10.0f + 18.0f * v;   /* night into a violet dusk */
    const float d = fm_sqrtf(dx * dx + dy * dy);
    if (d < DS_R) {                  /* the disc: black, a hair of light at its rim */
        const float rim = fm_clampf((d - (DS_R - 2.5f)) * 0.4f, 0.0f, 1.0f) * light;
        return ds_rgb(3.0f + 120.0f * rim, 2.0f + 60.0f * rim, 6.0f + 60.0f * rim);
    }
    const float e = d - DS_R, up = 0.78f - 0.22f * dy / d;          /* brighter above, as if lit from behind */
    const float wisp = 1.0f + 0.18f * fm_sinf(5.0f * fm_fabsf(dx) / d + 0.9f * dy / d * 3.0f);
    const float inner = light / (1.0f + e * e * (1.0f / 9.0f));      /* the bright ring */
    const float outer = light * up * wisp / (1.0f + e * (1.0f / 14.0f)) * 0.55f;
    const float halo = light * up / (1.0f + e * e * (1.0f / 3600.0f)) * 0.22f;
    r += 255.0f * inner + 245.0f * outer + 110.0f * halo;
    g += 196.0f * inner + 120.0f * outer + 40.0f * halo;
    b += 180.0f * inner + 140.0f * outer + 150.0f * halo;
    return ds_rgb(r, g, b);
}

static void dark_splash(int f)
{
    const float p = (float)f / (float)(UI_SPLASH_N - 1);
    const float light = ds_smooth(p * 1.25f), waves = ds_smooth(p * 1.6f - 0.35f), words = ds_smooth(p * 2.0f - 0.9f);
    const uint16_t ground = RGB(9, 7, 15);
    for (int band = 0; band < 2; band++) {
        cv_begin(240, 120, ground);
        cv_oy = -120 * band;
        for (int32_t y = 120 * band; y < 120 * band + 120 && y < 150; y++)
            for (int32_t x = 0; x < 240; x++)
                cv_pset(x, y, ds_sky(x, y, light));
        for (uint32_t k = 0; k < 64u; k++) {        /* stars: fixed, a few brighter; dimmed near the corona */
            const uint32_t h = k * 2654435761u;
            const int32_t x = (int32_t)(h % 240u), y = (int32_t)((h >> 9) % 138u);
            const float dx = (float)x - DS_CX, dy = (float)y - DS_CY, d2 = dx * dx + dy * dy;
            if (d2 < 52.0f * 52.0f)
                continue;
            const float tw = (k % 7u == 0u ? 1.0f : 0.45f) * (0.55f + 0.45f * fm_sinf((float)f * 0.5f + (float)k));
            cv_pset(x, y, mix(ds_sky(x, y, light), RGB(214, 206, 236), (int)(16.0f * tw)));
        }
        for (int w = 0; w < 5; w++) {                 /* standing drone waves on the horizon */
            const float amp = (10.0f - 1.6f * (float)w) * waves, k = 0.052f + 0.017f * (float)w;
            const float y0 = 140.0f + 3.0f * (float)w, ph = 1.3f * (float)w + 0.12f * (float)f;
            const uint16_t c = mix(RGB(255, 173, 151), RGB(126, 96, 214), w * 4);
            const uint16_t line = mix(ground, c, (int)(16.0f * waves * (1.0f - 0.13f * (float)w)));
            int32_t py = 0;
            for (int32_t x = 0; x < 240; x++) {
                const float env = fm_sin_pi((float)x * (1.0f / 240.0f));
                const int32_t yy = (int32_t)(y0 + amp * env * fm_sinf(k * (float)x + ph) * (0.6f + 0.4f * fm_cosf(0.5f * ph)));
                if (x)
                    cv_line(x - 1, py, x, yy, line);
                py = yy;
            }
        }
        if (words > 0.0f) {
            const int t = (int)(16.0f * words);
            ds_text(166, &FONT_L, "FM1 DARK", 7, mix(ground, RGB(246, 236, 240), t));
            ds_text(203, &FONT_XS, "DARK AMBIENT INSTRUMENT", 3, mix(ground, RGB(255, 173, 151), t));
            if (EN_VERSION[0] != 'D')        /* (a release: its number; a development build: none) */
                ds_text(222, &FONT_XS, "V" EN_VERSION, 1, mix(ground, RGB(128, 116, 160), t));
        }
        cv_blit(0, (uint32_t)(120 * band));
    }
}
#endif
