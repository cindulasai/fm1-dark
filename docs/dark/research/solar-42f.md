# ELTA SOLAR 42F — manual study

Source: ELTA Music *SOLAR 42F User Manual* (file `solar42f_instruct_03_25_v9`, 28 pages, 2025), and the *SOLAR 42* manual (`solar42_instruct_01_24`). Text extracted locally from the publisher's PDFs; see [sources.md](sources.md). Paraphrased; numbers quoted from the manual.

## Identity

- "Analogue microtonal ambient drone machine and semi-modular stand-alone synthesizer". Inspired by 1920s–1950s electronic instruments, particularly Leo Theremin's *Harmonium*, and by the *Blade Runner 2049* soundtrack.
- Fully analogue audio path except the touch keyboard and the semi-digital effector. "You can create full-blown drone or ambient tracks on it without multitrack recording."
- 8 voices as separate blocks → stereo mixer (pan + volume per voice) → **dual LP/BP 12 dB Polivoks VCF** → **dual distortion** → **dual cartridge effector** → wet out L/R. Dry outs for the VCOs.

## Drone voices 1, 2, 4, 5 — "Classic SOLAR 50"

- Each voice = **5 simple sawtooth oscillators**, no V/oct. Each oscillator is a **negistor oscillator on a single transistor**.
- Oscillators 1–2 low, 3 mid, 4–5 high.
- Pitch varies slightly between voices because of capacitor and transistor tolerance; a tuned chord **drifts out of tune over time** and needs touching up — "very primitive drone oscillators".
- Each of the 5 oscillators has a **MUTE** button → chords, triads, two-note or single-oscillator voices.
- **MOD** buttons route a CV (or a **photo-sensitive detector**: ambient light changes pitch) to an oscillator. Without MOD the oscillators "run stably, without deviations".
- **VOLT knob transposes all 5 down together; past half its travel the oscillators start to modulate each other — FM.**
- Each voice has an Attack/Release envelope and VCA, triggered by push buttons or CV; the envelope output can trigger the next voice or modulate filter/effector.

## Drone voices 3, 6 — "Papa Srapa"

- Based on DIY noise synthesizers by Russian electro-shaman artist Papa Srapa (early 2000s). Imitates **sirens, bird cries, space monsters, firearm volleys, surf and wind**.
- Circuit: **two Schmitt-trigger oscillators**. One is a low-frequency **square-wave modulator** (RATE, RATE switch, CV out); the other is the audio tone (**C0 to about E7**, PITCH + RANGE switch).
- Four switch combinations: continuous drone; FM drone; AM drone; AM+FM drone. A fifth setting gives **clean noise** (pitch 0, MOD and DIVIDER max, NOISE max).
- The white noise also feeds a sample-and-hold, clocked by any LFO/modulator.

## VCO voices A, B

- Triangle-core AS3340 VCOs; 6 waveforms including two morphing ones (saw → inverted saw, sine → triangle). PWM, linear FM, lin/exp CV, octave switch, **sub-oscillator −1 octave**, sync (A), VCO A normalled to VCO B's CV (cross-mod). ADSR + HOLD (VCA always open); envelope can self-cycle as an LFO.

## Modulation

- LFO A slow, LFO B fast, square↔triangle blend, **positive-only** (to drive the red-LED photocells). Five LFOs in all, two S&H, two noise generators, three pulsers, Buchla-style **5-step sequencer** (0–5 V per step, 3/4/5 stages), joystick (±10 V), contact-mic preamp (up to 40 dB) with envelope follower and gate.

## Filter and distortion

- **Dual 12 dB Polivoks**, new stable circuit; **"you will not lose low frequencies when increasing resonance."** LP/BP switch, CV, LINK (filter 1 CV drives both). DIST (dry/distorted balance) + GAIN after the filter.

## Effector cartridges (each 3 programs, X/Y/Z controls)

| Cartridge | Programs |
| --- | --- |
| CATHEDRAL | Shimmer (oct up / oct down / decay); Oct-up delay; Space reverb |
| VIBROTREM | Tremolo; Vibrato; Chorus (each with reverb) |
| MAGIC | Pitch delay; Reverse pitch delay; Bell pitch delay |
| FILTER | Auto wah; HP/LP; Notch (two cuts + resonance) |
| TIME | Delay reverb; Delay chorus; Delay vibrato |
| VIBE | Phaser; Flanger; Resonance flanger |
| PITCH SHIFTER | SynthTaver; Octaver; Pitch harmonizer |
| SYNTEX-1 | Vibe synth; Pulse synth; Acid synth (each with sub) |
| ORCHE | Reverse delay one-shot long/short; free-run loop |
| INFINITY | **Resonance reverb** (pre-delay mod, decay); **O.D.D. oscillating dirty delay**; **Resonance delay** |
| DIGITAL | Filter DAC; LFO DAC; Envelope crusher (sample-rate crushing) |
| STRING RINGER | Synthetic ring (freq, resonance, sub); Ring mod; S&H ring mod |
| GENERATOR | FM tone (pitch 1, pitch 2, FM 2→1); Ramp; Voice (cutoff, pitch, LP/HP) |

- The left and right effector circuits differ slightly, **"creating a 'live' stereo sound"**.

## Design lessons for FM1 Dark

1. **Clusters of primitive oscillators that drift** are the core of the Solar sound. Model five free-running saws per voice with per-unit tolerance offsets and slow independent drift; never phase-lock them.
2. **Transposing down past a threshold turns into cross-FM.** A single macro can move a voice from pure chord to growling FM.
3. **Noise voices built from two Schmitt oscillators** (square modulator + square tone) with FM/AM switching cover sirens, wind and surf. Darken them with the BP filter and low pitch.
4. **Bass survives resonance** in this filter. Our resonant filters must compensate gain so the low end doesn't thin out.
5. **Stereo comes from two slightly different processing chains**, not from a stereo effect added afterwards.
