/* SPDX-License-Identifier: GPL-3.0-only
 * Six free-running pairs. The score and its dice belong to the source. Lead and
 * pulse events still go through AISLING's scheduler and the shared mix buses.
 */
#ifndef FM1_DARK_SOLAR_H
#define FM1_DARK_SOLAR_H
typedef struct {
    float phase[3], dt[3], left, right, mix, width, color, tone, motion, destination;
    float hz, tuning, product_dc, previous_tone, room;
    int note;
    uint32_t motion_left;
    uint8_t a, b, half;
} solar_pair_t;
static solar_pair_t solar_pairs[6];
static uint32_t solar_rng, solar_late_end;
static float solar_filter[2][2], solar_cut, solar_damping, solar_meter, solar_room, solar_band;

static void solar_reset(void)
{
    memset(solar_pairs, 0, sizeof solar_pairs);
    memset(solar_filter, 0, sizeof solar_filter);
    solar_seconds = solar_frames = solar_late_voice = solar_air_due = solar_phrase_rest = 0;
    solar_rewind = 0;
    solar_lead_mark = 0;
    solar_late_start = solar_program->first_return;
    solar_late_end = 0;
    solar_rng = solar_seed * 747796405u ^ (0x5c129fbdu + solar_variant);
    if (!solar_rng) solar_rng = 1;
    solar_transport = solar_meter = solar_quiet = 0;
    solar_cut = fm_clampf(1100.0f, solar_program->filter_min, solar_program->filter_max);
    solar_damping = 1.2f;
    solar_band = 0.0f;
    solar_room = 1.0f;
    const solar_palette_t *palette = solar_palette;
    for (unsigned i = 0; i < 6; i++) {
        solar_pair_t *p = &solar_pairs[i];
        p->phase[0] = (float)(variant_random(&solar_rng) >> 8) * (1.0f / 16777216.0f);
        p->phase[1] = frac1(p->phase[0] + .023f);
        p->a = solar_program->roles[i].a;
        p->b = palette->b[i];
        p->mix = palette->mix[i];
        p->width = palette->width;
        en_solar_level[i] = 0;
    }
}

static void solar_clock(uint32_t n)
{
    solar_frames += n;
    if (solar_frames >= 44100u) {
        solar_frames -= 44100u;
        solar_seconds++;
        if (solar_program->return_count && solar_seconds == solar_late_start) {
            /* Store bank + 1 so any bank, including zero, can return. */
            unsigned slot = variant_random(&solar_rng) % solar_program->return_count;
            solar_late_voice = solar_program->return_banks[slot] + 1;
            solar_late_end = solar_seconds + 10u + variant_random(&solar_rng) % 11u;
        } else if (solar_late_voice && solar_seconds == solar_late_end) {
            solar_late_voice = 0;
            solar_late_start = solar_seconds + 10u + (uint32_t)(20.0f * (1.0f - dark_activity))
                             + variant_random(&solar_rng) % 19u;
        }
    }
}
static float solar_window(float age, float span, float attack, float release)
{
    float e = fm_clampf(fm_minf(age / attack, (span - age) / release), 0.0f, 1.0f);
    return e * e * (3.0f - 2.0f * e);
}

static float solar_score(unsigned i, float t, int *interval)
{
    const solar_role_t *r = &solar_program->roles[i];
    if (r->attack) return fo_ease(fm_clampf((t - r->onset) / r->attack, 0.0f, 1.0f));
    float shift = solar_variant ? (float)((int)((solar_variant * (i + 1)) % 9u) - 4) : 0.0f;
    for (unsigned k = 0; k < solar_program->event_count; k++) {
        const solar_event_t *e = &solar_program->events[k];
        if (e->bank != i) continue;
        *interval = e->interval;
        if (solar_seconds < solar_program->opening && t < (float)e->end + shift) {
            return solar_window(t - ((float)e->start + shift), (float)(e->end - e->start), e->attack, e->release);
        }
    }
    if (solar_late_voice == i + 1) {
        float age = (float)(solar_seconds - solar_late_start) + (float)solar_frames / EN_SR;
        return solar_window(age, (float)(solar_late_end - solar_late_start), 4, 6);
    }
    return 0.0f;
}

static uint32_t solar_lead_window(void)
{
    if (solar_seconds >= solar_program->opening)
        return solar_late_voice ? solar_late_start + 1u : 0;
    for (unsigned i = 0; i < solar_program->lead_count; i++) {
        const solar_lead_window_t *w = &solar_program->lead_windows[i];
        if (solar_seconds >= w->start && solar_seconds < w->end) return w->start + 1u;
    }
    return 0;
}

static inline float solar_wave(unsigned shape, float phase, float dt, float width)
{
    if (shape == SOL_SINE) return sine(phase);
    /* The rising saw's fundamental has the opposite polarity to sine. */
    if (shape == SOL_SAW) return -blep_saw(phase, dt);
    return .82f * blep_pulse(frac1(phase + .75f - .5f * width), dt, width);
}

static void solar_pair(unsigned i, uint32_t n, unsigned period, float spacing, float t, float grit,
                       float drift, float tension, float source_level)
{
    const solar_role_t *r = &solar_program->roles[i];
    solar_pair_t *p = &solar_pairs[i];
    const unsigned scene = (unsigned)voice_active.scene;
    const unsigned level = drone_layer_value(scene, i, EN_DRONE_LEVEL);
    const int tone = (int)drone_layer_value(scene, i, EN_DRONE_TONE) - 50;
    const int motion = (int)drone_layer_value(scene, i, EN_DRONE_MOTION) - 50;
    const uint16_t detail = drone_layer_detail[drone_layer_slot(scene,i)];
    const float beat_edit = .01f * (float)drone_detail_value(detail, EN_DRONE_BEAT);
    const float room_goal = .0075f * (float)drone_detail_value(detail, EN_DRONE_ROOM);
    const dark_voicing_t *voice = &DARK_VOICINGS[active_voicing & 7u];
    const dark_treatment_t *treatment = &DARK_TREATMENTS[active_voicing >> 3];
    int interval = r->interval;
    float env = solar_score(i, t, &interval);
    if (level > 50 && !r->attack) env = fm_maxf(env, .010f * (float)(level - 50));
    if (motion) drift = fm_clampf(drift * (1.0f + .018f * (float)motion) + .007f * (float)motion, 0.0f, 1.6f);
    if (r->dry && interval == r->dry_interval) solar_room = fm_minf(solar_room, 1.0f - env);
    float beat = interval == r->interval ? r->beat * (1.0f + 1.4f * (drift - .38f)) : 0.0f;
    /* The first voicing keeps the scored beat. Other voicings can detune the pedal. */
    if (solar_variant)
        beat = (beat + .08f * (float)(1u + i % 3u)) * voice->beat * treatment->beat + drift * .18f * p->motion;
    if (solar_variant & r->octave_mask) interval += 12;
    int pc = interval % 12;
    if (pc < 0) pc += 12;
    int octave = interval - pc;
    if (!(pool & (1u << pc))) pc = steps[en_deg_of(pool, pc)];
    int note = pt_cl(solar_program->base_note + par[P_ROOT] + octave + pc, 0, 127);
    float tuning = tunefac * divefac;
    if (p->note != note || p->tuning != tuning) {
        p->note = note;
        p->tuning = tuning;
        p->hz = mtof((float)note);
    }
    float dt = (float)n * spacing * (1.0f / EN_SR);
    const uint32_t frames = (uint32_t)((float)n * spacing + .5f);
    if (en_playing && !en_frozen) {
        if (p->motion_left <= frames) {
            p->destination = (float)(variant_random(&solar_rng) >> 8) * (2.0f / 16777216.0f) - 1.0f;
            p->motion_left = 44100u * (solar_program->motion_min + variant_random(&solar_rng) % (solar_program->motion_spread + 1u));
        } else p->motion_left -= frames;
        p->motion += (p->destination - p->motion) * dt * .22f;
    }
    beat += fm_minf(3.0f, p->hz * (.006f + .001f * (float)(i % 3u))) * drone_sculpt.detune;
    beat += (i < 2 ? 1.10f : 2.65f) * beat_edit * beat_edit;
    float target_a = (p->hz - .5f * beat) * (1.0f / EN_SR);
    float target_b = (p->hz + .5f * beat) * (1.0f / EN_SR);
    if (solar_program->topology != SOL_CLASSIC) {
        /* Small independent VCO wander in the companion voice. Keep the pedal
         * steady and let the layers above it move farther. */
        const float spread = i < 2 ? .0012f : .0034f;
        target_b += target_b * spread * drift * p->motion;
    }
    float unison_beat = r->beat > .02f ? r->beat * 1.27f : .12f + .025f * (float)(i % 3u);
    float target_c = (p->hz + unison_beat * (1.0f + .35f * drift)) * (1.0f / EN_SR);
    float pitch_slew = p->left || p->right ? fm_minf(dt * 4.0f, 1.0f) : 1.0f;
    float da = spacing * (p->dt[0] += (target_a - p->dt[0]) * pitch_slew);
    float db = spacing * (p->dt[1] += (target_b - p->dt[1]) * pitch_slew);
    float dc = spacing * (p->dt[2] += (target_c - p->dt[2]) * pitch_slew);
    const solar_palette_t *palette = solar_palette;
    static const unsigned shapes[] = {SOL_SINE, SOL_SAW, SOL_PULSE};
    unsigned b = i < 4 ? shapes[voice->wave] : palette->b[i];
    float left = p->left, right = p->right;
    float edge = grit + .42f * dark_texture_lfo + .4f * tension;
    float base_mix = i < 4 ? voice->weight : palette->mix[i];
    float mix = fm_clampf(base_mix + (p->a == b ? .08f : .38f) * edge, .04f, .92f);
    if (p->a != r->a) {
        /* Carry B while a new program replaces its primary waveform. */
        if (p->mix > .9999f || (!left && !right)) p->a = r->a;
        else mix = 1;
    } else if (p->b != b) {
        /* Carry the fundamental on A while B changes color at zero weight. */
        if (p->mix < .0001f || (!left && !right)) p->b = (uint8_t)b;
        else mix = 0;
    }
    float pan = r->pan;
    if (!r->attack) pan += .18f * drift * p->motion + .22f * dark_pan;
    pan = fm_clampf(pan, -1.0f, 1.0f);
    float body = 1.0f + drift * p->motion * (r->attack ? .042f : .22f);
    if (!r->attack) body *= (.78f + .67f * dark_activity) * (1.0f + .45f * tension);
    float gain = fm_minf(r->level * env * source_level * body * palette->trim * voice->trim, solar_program->max_gain);
    if (level != 50) gain *= level <= 50 ? .02f * (float)level : 1.0f + .01f * (float)(level - 50);
    float gl = gain * fm_sqrtf(.5f * (1.0f - pan)), gr = gain * fm_sqrtf(.5f * (1.0f + pan));
    float inv = 1.0f / (float)n;
    float slew = fm_minf(dt * 20.0f, 1.0f);
    const float old_room = p->room;
    p->room = amt_ramp(old_room, room_goal, dt * 9.0f, dt * 9.0f);
    const float room_step = (p->room - old_room) * inv;
    float dl = (gl - left) * slew * inv, dr = (gr - right) * slew * inv;
    float weight = p->mix, dw = (mix - weight) * slew * inv;
    float width = p->width;
    float dwidth = (fm_clampf(voice->width + treatment->width + .11f * edge + .06f * drift * p->motion, .18f, .50f) - width) * slew * inv;
    float cutoff = r->cutoff;
    if (r->shade_span) cutoff -= r->shade_hz * fm_clampf((t - r->shade_start) / r->shade_span, 0.0f, 1.0f);
    cutoff *= voice->cut * treatment->cut * fm_clampf(1.0f + .8f * edge + .25f * drift * p->motion, .4f, 2.5f);
    if (tone) cutoff *= fm_exp2f((float)tone * .036f);
    const unsigned topology = solar_program->topology;
    const int reduced = topology != SOL_CLASSIC && period < 4u;
    /* Holding many otherwise intermittent voices is the peak case. Keep
     * the scored pedal at its normal rate and interpolate the upper voices. */
    const int quarter = period == 1u && reduced && i >= 2u && level > 50u;
    const unsigned stride = quarter ? 4u : reduced ? 2u : 1u;
    const float rate = EN_SR / ((float)stride * spacing);
    float pole = 1.0f - fm_expf(-FM_TWO_PI * cutoff / rate);
    p->color += (pole - p->color) * slew;
    float aphase = p->phase[0], bphase = p->phase[1], cphase = p->phase[2];
    if (active_engine >= 0) {
        /* (0.15) An engine voices this pair: keep its score, envelope, pan and room. */
        p->left = left + (gl - left) * slew;
        p->right = right + (gr - right) * slew;
        p->mix = mix;
        p->width = width + (float)n * dwidth;
        dk_voice_t *o = &dk_ctx.v[i];
        o->hz = p->hz;
        o->amp = p->left + p->right;
        o->pan = dk_pan_of(p->left, p->right);
        dk_room_mix += p->room * o->amp;
        en_solar_level[i] = r->level > 0 ? (uint8_t)fm_clampf((p->left + p->right) / r->level * 120.0f, 0, 255) : 0;
        return;
    }
    if (gain == 0.0f && left < .000001f && right < .000001f) {
        /* Idle pairs keep time at full pitch without synthesizing inaudible waves. */
        aphase = frac1(aphase + (float)n * da);
        bphase = frac1(bphase + (float)n * db);
        cphase = frac1(cphase + (float)n * dc);
        left = right = p->tone = p->previous_tone = p->product_dc = 0.0f;
        p->half = 0;
        weight += (float)n * dw;
        width += (float)n * dwidth;
    } else {
        float tone = p->tone, previous = p->previous_tone, product_dc = p->product_dc;
        float room = old_room;
        const int room_on = old_room > 0.0f || p->room > 0.0f;
        drone_room_extra |= room_on;
        const float coupling = .11f * drone_sculpt.color;
        const float depth = fm_clampf(.23f + .52f * voice->weight + .18f * voice->band + .14f * treatment->width
                           + .30f * edge + .17f * drift * p->motion, .10f, .85f);
        const float reed_ratio = 2.0f + (float)(active_voicing & 1u);
        const float blend = i < 2 ? .32f : .54f;
        const float wave_da = (float)stride * da, wave_db = (float)stride * db;
        unsigned part = p->half & (stride - 1u);
        for (uint32_t j = 0; j < n; j++) {
            /* The three low-register engines run their oscillator/filter
             * paths on alternating samples, with linear reconstruction.
             * Phases still advance on every sample. */
            if (!part) {
                const float a = solar_wave(p->a, aphase, wave_da, width);
                const float bphase_mod = coupling > .0001f ? frac1(bphase + 1.0f + coupling * sine(aphase)) : bphase;
                const float bsample = solar_wave(p->b, bphase_mod, wave_db, width);
                float source = a + (bsample - a) * weight;
                if (topology == SOL_PRESSURE) {
                    const float pedal = p->a == SOL_SINE ? a : sine(aphase);
                    const float shaped = pedal + depth * pedal * (1.0f - pedal * pedal);
                    source += blend * (shaped - source);
                } else if (topology == SOL_REED) {
                    const float root = p->a == SOL_SINE ? a : sine(aphase);
                    const float reed = root + depth * sine(reed_ratio * aphase + .20f * bsample + .25f);
                    source += blend * (reed - source);
                } else if (topology == SOL_INTERFERENCE) {
                    const float a_sine = p->a == SOL_SINE ? a : sine(aphase);
                    const float b_sine = p->b == SOL_SINE ? bsample : sine(bphase_mod);
                    const float tied = a_sine * b_sine;
                    product_dc += .0048f * (tied - product_dc);
                    source = source * (1.0f - .13f * depth) + blend * depth * (tied - product_dc);
                } else {
                    source += solar_wave(r->a, cphase, dc, width) * r->unison * (.85f + .15f * drift);
                }
                previous = tone;
                tone += p->color * (source - tone);
            }
            const float sample = quarter ? previous + (.25f * (float)(part + 1u)) * (tone - previous) :
                reduced && !part ? .5f * (previous + tone) : tone;
            drl[j] += sample * left;
            drr[j] += sample * right;
            if (room_on) {
                drone_layer_room[j] += sample * (left + right) * room;
                room += room_step;
            }
            part = (part + 1u) & (stride - 1u);
            aphase += da;
            bphase += db;
            cphase += dc;
            if (aphase >= 1.0f) aphase -= 1.0f;
            if (bphase >= 1.0f) bphase -= 1.0f;
            if (cphase >= 1.0f) cphase -= 1.0f;
            left += dl;
            right += dr;
            weight += dw;
            width += dwidth;
        }
        p->tone = tone;
        p->previous_tone = previous;
        p->product_dc = product_dc;
        p->half = (uint8_t)part;
    }
    p->phase[0] = aphase;
    p->phase[1] = bphase;
    p->phase[2] = cphase;
    p->left = left;
    p->right = right;
    p->mix = weight;
    p->width = width;
    en_solar_level[i] = r->level > 0 ? (uint8_t)fm_clampf((left + right) / r->level * 120.0f, 0, 255) : 0;
}

static void solar_process(uint32_t n)
{
    for (uint32_t j = 0; j < n; j++) drl[j] = drr[j] = 0.0f;
    int running = en_playing && !solar_quiet;
    float dt = (float)n * (1.0f / EN_SR);
    solar_transport = amt_ramp(solar_transport, running ? 1.0f : 0.0f, dt * 4.0f, dt * 1.25f);
    if (running && !en_frozen) solar_clock(n);
    solar_meter = 0.0f;
    if (!solar_transport) {
        for (int i = 0; i < 6; i++) en_solar_level[i] = 0;
        return;
    }
    solar_room = 1.0f;
    float t = (float)(solar_seconds < solar_program->opening ? solar_seconds : solar_program->opening) + (float)solar_frames / EN_SR;
    float grit = (float)par[P_DGRIT] * .01f, drift = (float)par[P_DDRIFT] * .01f;
    float tension = (float)((int)solar_tension - 50) * .02f;
    /* Solar scenes deliberately mute FM1's MIDI drone layer (P_CHORD=0). Scale
     * the independent source from Activity so the program remains audible without
     * re-triggering the legacy two-voice drone path. */
    float source_level = par[P_CHORD] ? chord_vol : (.22f + .78f * dark_activity);
    const unsigned scene = (unsigned)voice_active.scene;
    unsigned boosted = 0;
    for (unsigned i = 0; i < 6; i++) boosted += drone_layer_value(scene, i, EN_DRONE_LEVEL) > 50u;
    /* Use one shared lower-rate mix when the intermittent voices are held
     * open together. The score and the envelopes keep their original clocks. */
    const unsigned period = active_engine >= 0 ? 1u : boosted >= 4u ? 4u : boosted >= 2u ? 2u : 1u;
    const uint32_t mixed = (n + period - 1u) / period;
    const float spacing = mixed == n ? 1.0f : (float)n / (float)mixed;
    dk_room_mix = 0.0f;
    for (unsigned i = 0; i < 6; i++) solar_pair(i, mixed, period, spacing, t, grit, drift, tension, source_level);
    if (active_engine >= 0) {
        float amp = 0.0f;
        for (unsigned i = 0; i < 6; i++) amp += dk_ctx.v[i].amp;
        dk_room_mix = amp > 1e-9f ? dk_room_mix / amp : 0.0f;
        dk_ctx.n = 6;
        dark_engine_context(mtof((float)(solar_program->base_note + par[P_ROOT])));
        dark_engine_render(&dk_ctx, drl, drr, n);
        const float gain = mutes & EN_M_CHORD ? 0.0f : solar_transport;
        const int room_on = dk_room_mix > 0.0f;
        drone_room_extra |= room_on;
        for (uint32_t j = 0; j < n; j++) {
            drl[j] *= gain;
            drr[j] *= gain;
            if (room_on) drone_layer_room[j] = dk_room_mix * (drl[j] + drr[j]);
            solar_meter = fm_maxf(solar_meter, fm_fabsf(drl[j]) + fm_fabsf(drr[j]));
        }
        return;
    }
    const dark_voicing_t *voice = &DARK_VOICINGS[active_voicing & 7u];
    const dark_treatment_t *treatment = &DARK_TREATMENTS[active_voicing >> 3];
    float target = solar_program->filter_base * voice->cut * treatment->cut * fm_exp2f(1.6f * rel(P_CCOL) + 1.4f * dark_tone_mod
                 + .68f * grit + .55f * tension - .45f * dark_distance + .6f * jn_i[FO_DRONE]);
    solar_cut += (fm_clampf(target, solar_program->filter_min, solar_program->filter_max) - solar_cut) * fm_minf(dt * 16.0f, 1.0f);
    solar_damping += (fm_clampf(voice->damping - .5f * rel(P_CRES) - .28f * tension, .4f, 2.0f) - solar_damping)
                   * fm_minf(dt * 16.0f, 1.0f);
    solar_band += (voice->band - solar_band) * fm_minf(dt * 16.0f, 1.0f);
    float c[4], bl, br, gain = mutes & EN_M_CHORD ? 0.0f : solar_transport;
    svf_coefs(c, solar_cut * spacing, solar_damping);
    const float crossfeed = solar_program->topology == SOL_CLASSIC ? 0.0f : .22f;
    for (uint32_t j = 0; j < mixed; j++) {
        float l = svf_lp(c, solar_filter[0], drl[j], &bl);
        float r = svf_lp(c, solar_filter[1], drr[j], &br);
        const float left = l + solar_band * (bl - .30f * l);
        const float right = r + solar_band * (br - .30f * r);
        const float side = crossfeed * (left - right);
        drl[j] = gain * (left - side);
        drr[j] = gain * (right + side);
        solar_meter = fm_maxf(solar_meter, fm_fabsf(drl[j]) + fm_fabsf(drr[j]));
    }
    float meter_gain = gain * (float)source_gain * (1.0f / SOURCE_FADE);
    if (drone_room_extra) for (uint32_t j = 0; j < mixed; j++) drone_layer_room[j] *= gain;
    if (mixed != n) {
        const unsigned shift = period == 4u ? 2u : 1u;
        const float step = 1.0f / (float)period;
        for (uint32_t j = n; j-- > 0;) {
            const uint32_t a = j >> shift, b = a + 1u < mixed ? a + 1u : a;
            const float blend = step * (float)(j & (period - 1u));
            drl[j] = drl[a] + blend * (drl[b] - drl[a]);
            drr[j] = drr[a] + blend * (drr[b] - drr[a]);
            if (drone_room_extra) drone_layer_room[j] = drone_layer_room[a] + blend * (drone_layer_room[b] - drone_layer_room[a]);
        }
    }
    solar_meter *= (float)source_gain * (1.0f / SOURCE_FADE);
    for (unsigned i = 0; i < 6; i++) en_solar_level[i] = (uint8_t)((float)en_solar_level[i] * meter_gain);
}
#endif
