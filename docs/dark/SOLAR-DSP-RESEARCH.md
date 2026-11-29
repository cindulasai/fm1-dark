# Clean Solar-inspired drone DSP: research before implementation

Status: **research and proposed design only**. No synthesis, scene, UI or storage code was changed for this study. This document addresses an additional 16 original scenes, with a cleaner character than the current Dark bank. It does not claim a hardware circuit model, oscillator-count clone, or measured sonic match to SOLAR 42. Hardware topology details should also be checked against the original manual study maintained by the parent task.

## Primary-source facts

ELTA's [original SOLAR 42 product page](https://www.eltamusic.com/solar-42), features section, explicitly lists two volt/octave VCO voices, six drone voices, two white-noise generators, two sample-and-holds, five LFOs, a five-step sequencer, stereo panning and dual analogue 12 dB POLIVOKS filters. These are product facts, not measurements of oscillator shape, detune distribution, transfer curve, distortion or drift. The [original manual](https://www.eltamusic.com/_files/ugd/12d408_d4c9881033524945ae276dc3559589ff.pdf) is the appropriate reference for bank controls and routing. The newer [42F/42N page](https://www.eltamusic.com/solar-42f) must not silently replace this original-model specification.

The engineering goal inferred here is independently tuned, closely beating sustained sources, controllable stereo placement, slow independent movement and a modest shared two-pole filter. Clean operation is a scene-design choice; the feature list alone cannot establish an exact analog waveform or justify injected noise/distortion.

### Oscillator methods and their limits

[Välimäki, Nam, Smith and Abel, *Alias-Suppressed Oscillators Based on Differentiated Polynomial Waveforms*, IEEE TASLP 18(4), 2010](https://mac.kaist.ac.kr/pubs/ValimakiNamSmithAbel-taslp2010.pdf), DOI 10.1109/TASL.2009.2026507, is an author-hosted primary paper. It describes differentiating periodic polynomial signals to reduce the aliasing of classical waveforms, including higher-order DPW. Its strongest perceptual result concerns fourth-order DPW, not a blanket guarantee for cheap second-order DPW. The paper contrasts the high cost of generating every sine harmonic with compact oscillator methods.

**Engineering inference/proposal:** DPW2 is a useful low-cost candidate for low, slowly moving drone pitches, but not automatically a better replacement than the existing BLEP. It needs per-oscillator history and frequency-dependent normalization; very small increments and frequency changes deserve float-cancellation, DC and level tests. These are implementation risks to test, not a claim that the paper reports failure in this firmware. Start with the project's existing PolyBLEP helper; only benchmark DPW if oscillator cost remains limiting.

[Theo Niessink/Tale's own PolyBLEP implementation and documentation](https://github.com/TaleTN/JSFX/blob/main/Effects/Tale/poly_blep.jsfx-inc) supplies a primary implementation reference. It uses short polynomial corrections around discontinuities and documents frequency limits and waveform variants. Its source notice is WTFPL version 2 and names its author; importing that implementation would require preserving its notice and license accurately. No Tale code was imported for this research.

**Proposal:** retain full 44.1 kHz oscillator generation for bright new scenes. Bandlimiting must precede aliasing: a final lowpass cannot remove aliases already folded into the passband. Cheap polynomial correction is approximately bandlimited, not perfectly alias-free. Avoid audio-rate hard sync, aggressive PWM and high-index FM in the clean bank. If half-rate synthesis is evaluated, treat its 11.025 kHz Nyquist limit and interpolation images as additional quality constraints, not a free CPU optimization.

[Timoney, Lazzarini, Kleimola and Välimäki, *Examining the Oscillator Waveform Animation Effect*, DAFx-14](https://www.dafx.de/paper-archive/2014/dafx14_joseph_timoney_examining_the_oscillator_.pdf) analyzes an efficient alternative to literally adding many detuned oscillators, using an animation model with additive/FM relationships. This establishes that a thick moving spectrum need not require a one-for-one analog oscillator count. It does not establish that animation reproduces six independently tuned Solar banks.

**Proposal:** prefer actual phase-independent oscillator pairs for six distinct bank fundamentals; reserve waveform animation as an optional lower-cost thickening mode if measurements justify it. Do not replace independent chord tones with one modulated master and claim equivalent topology.

### Stable, inexpensive two-pole filtering

[Andrew Simper/Cytomic, *Solving the Continuous SVF Equations using Trapezoidal Integration and Equivalent Currents*](https://cytomic.com/files/dsp/SvfLinearTrapOptimised2.pdf) derives a linear trapezoidal state-variable filter and coefficient groupings. The author discusses bounded scaling terms, parallel arithmetic and numerical behavior; fewer written operations do not always imply faster code, so profiling remains necessary. The [2014 state-increment form](https://cytomic.com/files/dsp/SvfLinearTrapezoidalSin.pdf) is another primary reference for low-frequency coefficient behavior.

**Inference/proposal:** use one shared filter per stereo side after bank summation, instead of a new filter on every oscillator. Start with modest Q, a cutoff safely below Nyquist and slow coefficient changes. For fixed coefficients, a properly implemented linear TPT SVF with positive damping is an appropriate stable topology; this is not a proof for arbitrary rapid coefficient jumps, saturation, or every extreme input. Smooth control trajectories and verify swept/impulse behavior. A clean TPT filter is **not a POLIVOKS circuit model**. Do not add internal nonlinear feedback merely to make the name sound more analog.

## Penumbra: direct source inspection, not a replacement claim

Repository: [MadMooneyham/Penumbra](https://github.com/MadMooneyham/Penumbra), inspected revision `7c23a8a1a9fc3d2ce338f9f6400a60899870dbdd`. Exact primary paths:

- [`firmware/src/dsp/drone.h`](https://github.com/MadMooneyham/Penumbra/blob/7c23a8a1a9fc3d2ce338f9f6400a60899870dbdd/firmware/src/dsp/drone.h), lines 5–11: stacked PolyBLEP sources, one-pole voice tone, stereo bus SVFs and separate swarm processing; line 31 defines a 32-sample control stride.
- [`drone.c`](https://github.com/MadMooneyham/Penumbra/blob/7c23a8a1a9fc3d2ce338f9f6400a60899870dbdd/firmware/src/dsp/drone.c), lines 9–15: stack intervals and spread locations; 158–162 and 344–351: two slow drift phases per oscillator, with rates initialized in 0.03–0.28 Hz; 368–425: BLEP waveform synthesis and filtering; 433–466: normalization and an overload guard that fades oscillators beyond the second; 501 onward: stereo bus processing.

Those inspected files identify GPL-3.0-only. Their topology is useful engineering evidence for bank grouping and control-rate preparation. This study did not copy their source, preset tables, gain constants or overload logic. A later source adaptation must preserve applicable attribution and GPL obligations. The clean proposal below does not import Penumbra's saturating filter, wind or swarm buffers.

## Current FM1 Dark: actual integration points

Current source observations, with line locations at the research snapshot:

| Location | Existing work | Replacement opportunity for the new family |
|---|---|---|
| `amb.c:721–740` | `blep_saw` and `blep_pulse` already implement short edge corrections | Reuse existing project primitives; avoid a second imported oscillator library |
| `amb.c:742–750`, `6271–6278` | `svf_coefs` and `svf_lp` already provide the TPT SVF | Reuse two stereo states after the new bank sum |
| `amb.c:885` | `NDR=5`; two chord banks exist for transitions | Existing transitions can render ten voices; do not count only the steady bank when budgeting |
| `amb.c:6956–7076` | `render_drone` does per-voice oscillators, filters, amplitude ramps and bank transitions | Branch before these loops for Solar-family scenes |
| `amb.c:7077–7081` | `dark_texture_process` runs after the original drone | Skip this entire texture layer for the Solar branch |
| `amb.c:7083` onward | Strings/Choir ensemble reads an existing chorus buffer | Bypass this conditional work for the new branch unless a specific scene deliberately requires it |
| `amb.c:7443` and later | Drone precedes shared mix, echo/cloud/plate and master processing | Write the existing `drl/drr` arrays and retain the established bus integration |
| `amb.c:7528` onward | Master Niagara-adapted drive and distance air filtering act on the complete mix | Use clean-family default settings; do not silently retain strong Dark grit while calling the oscillator cleaner |

`dark_texture.h` currently generates four wandering partials, coupled modulation/feedback variants and three breath resonances at half rate, then blends that with the original drone. It always prepares the partial/resonator layer and runs its three resonances even when a particular alternate strand is selected. Merely setting `air=0` does not retire that arithmetic. The replacement must take an exclusive branch, rather than generate another layer and then attenuate the old one to silence.

A practical handoff must also respect the existing early return when both original banks are off. New bank envelopes/active state should determine whether the Solar branch is audible; a stale legacy flag must not accidentally silence it. Fade the old family out before retiring it or use a bounded transition plan. Rendering both full families for a long equal-power crossfade can exceed the peak CPU budget even if each family is affordable by itself.

## Proposed six-bank clean engine, pending approval

1. **Exclusive source path.** For new-family scenes, fill existing `drl/drr` from the clean engine, skip original drone voice loops and skip `dark_texture_process`. Retain shared effects, layer gains, mutes, invitation/reply and pulse lanes. Old scenes retain their existing engine.
2. **Six logical bank fundamentals.** Assign coherent chord, pedal, octave or just-interval relationships per scene. Begin with two free-running, slightly detuned saw/soft-pulse sources per bank: twelve audio oscillators total. This is an affordable-design hypothesis, not a recreation of all hardware oscillators. Evaluate three per bank only after the real 160 MHz stress test leaves margin.
3. **Beating as a separate control.** Keep one center frequency stable and detune the partner by small signed amounts; vary bank offsets asymmetrically. For illustration, at 65.4 Hz a 2-cent offset gives about 0.076 Hz separation (13.2-second beating); 8 cents gives about 0.303 Hz (3.3 seconds). These are arithmetic examples, not measured Solar tuning. Wider “more oscillators” is not the only route to motion.
4. **Stereo before a shared filter pair.** Precompute each bank's left/right gains and oscillator increments once per block/control segment. Sum the banks, then use only two shared 12 dB filters. Keep low fundamentals centered enough to avoid a hole in mono. Two filter states per side require 16 bytes total, plus coefficients.
5. **Cleaner scene defaults.** No breath noise, intentional clipping, feedback FM, sample-rate reduction or random impulses by default. Small saturation can remain an explicit upper-control option. Sum oscillator weights conservatively, reserve resonance/effect headroom and level-match bank density so “cleaner” is not merely quieter. Optional pulse sources require correct DC compensation and consistent waveform normalization.
6. **Long movement without false promises.** Use independent slow bank phases plus a private bounded random-target stream, with unequal target intervals and multi-second glides prepared at control rate. Separate common drift from differential detune: common motion moves the chord; differential motion changes beating. Keep base pitch motion small for the clean family and use amplitude/filter drift for larger gestures. All finite digital state eventually repeats; describe it as long, irregular evolution, not mathematically nonrepeating motion.
7. **Scene variety comes from coherent parameter sets.** The 16 additions should vary bank registers, intervals, beat speeds, waveform balance, static pan and slow filter/effect movement. They should not be sixteen labels over one waveform with a different reverb send. The existing generated-variation mechanism can perturb a bounded family-specific parameter set without disturbing saved performance controls.

Approximate new persistent state for twelve oscillators can be kept to a few hundred bytes: phases, current/target increments, bank gains, six envelopes and a small drift/filter state. That is a design estimate, not a linker result. No new delay/chorus/reverb buffers or heap allocations are required. Avoid twelve per-sample exponential conversions or trigonometric calls: compute pitch ratios, gains and filter coefficients at block/control boundaries, then ramp bounded values in the sample loop.

## Required evidence before claiming a match or CPU fit

The parent reports a current worst measured performance duration of about 5908 microseconds at 160 MHz with zero late blocks in that run. Treat this as a measured baseline, not an available CPU allowance. Static operation counts and host speed do not prove a new full engine fits. Measure new steady scenes, worst allowed filters/effects, maximum activity/ARP, and old/new-family transitions on the real package.

After a design is approved: compare PolyBLEP and any DPW candidate against a high-quality offline bandlimited reference over the actual pitch/detune/PWM range; test level and DC under glides; check FFT alias energy separately from THD; sweep resonance/cutoff with impulses and sustained low notes; verify mono/stereo peak/RMS and no waveform-reset clicks. Measure device render time with the old source paths proven inactive. Render equal-duration, level-matched clean/Dark comparisons and new-scene listening files.

No manufacturer/demo audio was downloaded, decoded, hashed or analyzed in this study. No listening took place and no perceptual match is claimed. If future work analyzes a recording, record its exact origin, access/redistribution permission, byte hash, and measured signal evidence; public playback access is not permission to bundle samples into firmware. Manufacturer photos/videos/manuals are references, not implicit reusable sound assets.

## Local source snapshot hashes

- `firmware/src/dsp/amb.c`: `db44a7cbaaa5565eb5bac34abdb9fb297c93bc7520b4d530138b8dbe6dd4adee`
- `firmware/src/dsp/dark_texture.h`: `8d58960868dc863720523a344e2807e42016ad926d8c05ceb3b095148d423c0a`
