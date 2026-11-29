# LIRA-8 algorithm study for FM1 Dark

This is a direct reading of Pure Data objects **and their `#X connect` graph**, not a description inferred from the README or hardware marketing. Source: MikeMorenoDSP/LIRA-8, checked-out revision `6a6b6cbc3359a20d7741c9270c7690ab6b21c92a`, in `../references/lira-8` relative to the FM1 Dark repository. The canonical files studied here are in `LIRA-8_Pd_Standalone/`; other packaged versions were located but are not assumed identical. All line numbers below are physical file lines at that revision. Pd object indices are local to the named canvas, zero based; nested canvases count as one parent object at their `restore` line.

**Status:** observations marked Source are directly visible in the patch. Sonic consequences marked Inference have not been confirmed by running/listening to Pure Data. Adaptations are proposals for original C implementation; writing this study does not implement them. The existing FM1 Dark texture read during this study has four wandering additive partials, one coupled phase-modulation strand and three shared breath resonances in `firmware/src/dsp/dark_texture.h`. It already uses half-rate synthesis. This study does not establish which proposals a later patch has implemented, and does not claim an eight-oscillator hardware clone.

## License and attribution

Source: `License.txt:1–17` identifies Miguel Moreno and permits source/binary redistribution with modification under the “Standard Improved BSD License.” Derived source must retain the copyright notice, conditions and disclaimer; binary distributions must reproduce them in documentation/materials. The author's name cannot endorse/promote a derived product without prior written permission. The disclaimer occupies `License.txt:19–30`.

If copying or translating patch structure/expressions into a derivative implementation, preserve the full upstream notice in the project's third-party notices and satisfy source/binary distribution conditions. An original implementation of general synthesis techniques can be described as informed by this study; do not label copied/transliterated code original. No third-party source code or sound data is copied into C by this document. `os.triangle~.pd:76–79,170` also credits PolyBLEP/heavylib/pd-externals references; audit their separate licenses before importing implementation from those projects. This study only reads the local LIRA patch.

## Overall graph: feedback crosses the effects boundary

Source: `_LIRA-8.pd:443,540–546` instantiates four **two-oscillator** `lira.voice` units, pairs 12, 34, 56 and 78. The final connections at `:1138–1171` sum the pair outputs into object 224 (`*~ 0.166667`, `:1112`), then delay (197), master output (186), outlet (211). Inspect exact connections by object number, since GUI declaration ordering is unrelated to signal ordering.

Signal flow:

```text
four pair outputs → sum / 6 → dual modulated delay → master drive/mix/limiter → volume → outlet
     ↓ pair buses                                   ↓ pre-volume, 3 Hz HP
     └──── switchable pair-source FM routing ←────── total-feedback bus
```

The pair buses are `lira.voice.pd:151,153`, with parent connections `6→61→59`: pair sum → 3 Hz highpass → `s~ $1-del-$2$3`. Despite the bus name `del`, these are oscillator-pair modulation buses, not the large delay buffers. The master total-feedback tap is `_LIRA-8.pd:479–489`, connections `34→44→35`: final `ma.tanh~` → `hip~ 3` → `s~ $0-total-feedback`. Output volume multiplication (object 3) is on a separate branch. Lowering volume therefore does not reduce the internal feedback strength.

Inference: this makes effects part of the instrument's excitation dynamics. Merely layering a rich oscillator under a plate cannot reproduce the topology: changing delay time, feedback or drive can change future oscillator modulation.

## Pair voices: frequency-relative FM and spectral morph

Source: `abs/lira.voice.pd:26–43` maps normalized MOD amount `u` to `2*u^4`, smoothed by `line~` over 23.22 ms. Parent connections `15→14`, `12→14.right`, `14→11.right`, `14→13.left`, `23→33`, `24→34`, `33→11.left`, `34→13.right`, `11→0`, `13→7`, and `33→0`, `34→7` show this route:

```text
one common mod-source × MOD-depth × current tuned frequency
                  + current tuned frequency → oscillator frequency inlet
```

Both members of a pair receive the same source, each multiplied by its own current frequency. The tuned frequency itself has common proportional vibrato: `:89–107,148`, connections `29→31→56`, `56→35.right/36.right`, `23→35`, `24→36`, `35→33.right`, `36→34.right`. Vibrato rate is one seeded random draw per pair in 0.5–3.5 Hz; vibrato frequency deviation is scaled by 0.005, and a separate pulse-width deviation by 0.025 (`31→43→oscillator inlet 1`). This is not a new random number per audio sample.

An approximate frequency expression, with `v` the pair's sine vibrato multiplied by its amount, is `f_i * (1 + 0.005*v) * (1 + 2*u^4*source)`. The modulated base frequency is also used for the FM scaling, as shown by nodes 33/34. The oscillator applies `abs~` before `phasor~`, `abs/os.triangle~.pd:273–274`, parent connections `26→27→1`. Negative frequency is reflected: this is **frequency modulation, not phase modulation or through-zero FM**. Do not map the depth number directly onto FM1's current phase index and call the algorithms equivalent.

Source: SHARP is `u^2`, smoothed 23.22 ms (`lira.voice.pd:3–15`). Oscillator outlet 0 is square-like and outlet 1 triangle-like (`os.triangle~.pd:276–277`). Voice parent connections `0→2`, `0.out1→3`, `1→2.right`, `1→19.right`, `19→3.right`, and analogous nodes 7–9, produce the complementary morph. Pulse width starts at 0.53125 (`lira.voice.pd:90`), with the small shared vibrato term added.

Source: the oscillator is not a sine plus hard square switch. `os.triangle~.pd:60–75,80–159,173–252,262–282` contains a phase accumulator, frequency/Fs, two PolyBLEP edge corrections, a phase-offset wrapped path and sample-held pulse width. Its square signal feeds a one-pole lowpass (`rlpf`, `:2–59`) at a frequency-dependent cutoff `max(f/4,100)` (`:275,282`) with subsequent gain/offset (`:278–280`). The triangle outlet is therefore a filtered pulse-derived approximation, not simply `abs(phase-0.5)`.

Inference: correlated FM and pulse-width movement makes related voices breathe together; slightly unequal tuning creates beating within that shared movement. Independent random wander is only one possible substitute and does not provide the same interaction.

## Tuning and amplitude are continuous

Source: `abs/prm.tune.pd:4–16,29–34` reads per-voice MIDI-note endpoint ranges, interpolates the tune knob across those endpoints, converts with `mtof`, multiplies by group pitch, optionally rounds to semitones, and ramps frequency over 23.22 ms. `abs/prm.pitch.pd:2–6` maps group pitch to 0.01–2.0. Endpoint table `_LIRA-8.pd:434–436` differs by voice, including 116.54, 126.24 and 131.22 endpoints; equal knob positions do not imply identical frequencies.

Source: `lira.voice.pd:44–76,115–150` uses ramp envelopes with squared amplitude and a secondary `cos~(env-0.25)/2` output. Fast mode is 100/100 ms, slow 200/8000 ms. The secondary output is actually added to the waveform path before envelope multiplication (`16.out1→4.left`, `55.out1→10.right`), rather than simply multiplied as a conventional sine-shaped envelope. Hold is squared and 23.22 ms smoothed (`_LIRA-8.pd:1085–1110`) and summed with the main envelope then limited to one. Sustained hold keeps the coupled system running between touches.

Inference: long releases and persistent excitation let beating/feedback evolve audibly; a quiet texture layer beneath sparse short notes may hide those dynamics even with a technically complex oscillator.

## FM routing: topology and leakage

Source: `abs/prm.source.pd:2–34` receives two candidate pair buses, square hyper-LFO and total-feedback bus. Every boolean selector is converted by `*0.999` then `+0.001`, yielding gain 1 or 0.001. Therefore “OFF” leaves a small residual and routing is not an exclusive mathematical zero/one mux.

The four parent instances are `_LIRA-8.pd:543–546`:

| Destination | SWITCH=0 main source | SWITCH=1 main source |
|---|---|---|
| Pair 12 | Pair 34 | Pair 78 |
| Pair 34 | Pair 12 | Pair 12 |
| Pair 56 | Pair 78 | Pair 34 |
| Pair 78 | Pair 56 | Pair 56 |

With source mode 0 the selected pair path has full gain. Mode 1 suppresses the pair and LFO/total branches to their residual gains. Mode 2 gives full gain to the hyper-LFO or total bus, chosen by TOTAL FB. The pair/source gates multiply, so some residual branches are 0.001². Exact connections: `32→7→1→28`, `31→9→1→28`, `29→12→2→28`, `30→4→2→28` in `prm.source.pd`.

Inference: SWITCH=0 forms two coupled pair groups; SWITCH=1 forms an inter-group cycle 12→34→56→78→12. Distinct feedback networks can sound substantially different even with unchanged pitch/timbre parameters.

## Hyper-LFO: deterministic compound movement

Source: `_LIRA-8.pd:547–671`. Each rate knob `u` maps through `mtof(127*u²-75)`, roughly 0.108–164.8 Hz, then 23.22 ms smoothing. `phasor~ A` drives `cos~ *1000 → clip[-1,1]`, a near-square bipolar A. A multiplies B's base rate, halves it and scales by LINK; that term is added to B's base frequency at the B phasor. Thus `rateB = baseB * (1 + 0.5*LINK*squareA)`; LINK makes B alternate between approximately half and one-and-a-half speed, rather than resetting its phase.

Source: the nested square canvas (`:578–621`) outputs either `squareA*squareB` or `(squareA+squareB)/2`, selected by ANDOR. These are bipolar multiplication and arithmetic average, not literal Boolean AND/OR. The separate delay-square bus always gets the half-sum. The triangle canvas (`:553–577`) computes each triangle as `4*abs(phase-0.5)-1` and outputs their half-sum. Parent connections `17→1` and `3→1` prove base-plus-linked-rate addition; nested connections `13→9` and `1→9` prove the half-sum.

Inference: two incommensurate rates plus rate-linking generate a repeating-but-complicated sequence of accents and direction changes. This is much cheaper than extra audio oscillators or stochastic modulation at every sample.

## Delay: self-modulated time inside controlled regeneration

Source: `_LIRA-8.pd:674–919`. Two independent 5944 ms buffers (`:686,758`) each receive input plus their own feedback, not a cross-fed ping-pong. Base delay is `1.45125 * 2^(12*u)` ms (`:677–685,729–736`), approximately 1.45–5944 ms. Each audio read goes through 1 Hz HP, 4 kHz LP, compressor, expander and a feedback multiplier before returning to its writer. Common feedback gain is `u*2^(2*u)` (`:696–705`), so its maximum is 4: this is a nonlinear regeneration system, not a stable linear delay with feedback capped below one.

Source: a second `vd~` reads each same buffer at its default read-time input; that read is halved and lowpassed at 689 Hz (`:708,757,772–775`). Delay-mod mode 0 selects these self-feedback signals; mode 1 suppresses modulation; mode 2 selects the common triangle or half-summed square LFO (`:709–728,746–756,777–782`). Each modulation depth is `10*u²` milliseconds. Delay 1's self path gates before its LP; delay 2 gates after LP. Both modulated read times are base plus modulation. Do not describe those extra reads as reading the other delay.

Source: `noise~ *0.001` is added to the common input (`:694–695,779`), enabling a small persistent excitation. Compressor settings are 2.5/2.5 ms, -12 dB threshold, ratio 5 (`:784–785`); expanders receive -60 and 5 (`:780–781`). `abs/compressor~.pd:149–191` applies gain derived from an absolute envelope follower and a final `ma.tanh~`; its follower's coefficient calculation uses -4.60517 (`:28,46`), so comments claiming a coefficient based on -1 are not the literal expression. `abs/expander~.pd:12–20` uses a 512-sample envelope window and 11 ms gain ramps. The two processed taps are averaged, attenuated by `1/max(feedbackGain,1.5)` and saturated, then dry/wet mixed (`:762–789`, connections `87→101→113→108→95`).

Inference: filtered audio controlling its own delay time supplies pitch smears and irregular resonant movement; nonlinear feedback keeps it active while filters, compression and expansion shape its noise floor. It is not equivalent to random wow on a passive echo.

## Drive: two nonlinear stages and an upstream feedback tap

Source: master canvas `_LIRA-8.pd:444–539`. Normalized DRIVE `u` becomes `3^(1+2*u)+3` dB, converted to linear gain (roughly 6–30 dB). The driven signal is HP20 → `ma.tanh~` → `x + x^31/4` → HP10 → gain compensation `1/clip(driveGain,1,4)`. Wet input also includes 0.1 of the undriven signal. Dry/wet mix is followed by another `ma.tanh~`; the total-feedback tap follows HP3 and precedes the volume. `abs/ma.tanh~.pd:2–13` clips input to [-3,3] and uses a rational tanh approximation. The high odd-power term provides extra curvature near saturation. This description records source behavior; it is not a proposal to spend cycles on `powf(x,31)` per sample.

Inference: returning this already nonlinear/effected output as FM makes GRIT and DISTANCE potentially influence oscillator behavior as well as downstream color. FM1's Niagara-derived post-drive alone does not establish this loop.

## Transfer to FM1 Dark within the current budget

Budget supplied for this task: 160 MHz / 44100 Hz, with approximately 4.5 KiB main RAM plus 10.6 KiB pool free before expansion. That is only about 3628 CPU cycles per output frame for the entire engine, not a measured available texture budget. Two LIRA-sized float buffers alone would require about 2 MiB at 44.1 kHz; they cannot be ported into this budget. Preserve the existing AISLING plate/cloud/tape delay storage and Niagara-adapted post-drive.

Proposed original-C adaptations, ordered by likely benefit per cost:

1. **Make network topology audible.** Reuse current four partial phase accumulators as two coupled pairs or a four-node ring. Store each voice's previous sample, and use bounded previous-sample pair sums to perturb frequency increments. Different ALGORITHM selections can change which pair/ring/bus drives which oscillator, not merely alter partial weights. Four held values cost 16 bytes; frequency scaling costs a few multiplies/adds per oscillator update. Exact cycle cost still needs measurement. Source-inspired, not a literal Pd translation.
2. **Use coherent compound modulation.** Two slow phase accumulators and rate-linked triangle/product/average outputs can drive detune, spectral morph and delay modulation together. Keep slow computation at block/control rate and interpolate. A small number of float states is tens of bytes; avoid trigonometric calls per sample by deriving square/triangle from phases and smoothing edges. Square rate changes can be audible clicks when applied to amplitude/pitch; retain intentional slow slews.
3. **Make Tension span stable beating to audible feedback.** Low range: close frequency pairs with slow beat-rate change. Upper range: more frequency-relative cross-modulation and a bounded portion of existing effected bus. Read a previous sample/block to ensure a causal loop, DC-block it, and soft-limit it before use. Limit oscillator frequency to the useful half-rate band. LIRA's absolute-frequency behavior and frequency scaling are evidence, not a requirement to copy its exact depth curve.
   Integration caveat: when the full dry texture block is rendered before the FX block, a post-drive hook can DC-block and bound the FX output sample by sample, then retain its final scalar for the next texture block without new buffers. That produces block-rate captured/held post-FX feedback, not LIRA's continuously audio-rate bus. Averaging the block instead removes most audio-frequency content and is closer to control feedback. Preserve inexpensive audio-rate pair-to-pair FM inside the texture loop; the post-FX scalar can bias this network. Document this distinction if implemented.
4. **Give Grit a direct spectral consequence.** Morph a low-cost dark waveform toward a richer pulse/triangle-derived component while increasing bounded cross-modulation; reuse existing drive. A harmonic blend can use existing sine lookups, avoiding a wholesale PolyBLEP port. This is an approximation with its own sound, not LIRA's oscillator. Keep enough level compensation that a timbre comparison is meaningful.
5. **Let Drift change correlation and speed.** Set detune/beat and linked-LFO depth over an audibly broad range; avoid merely raising a noise random-walk coefficient. Keep reproducible private RNG and existing scheduler independence.
6. **Reuse a filtered existing effect return for time movement only if that delay already exposes safe modulation.** Scale modulation in samples/ms, clamp the read head, and retain interpolation. No new long buffers. Any new short delay would need an explicit RAM calculation (256 mono float samples = 1024 bytes, before state/alignment), and should compete against the very small measured free main RAM.

ALGORITHM should generate coherent scenes on demand, per the current user requirement; it should not merely cycle five fixed voices. Five useful building blocks for that generator are close-pair beating, shared-source pair FM, four-node cross-FM routing, linked-LFO pulse/morph movement, and bounded effected-bus feedback. A deterministic scene seed can choose compatible ratios, topology, modulation speeds/depths, formants and effect character together, with range constraints that preserve a usable dark instrument. These are original design proposals, not implementation claims or a requirement for eight oscillators.

Validation still required after implementation: same seed and sustained notes at low/high controls, level-matched listening, modulation/tail audibility beyond a single short note, no dead zones, endpoint finite/peak checks, transition clicks, output DC, high-note aliasing and CPU/RAM measurement on the real firmware target. Compile/RMS differences alone cannot establish that Activity/Grit/Distance/Drift feel meaningfully distinct. Keep implemented source/provenance claims separate from the proposals above.

## Implemented drive calibration after this study

`firmware/src/dsp/dark_drive.h` retains its Niagara Drift attribution and DC-blocked biased rational clip. Grit now spans unity through 256x gain (48.16 dB), using `1+255*a*a`; its dry/wet mix follows the entire normalized control range. The minimum adaptive power-match ratio is 0.001, avoiding artificial gain on quiet material from the old 0.02 floor. Previous-block power estimates are adjusted conservatively when drive changes, and an interpolated matching ceiling prevents simultaneous gain/inverse-gain ramps from creating a loud transient midpoint. This adds one float of state and a shared per-frame division, with no new audio buffers. This calibration is an extension of the existing Niagara-adapted drive, not a port of LIRA's master distortion.

`tests/host/dark_drive_test.c` checks quiet 100 Hz sine harmonics, RMS matching, DC, peak bounds, silence, constant-input DC rejection and 0→100→0 Grit transitions. At input amplitude 0.005, full Grit increased measured harmonic ratio from the old 0.00881 to 0.11464 while keeping settled RMS/input at 0.991. The uncorrected 256x ramp produced a 0.541 peak during that quiet-input transition; the corrected ramp measured 0.005003. Across amplitudes 0.001–0.5, measured settled RMS/input is 0.980–0.998. These are host numerical measurements, not a substitute for level-matched audition or real-device CPU checks.

## Current macro endpoint evidence

`tools/check_dark_controls.py` renders the real DSP for 45 seconds at each macro endpoint, scene 0/variant 0, and analyzes the same 5–45 second interval. Listening files and MIDI logs are in `dist/listening-v0.6/controls/`; `evidence/dark/expanded/control-analysis.json` records measurements plus source and renderer SHA256 hashes. These samples were refreshed after the wet-return scale was reduced from 2.0 to 0.60 and negative phase wrapping was corrected.

- **Activity** changes sequencer note-on density: channels 1/3 (zero based) produce 0 versus 537 events across the full 45 seconds.
- **Grit** changes the drive and texture spectrum; the full mix rises 5.14 dB between endpoints, while the isolated drive unit preserves settled sine RMS as documented above. Full-engine loudness is therefore not evidence of isolated drive matching.
- **Distance** now changes space/color with nearly matched levels: RMS -35.67 versus -36.33 dBFS (far minus near = -0.65 dB), stereo correlation 0.830 versus 0.642, and spectral centroid 1851 versus 980 Hz. Sequence event count remains 138 at both endpoints. The earlier +10.21 dB far-end rise is superseded by these refreshed results. Continuous excitation means these renders do not measure reverb decay time.
- **Drift** changes measured spectral movement: normalized mean spectral flux 0.03687 versus 0.04294 (+16.5%), with RMS changing by -0.36 dB and unchanged sequence event count. This descriptive flux measure also includes musical-event effects; it is not an isolated modulation-speed measurement.

The intended roles are density, saturation/texture, space/color, and movement respectively. Endpoint differences and numerical safety do not establish subjective audibility or musical quality; the supplied A/B files support direct listening.
