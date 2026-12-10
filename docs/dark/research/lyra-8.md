# SOMA LYRA-8 (and Pulsar-23, Terra, Enner) — study

Primary source: *LYRA-8 User Manual* v2.0 (2020), text extracted locally from SOMA's PDF. Product pages for Pulsar-23, Terra and Enner. The earlier source-code study of the open LIRA-8 implementation is in [../LIRA-STUDY.md](../LIRA-STUDY.md). See [sources.md](sources.md).

## LYRA-8 structure

- **Eight "voices", not VCOs**: like tone generators of old electric organs; non-linear by design. Four pairs (12, 34, 56, 78) in two groups (1234, 5678).
- Voices 1–2 are bass, 3–6 mid, 7–8 sound **twice as high** as 3–6. TUNE covers "tens to thousands of hertz", finer than a semitone, with no tempered scale.
- **SHARP** (per pair) slowly morphs **triangle → square**; the shape also applies in FM.
- **Envelopes are part of the oscillators**: they affect pitch and waveform and act as a waveshaper. In FM mode a voice's influence on the FM network decays with its envelope.
- **HOLD** (per group) sets a minimum level, so voices drone continuously; touching a sensor raises a voice above the hold floor (both run in parallel). **FAST** gives a quick release and makes the pair less sensitive to HOLD.
- **MOD** (per pair) sets FM depth; maximum gives **self-oscillation of the modulation loop**. Source switch: neighbouring pair, LFO, or (with TOTAL FB) **the instrument's own output after distortion**.
- **FM structure switch**: down = two separate cross-modulation loops (one per group); up = 34→56 and 78→12, making **one closed FM loop of all eight voices**.
- **"The higher a voice is tuned, the less sensitive it is to FM. The lower range has the highest sensitivity."** Near-maximum MOD makes the chain behave like an LFO.
- **VIBRATO**: eight independent vibrato generators, a different rate for each voice.
- **TOTAL FB**: output (after delay and distortion) replaces the LFO as the modulation source, so the whole instrument, envelopes included, becomes one FM structure.

## Hyper LFO

- Two square LFOs, FREQ A and FREQ B. **OR (down): A + B summed (analogue, with a gradient); AND (up): A × B.** LINK adds soft FM, A → B.
- For delay modulation there is also a special triangle: the sum of two triangles at FREQ A and FREQ B.

## Mod delay

- Two delay lines with **cross-feedback and resonance between them**. TIME 1/2, MOD 1/2, FB, MIX.
- **SELF**: the delay time is modulated by its own output. Otherwise by the LFO (square from AND, or the twin-triangle).
- FB just past the middle self-oscillates; "with self-oscillation in full swing, the delay becomes a synth unto itself". Standing waves in the lines; changing time changes those vibrations. SELF makes the stable resonances unstable.
- Reverb-like setting: times 12–3 o'clock and different, FB 10–11 o'clock, MIX 12. Chorus-like: times near minimum.
- Lo-fi and noisy at long times; the designer considers the noise part of the instrument.

## Distortion

- Last in the chain after the delay. DRIVE and MIX. The delay can therefore drive the distortion.

## Philosophy

- No closing VCA at the end, so part of the circuit is always open. Crosstalk between all parts ("everything can modify everything and make the sound breathe"). Noise and bleed are deliberate: "destroy this purity and stability that sound dead".
- Inspired by nervous systems (non-linear loops balancing near chaos), the violin (direct tactile control), and **North Indian raga** (attention to inner states).
- Output EQ: lows boosted slightly and highs softened for live rooms.

## Pulsar-23 (product page)

- "Organismic drum machine": 4 drum channels; **4 envelopes can sustain on the drum channels, turning them into noise/drone synthesizers**.
- LFO 0.1–5000 Hz. **"Shaos"**: shift-register pseudo-random generator with 4 outputs plus S&H. CV-controlled DSP sample rate in the FX. Distortion. Body-conductivity patching.

## Terra (product page)

- 32 "complex synthesis algorithms" (names unpublished), 1–12 voices depending on the algorithm, 96 presets, microtonal tuning at **125 steps per semitone**, pitch-shifter presets. Each algorithm reads as a distinct playable voice — the model for FM1 Dark's 64 positions.

## Enner (product page)

- Signals pass through the player's skin. Four fixed filters (HPF, BPF high, BPF low, LPF), a stereo modulated delay with shared FEEDBACK and a **BIZZARE** self-modulation control, a five-voice oscillator bank with **ring outputs between neighbours (RING 12, 23, 34)**, a master generator divided by two six times (PULSE 1–6), and a piezo for acoustic feedback.

## Design lessons for FM1 Dark

1. **Pair-wise cross FM with depth that decays with each voice's own envelope**, low voices more sensitive than high ones.
2. **A delay line pushed into self-oscillation is an oscillator.** Tune its loop to the scene and let SELF modulation destabilise it.
3. **Hold floor + swells** gives a drone that still breathes.
4. **Eight independent vibrato rates**: never share one LFO across voices.
5. **Deliberate bleed**: a little of every voice leaks into its neighbours.
6. **Ring outputs between adjacent oscillators** (Enner) give metallic sidebands from a plain oscillator bank.
