# Dark-sounding instruments — lineage study

Instruments that dark-ambient, drone and industrial musicians reach for, and the synthesis features responsible. Sourced statements are attributed in [sources.md](sources.md). **Engineering note** marks our own synthesis knowledge, to be verified by rendering and listening.

## EMS VCS 3 / Synthi (1969)

- Three oscillators (two VCOs + one LFO), noise generator, **ring modulator**, trapezoid envelope, joystick, **voltage-controlled spring reverb**, two VCAs, pin-matrix routing. Low-pass filter (Wikipedia: 24 dB/oct, citation needed).
- Unstable tuning made it weak melodically but strong as an effects generator and processor of external sound.
- **Lustmord's first synthesizer**, bought because he wanted noise rather than imitative presets (Ableton interview). Also Pink Floyd, Eno, Tangerine Dream, **Cabaret Voltaire, Merzbow, Alva Noto, Heldon**.
- Dark signature: ring-mod metal, noise, drifting oscillators, a spring tank that rattles.

## Polivoks (Formanta, 1982–1990)

- Duophonic, two oscillators (triangle, saw, square, two pulses); LFO triangle/square/noise/S&H; **LP or BP filter**; envelopes that can **loop over AD**.
- Its filter is the basis of SOLAR 42's dual 12 dB Polivoks (see [solar-42f.md](solar-42f.md)), where resonance does not cost bass. Used in the *Doom* (2016) and *Cyberpunk 2077* scores.
- **Engineering note:** the Polivoks filter's integrators are op-amps that slew-limit and clip under resonance, so the grit grows with level. Model it as an SVF with a hard-ish clipper inside the band path and a level-dependent slew.

## Korg MS-20 (1978)

- Two VCOs (VCO2 has ring). **6 dB/oct HPF with self-oscillating "Peak" → 12 dB/oct LPF with self-oscillation** (Sound On Sound). Under self-oscillation the filters "scream and protest", leaving holes and sweeping artefacts.
- An external signal processor (pitch-to-CV, envelope follower). Pink noise; the original's VCA hiss.
- Elektronauts darkwave thread: the MS-20 and MS-10 are named for darker textures and early darkwave.
- **Engineering note:** the Korg35 feeds back through a diode-like nonlinearity, so resonance saturates into a squeal rather than a clean sine. Two Korg35s in series with independent peaks give the dual-whistle "scream".

## ARP 2600 / ARP 2500

- Three VCOs, 24 dB ladder-type LPF (4012, later 4072), VCA, **ring modulator, S&H, white/pink noise, spring reverb**. Ben Burtt's R2-D2 and *Raiders* effects; Flood used it on Nine Inch Nails' "The Becoming".
- **Éliane Radigue** made almost all her work until 2000 on an ARP 2500 and tape: minuscule changes over long spans, feedback technique.

## Yamaha CS-80 (1976/77)

- 8 voices, **two layers per voice**, each with its own panel; per voice two HPFs and two LPFs; ring modulator with Attack, Decay, Depth, Speed and Modulation controls; **polyphonic aftertouch** (speed and depth of modulation, volume, brightness); ribbon from an octave above down to sub-audio; Brilliance and Resonance levers; Initial Pitchbend "twang".
- Vangelis' main instrument from 1977, including *Blade Runner*. SOLAR 42F names *Blade Runner 2049* as an inspiration.
- **Engineering note:** the Blade Runner pad is two detuned saw/pulse layers through HPF→LPF, slowly opened by aftertouch-like swells, with slow ring-mod shimmer and a very long reverb.

## PPG Wave

- Wavetable synthesis: single-cycle waves scanned with interpolation, **digital oscillators into analog CEM 3320 / SSM 2044 24 dB VCFs and VCAs**. Users include Depeche Mode, Gary Numan, Tangerine Dream.
- Lesson: an evolving spectrum through a warm analog filter still reads as analog. Our tables must be band-limited and pass through a nonlinear low-pass.

## Buchla / West Coast (208C Music Easel, 259 timbre, 292 LPG) and Make Noise

- The 208C modulation oscillator takes FM; the Easel is "fully analog in its default configuration".
- **Buchla 259 timbre circuit** (Esqueda et al., DAFx-17): **five op-amp folding cells in parallel with a direct path** — exact constants in [analog-modeling.md](analog-modeling.md). A fixed **1.33 kHz one-pole** tone filter follows.
- **Low-pass gate** (292-style): one vactrol resistance sets both the 2-pole cutoff (about 70 Hz to 7 kHz) and the gain, so opening is brighter and louder together. An input RC network around 170 Hz gives a brief extra opening, the "pluck".
- **Make Noise 0-Coast**: triangle-core VCO → transistor low-pass gate; OVERTONE and MULTIPLY timbre circuits; "analog FM induced sidebands and harmonics" over "a single fundamental drone". **Strega** (with Alessandro Cortini): seven sources, thirteen destinations, Touch Bridges and Gateways, external processing.

## Benjolin / Rungler (Rob Hordijk)

- Two oscillators; an **8-step shift register takes data from one oscillator's square wave and its clock from the other**. The last stages drive a crude DAC, and the stepped voltage is fed back to both oscillators' pitch: "stepped havoc".
- A switch lets it run free (new data injected) or **lock and recycle the current pattern** (the high bit returns to bit 0).
- Behaviour: "short to long sputtering patterns", "pattern doublings and bifurcations". A deterministic loop, not random, but unpredictable.
- The Benjolin mixes a PWM comparator output with both oscillators into a resonant filter whose cutoff follows oscillator 2.

## Trautonium, Mixtur-Trautonium and subharmonics

- Trautonium (1930): neon-tube relaxation oscillators produce sawtooth-like waves; pitch comes from pressing a resistive wire; output passes **two parallel resonant filters** with a pedal crossfade. Oskar Sala added noise, an envelope, a **formant filter bank** and **subharmonic oscillators**.
- Mixtur-Trautonium: "a main pitch and several subharmonics, which are fractions" of the fundamental; **four waves mixed per manual**. Sala made the bird sounds for Hitchcock's *The Birds* and the Parsifal bells at Bayreuth.
- **Undertone series**: f/n. On C it gives C, F, C, A♭, F, so **its first members form a minor triad**. Acoustic instruments don't produce undertones without nonlinearity.
- Moog Subharmonicon: product page and manual unreachable during research (see sources). The design uses only the undertone facts above.

## Mutable Instruments resonators (open source)

- License: STM32 projects (Rings, Elements, Plaits, Clouds) are MIT; AVR projects are GPL-3.0; the name is trademarked, so it must never be used for derivatives. **We study behaviour only; no code is imported.**
- Rings: modal (band-pass bank), sympathetic strings (comb filters, overtones or undertones), inharmonic string (Karplus-Strong with all-pass dispersion and curved-bridge modulation, sitar/tanpura). Controls: structure, brightness, damping (under 100 ms to about 10 s), position (midpoint cancels even harmonics).
- Elements: exciters bow (scratchy friction), blow (noise flow) and strike, into a modal resonator with up to 50 modes; geometry runs plates → strings → bars/tubes → bells/bowls.
- Plaits models useful for darkness: swarm (8 enveloped saws), filtered noise, particles/dust, inharmonic string, modal resonator, formant, speech.
- Clouds: granular freeze over a buffer of up to 8 s, with position, size, pitch, density and texture (boxcar → Hann, then diffusion).

## Others

- **Erica Synths Steampipe**: "true physical modeling synthesizer", 8 voices; reviewers describe chaotic feedback loops and cinematic textures (architecture not published).
- **Bastl Softpop**: analog, two triangle-core VCOs, "∞ resonant" SVF, S&H, "strongly feedbacked"; from "chaotic dripping water pops" to "alien droning".
- **Korg/Volca FM, Digitone**: 2-op FM for gritty, "dirty" retro textures (Elektronauts).
- Elektronauts darkwave thread (dark-relevant points only): MS-20/MS-10 for darker textures; **cross-mod and ring-mod**; FM for cold metallic sounds; minor keys with filter movement; distortion for growl; white noise; organ and cathedral leads.

## Lineage → engine map (0.15)

| Lineage | Engines it informs |
| --- | --- |
| SOLAR 42 | Negistor Choir, Srapa Siren, Polivoks Throat |
| LYRA-8 / Enner | Organism, Standing Wave, Ring Matrix |
| MS-20 | Korg Scream |
| VCS3 / ARP 2600 | Ring Matrix, Radigue Partials |
| Benjolin | Rungler |
| Trautonium / undertones | Mixtur, Undertow |
| Buchla / Make Noise | Timbre Fold, Vactrol Rite, Sideband |
| CS-80 | Dusk Brass |
| PPG / vector | Vector Wraith |
| Mutable (behaviour) | Bowl Beat, Tam-tam Bloom, Sympathetic, Grain Cathedral |
