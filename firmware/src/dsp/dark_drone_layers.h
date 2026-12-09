/* SPDX-License-Identifier: GPL-3.0-only */
/* Included after the drone renderers. No oscillator history is shared with
 * the score or keyboard, so moving a layer leaves their timing intact. */
typedef struct {
    float phase, partner, slow, slow2, pitch, amp, color, filtered, room;
    float sample, step;
    uint8_t part;
} companion_t;

static companion_t companions[EN_DRONE_LAYERS - 1];
static float main_layer_gain, main_layer_tone, main_layer_phase, main_layer_low[2], main_layer_room;

static void drone_layer_reset_voices(void)
{
    memset(companions, 0, sizeof companions);
    main_layer_gain = 1.0f;
    main_layer_tone = main_layer_phase = main_layer_room = drone_layer_room_low = 0.0f;
    main_layer_low[0] = main_layer_low[1] = 0.0f;
}

static void drone_main_layer(uint32_t n)
{
    const unsigned scene = (unsigned)voice_active.scene;
    if (scene >= EN_SOLAR_FIRST) return;
    const float level = .02f * (float)drone_layer_value(scene, 0, EN_DRONE_LEVEL);
    const float tone = .02f * (float)drone_layer_value(scene, 0, EN_DRONE_TONE) - 1.0f;
    const float motion = .02f * (float)drone_layer_value(scene, 0, EN_DRONE_MOTION) - 1.0f;
    const float dt = (float)n / EN_SR;
    const float room_goal = .0075f * (float)drone_detail_value(drone_layer_detail[drone_layer_slot(scene,0)], EN_DRONE_ROOM);
    const float room_start = main_layer_room;
    main_layer_room = amt_ramp(room_start, room_goal, dt * 9.0f, dt * 9.0f);
    const int room_on = room_start > 0.0f || main_layer_room > 0.0f;
    drone_room_extra |= room_on;
    main_layer_phase = frac1(main_layer_phase + dt * .071f);
    if (level == 1.0f && tone == 0.0f && motion == 0.0f &&
        main_layer_gain == 1.0f && main_layer_tone == 0.0f && !room_on) return;
    const float goal = level * (1.0f + .27f * motion * sine(main_layer_phase));
    const float end = amt_ramp(main_layer_gain, goal, dt * 16.0f, dt * 16.0f);
    const float shape = amt_ramp(main_layer_tone, tone, dt * 14.0f, dt * 14.0f);
    float gain = main_layer_gain, wet = main_layer_tone, l = main_layer_low[0], r = main_layer_low[1];
    const float dg = (end - gain) / (float)n, dw = (shape - wet) / (float)n;
    const float room_step = (main_layer_room - room_start) / (float)n;
    float room = room_start;
    for (uint32_t j = 0; j < n; j++) {
        l += .09f * (drl[j] - l);
        r += .09f * (drr[j] - r);
        drl[j] = gain * (drl[j] + wet * (drl[j] - l));
        drr[j] = gain * (drr[j] + wet * (drr[j] - r));
        if (room_on) {
            drone_layer_room[j] += room * (drl[j] + drr[j]);
            room += room_step;
        }
        gain += dg;
        wet += dw;
    }
    main_layer_gain = end;
    main_layer_tone = shape;
    main_layer_low[0] = l;
    main_layer_low[1] = r;
}

static int drone_companions_active(void)
{
    const unsigned scene = (unsigned)voice_active.scene;
    const unsigned first = scene >= EN_SOLAR_FIRST ? 6u : 1u;
    for (unsigned i = first; i < en_drone_layer_count(scene); i++) {
        if (en_drone_layer_get(scene, i, EN_DRONE_LEVEL) || companions[i - 1].amp > 0.0f) return 1;
    }
    return 0;
}

static inline float drone_unit_sine(float phase)
{
    const float position = phase * SN;
    const unsigned index = (unsigned)position;
    const float lo = sint[index];
    return lo + (sint[index+1u] - lo) * (position - (float)index);
}

enum { BED_SUB, BED_HALO, BED_REED, BED_FIFTH };
static void drone_companions(uint32_t n)
{
    const unsigned scene = (unsigned)voice_active.scene;
    const int solar = solar_active();
    const unsigned first = solar ? 6u : 1u;
    const unsigned count = en_drone_layer_count(scene);
    const float dt = (float)n / EN_SR;
    const float master = solar && !par[P_CHORD] ? .22f + .78f * dark_activity : chord_vol;
    const int playing = en_playing && !(mutes & EN_M_CHORD) && (!solar || !solar_quiet);
    for (unsigned i = first; i < count; i++) {
        static const uint8_t roles[3][4] = {
            {BED_SUB,BED_HALO}, {BED_SUB,BED_REED,BED_FIFTH}, {BED_SUB,BED_FIFTH,BED_REED,BED_HALO}
        };
        static const float gains[] = {.088f,.048f,.051f,.055f};
        static const float pans[] = {0.0f,.32f,-.31f,.20f};
        static const int intervals[] = {-12,24,12,7};
        const unsigned role = solar ? (i == 6u ? BED_SUB : BED_HALO) : roles[DARK_SCENES[scene].family][i - 1u];
        companion_t *v = &companions[i - 1u];
        const unsigned level = drone_layer_value(scene, i, EN_DRONE_LEVEL);
        if ((!playing || !level) && v->amp == 0.0f) continue;
        const float tone = .01f * (float)drone_layer_value(scene, i, EN_DRONE_TONE);
        const float motion = .01f * (float)drone_layer_value(scene, i, EN_DRONE_MOTION);
        const uint16_t detail = drone_layer_detail[drone_layer_slot(scene,i)];
        const float beat = .01f * (float)drone_detail_value(detail, EN_DRONE_BEAT);
        const float room_goal = .0075f * (float)drone_detail_value(detail, EN_DRONE_ROOM);
        const float room_end = amt_ramp(v->room, room_goal, dt * 9.0f, dt * 9.0f);
        const float room_step = (room_end - v->room) / (float)n;
        const int room_on = v->room > 0.0f || room_end > 0.0f;
        drone_room_extra |= room_on;
        const float offset = .129f * (float)i;
        if (!en_frozen) {
            v->slow = frac1(v->slow + dt * (.022f + .009f * (float)i));
            v->slow2 = frac1(v->slow2 + dt * (.077f + .0047f * (float)role));
        }
        const float long_wave = sine(v->slow + offset);
        const float wander = .63f * long_wave + .37f * sine(v->slow2 + offset);
        const float amount = motion * (.55f + .75f * .01f * (float)par[P_DDRIFT]);
        int interval = intervals[role];
        if (role == BED_FIFTH && !(pool & (1u << 7))) interval = steps[en_deg_of(pool, 7)];
        int note = (solar ? solar_program->base_note : 36) + par[P_ROOT] + interval;
        if (note < 29) note += 12;
        const float pitch = mtof((float)note) / EN_SR;
        v->pitch += (pitch - v->pitch) * (v->pitch ? fm_minf(dt * 3.0f, 1.0f) : 1.0f);
        const float increment = v->pitch * (1.0f + wander * amount * (role == BED_SUB ? .0005f : .0037f));
        const float offset_hz = role == BED_SUB ? .09f : .17f + .09f * (float)(active_voicing & 7u);
        const float partner_step = increment + (offset_hz * (1.0f + .32f * amount * long_wave) +
            (role == BED_SUB ? .90f : 2.9f) * beat * beat) / EN_SR;
        float volume = (float)level * .01f;
        const float target = playing ? volume * volume * gains[role] * master *
            (1.0f + amount * wander * (role == BED_SUB ? .10f : .38f)) : 0.0f;
        const float end = amt_ramp(v->amp, target, dt * .19f, dt * .22f);
        const float da = (end - v->amp) / (float)n;
        const float cut = (role == BED_SUB ? 190.0f : 460.0f) * fm_exp2f(3.4f * tone + .34f * amount * wander);
        const float color = 1.0f - fm_expf(-4.0f * FM_TWO_PI * cut / EN_SR);
        const float color_end = v->color + (color - v->color) * fm_minf(dt * 12.0f, 1.0f);
        const float dc = (color_end - v->color) / (float)n;
        const float pan = pans[role] + .13f * (role != BED_SUB) * amount * wander;
        const float l = fm_sqrtf(.5f * (1.0f - pan)), r = fm_sqrtf(.5f * (1.0f + pan));
        const float harmonic = (.10f + .42f * tone) * (role == BED_SUB ? .34f : 1.0f);
        float phase = v->phase, partner = v->partner, amp = v->amp, c = v->color, y = v->filtered, room = v->room;
        float sample = v->sample, step = v->step;
        unsigned part = v->part;
        for (uint32_t j = 0; j < n; j++) {
            /* The highest companion harmonic stays well below the reduced
             * Nyquist frequency. Interpolate between its control samples. */
            if (!part) {
                const float a = drone_unit_sine(phase), b = drone_unit_sine(partner);
                const float h = role == BED_REED ? a * (3.0f - 4.0f * a * a) : 1.0f - 2.0f * a * a;
                const float wave = .68f * a + .32f * b + harmonic * h;
                y += c * (wave - y);
                step = .25f * (y - sample);
                phase += 4.0f * increment;
                partner += 4.0f * partner_step;
                if (phase >= 1.0f) phase -= 1.0f;
                if (partner >= 1.0f) partner -= 1.0f;
            }
            const float heard = sample * amp;
            drl[j] += l * heard;
            drr[j] += r * heard;
            if (room_on) {
                drone_layer_room[j] += (l + r) * heard * room;
                room += room_step;
            }
            sample += step;
            part = (part + 1u) & 3u;
            amp += da;
            c += dc;
        }
        v->phase = phase;
        v->partner = partner;
        v->amp = end;
        v->color = color_end;
        v->filtered = y;
        v->room = room_end;
        v->sample = sample;
        v->step = step;
        v->part = (uint8_t)part;
    }
}
