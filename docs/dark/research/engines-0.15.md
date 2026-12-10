# The 0.15 drone engines, as built

ALGORITHM positions 33–64 select one of 32 drone engines. This file records what each engine models, how it is built and how its distinctness was measured, so future scenes can be written for a particular engine. Player-facing descriptions are in [DRONE-ENGINES.md](../DRONE-ENGINES.md). Instrument studies are in the sibling files, and every URL is in [sources.md](sources.md).

All DSP is original code. Lineages name the instrument behaviour studied; no engine claims to reproduce a hardware product.

## Architecture

- **Where engines sit:** an engine replaces the drone *source* only: the legacy chord banks (ten voices) or the six Solar pairs. Scores, envelopes, Drone Layers, the room and the echo keep running. An adapter hands the engine a voice list (Hz, level, pan) every block (`dark_engines.h`, `dk_ctx_t`).
- **Rate:** engines synthesise at 22.05 kHz and are upsampled. The shared room and echo restore air.
- **Level follower:** engines always work with the loudest voice at 0.5, so saturation, folding and feedback sound the same at any volume. The output is scaled back (rise 30 ms, fall 4 s).
- **Analog output bus** (`dark_engines_impl.h`): DC block, 4-pole high-pass at 24 Hz, mid/side bass management (side high-passed four times at 120 Hz), soft output saturation, then a post-bus loudness trim that never changes character.
- **Floor:** a warm sine under the lowest voice, folded below 110 Hz, at a per-engine level. It is reseeded per scene, so recall sounds like recall.
- **Memory:** one 2,408-byte state arena, shared with the legacy Strings ensemble line. That line is never reached while an engine plays, and choosing or leaving an engine clears the arena (tested). Delay lines are int16, or int8 for the tape loop.
- **Toolkit** (`dark_engine_kit.h`): PolyBLEP saw and pulse, triangle, relaxation saw, saturating TPT SVF, transistor ladder, unity-peak resonator, Korg35-style filter, vactrol and 292-style LPG (70 Hz–7 kHz), Buchla 259 folder with first-order ADAA (DAFx-17 constants), Ornstein–Uhlenbeck drift, component tolerances, and int16 delay taps of any length.

## Bank V: Soviet iron (33–40)

| # | Engine | Lineage | Method |
| --- | --- | --- | --- |
| 33 | Negistor Choir | ELTA SOLAR 42 negistor voices | Five relaxation saws per voice (two low, one mid, two high) with tolerances and period jitter. Tension past half acts as VOLT: the cluster closes and each saw frequency-modulates the next |
| 34 | Srapa Siren | SOLAR Papa Srapa | A Schmitt-trigger modulator and tone per voice cycling continuous/FM/AM/AM+FM, with a 3–8 semitone wail, noise, and a gritty band-pass |
| 35 | Organism | SOMA LYRA-8 | Paired organ voices, triangle to square with Grit, in a closed FM loop. Each voice's envelope scales its FM, and low voices are more sensitive (capped) |
| 36 | Standing Wave | LYRA-8 modulated delay | Two cross-fed delay lines tuned to the chord, with loop-delay compensation, held at self-oscillation and softly excited |
| 37 | Iron Throat | Polivoks / SOLAR filter | Saw plus a pulse an octave down into a clipping, slewing 12 dB integrator filter with a looped breathing envelope |
| 38 | Rungler | Benjolin | Two triangles, an 8-step shift register and a 3-bit DAC feeding both pitches. Quantised to the chord at low Tension, raw above |
| 39 | Twin Scream | Korg MS-20 | Saw plus ring-modulated pulse into a high-pass and a low-pass peak, each with diode feedback, both driven near self-oscillation |
| 40 | Ring Matrix | EMS VCS3 / SOMA Enner | Ring products between neighbouring voices, trapezoid noise swells, a diode ladder and a short spring tank |

## Bank VI: West coast and undertone (41–48)

| # | Engine | Lineage | Method |
| --- | --- | --- | --- |
| 41 | Mixtur | Trautonium | A neon relaxation saw plus subharmonic dividers (undertone minor) through two resonant formants crossfaded slowly |
| 42 | Undertow | Divide-down / undertone series | Two drifting VCOs, each with two flip-flop subharmonics (threshold 32 Hz), through a 24 dB ladder |
| 43 | Timbre Fold | Buchla 259 | A sine/triangle complex oscillator with FM into the five-cell folder (ADAA) and a 1.33 kHz tone pole, with the fold slowly swept |
| 44 | Vactrol Rite | Buchla 292 LPG | A sine with an FM modulator a fifth up into a nearly closed 292-style gate. A 4 ms strike produces the vactrol "thwak", and ritual double strikes add a softer answer 180–320 ms later. The FM brightens as the gate opens |
| 45 | Sideband | Make Noise 0-Coast / Strega | Through-zero linear FM, folding and multiplication, and an agitation feedback delay |
| 46 | Dusk Brass | Yamaha CS-80 | Two layers per voice: a saw and a pulse whose width is modulated (PWM). Each passes a high-pass then a resonant low-pass whose brilliance swells from 2× to 14× the note. A slow ring-mod sweep, a three-phase ensemble and a large room complete it |
| 47 | Vector Wraith | PPG Wave / vector synthesis | A 16-wave band-limited formant table (`tools/gen_wraith_table.py`) scanned in audible steps with 6 ms crossfades, on a Lissajous orbit (23 s × 37 s) that also opens a 24 dB ladder |
| 48 | Still Partials | ARP 2500 practice | Three pure partials per voice, each with a near-unison partner, beating at 0.05–0.5 Hz rates that themselves drift over 40 s, through a gentle valve. Recursive phasor oscillators keep the sines pure |

## Bank VII: Resonant bodies (49–56)

| # | Engine | Lineage | Method |
| --- | --- | --- | --- |
| 49 | Jawari | Tanpura | Four strings (Pa, Sa, Sa, low Sa) plucked in turn. Each string loop has an amplitude-dependent bridge clipper, and a formant creeps upward. Sa folds into 118–236 Hz |
| 50 | Bowl Beat | Singing bowls | Sparse partials, each a near-degenerate resonator pair, driven by a slow friction exciter |
| 51 | Tam-tam Bloom | Bowed tam-tam | A dense inharmonic resonator bank swelled by low-passed noise |
| 52 | Ash Organ | Pipe organ, Tim Hecker | Divide-down 8′, 4′, 2⅔′, 2′ and a broken mixture (Chebyshev harmonics from one phase), wind, chiff, and tape/valve scorch with surges |
| 53 | Kargyraa | Throat singing | Period-doubled glottal pulses, vowel formants, and a whistle stepping through harmonics 6–13 |
| 54 | Earth Pipe | Didgeridoo | Lip-buzz pulses into odd tube resonances, with vowel sweeps and a circular-breathing cycle |
| 55 | Spectral Bank | 4ms SMR, Kammarheit | Six scale-tuned resonant bands under a rotating spotlight |
| 56 | Sympathetic | Sitar tarab strings | Six comb strings tuned high to the chord and its undertone, excited only by the bed's own bleed |

## Bank VIII: Industrial and cosmic (57–64)

| # | Engine | Lineage | Method |
| --- | --- | --- | --- |
| 57 | Transformer | Mains hum | A rectified harmonic series locked to the root, magnetostriction buzz and flickering contacts |
| 58 | Ventilation | Lustmord, machinery | Filtered noise through a rotating comb, with a sub pulse at blade-pass rate tuned to the chord |
| 59 | Iron Bells | Trautonium bells, two-operator FM | Inharmonic bells struck rarely through a spring-like tail |
| 60 | Shortwave | Numbers stations | Heterodyne whistles drifting onto scale notes, AM fades, carrier buzz and static |
| 61 | Risset Descent | Shepard–Risset | Octave-spaced partials under a fixed spectral window, stepping through chord pitch classes at low Tension and gliding above 0.6 |
| 62 | Disintegration | William Basinski | The bed written into a 0.61 s int8 tape loop (3.675 kHz) that sheds, drops out and wows. Two heads half a loop apart share their bass |
| 63 | Grain Cathedral | Granular freeze | Hann grains (18–48 ms) from a frozen buffer of the bed, pitched to chord tones and diffused |
| 64 | Seismic | Sub-bass pressure | A 30–45 Hz pedal with missing-fundamental support, tectonic swells and distant impacts |

## Research added during tuning (December 2026)

- **Buchla 292 "bongo":** the pluck comes from a vactrol struck by a fast transient. The classic sound depends on a harmonically rich source (FM, folding) more than on resonance. This led to Vactrol Rite's FM source, 4 ms strike and nearly closed resting gate.
- **CS-80 brass:** each voice is two complete one-oscillator synths with high-pass and low-pass in series. The sound relies on brilliance movement, PWM and a large reverb. This led to Dusk Brass's PWM layer, resonant brilliance and room send of 1.5.
- **PPG Wave:** stepped wavetable scanning is a known, audible trait, and the SSM filter warms the digital table. This led to Vector Wraith's stepped scan with short crossfades into a ladder.

## How distinctness was measured

`tools/engine_survey.py` renders the drone alone (`DARK_MUTE=62`) for 30 s on scenes 5, 40, 63 and 70. It describes each render with frame-level timbre features: MFCC mean and spread, spectral flux, flatness and the modulation spectrum. For every pair it computes **d′ = distance between the two ÷ the mean distance each moves during its own render**. Every engine pair, and every engine against positions 1–32, must reach d′ ≥ 1.0. In other words, two engines differ more than either changes over time.

Results at release (`evidence/dark/engines-0.15/survey.json`):

- **Distinct:** lowest d′ 1.14 (Iron Bells / Disintegration), then Ash Organ / Sideband 1.17 and Srapa Siren / Spectral Bank 1.19.
- **Loudness:** A-weighted, within 0.02 dB of the median of positions 1–32 on every scene.
- **Bass:** side/mid below 120 Hz of −8.2 dB or lower for every engine, against −0.3 dB for the originals. Energy below 30 Hz stays under −17 dB of the band below 400 Hz.
- **Alive:** over 60 s every engine drifts by more than 1.9 cents and never repeats exactly (highest repeat correlation 0.67, Seismic).

## Writing scenes for an engine

- Engines read the scene's notes, so the score decides the register. Bass-heavy engines (Seismic, Undertow, Transformer) want scores that keep their lowest note above about 40 Hz. The floor and the 24 Hz high-pass take care of the rest.
- Strike-based engines (Vactrol Rite, Iron Bells, Jawari) breathe with Activity. Give them sparse scores.
- Self-oscillating engines (Standing Wave, Twin Scream, Organism) answer level changes. Scores with slow envelopes show them best.
