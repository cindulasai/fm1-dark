# Making digital DSP sound analog

The owner's rule: every engine must feel like a high-end analog instrument. This file collects the techniques, with sourced constants where available. Sources are in [sources.md](sources.md); **engineering note** marks our own knowledge.

## The analog checklist (applies to every 0.15 engine)

1. **Free-running phases.** Oscillators never reset on note events (SOLAR: free negistors; LYRA: no closing VCA). Seed phases differently per voice.
2. **Component tolerance.** Each oscillator, filter and envelope gets a small fixed offset, seeded per scene, so each scene behaves like a different physical unit (SOLAR: pitch varies with capacitor and transistor deviation).
3. **Slow drift.** Independent, bounded random walks (Ornstein–Uhlenbeck) on pitch and cutoff, cents-scale, with time constants of seconds to minutes. A tuned chord slowly goes out of tune and comes back (SOLAR manual).
4. **Saturating stages.** Soft clipping (tanh-like) wherever an analog circuit would run out of headroom: filter feedback paths, mixers, outputs. Gain-compensate resonance so bass doesn't thin out (SOLAR: Polivoks resonance keeps the lows).
5. **Bleed and noise.** A low noise floor and slight crosstalk between voices (LYRA's deliberate bleed), always well below the music.
6. **Band-limited sources.** PolyBLEP/BLAMP for discontinuities; ADAA or gentle oversampling for nonlinearities. Aliasing is the clearest "digital" giveaway.
7. **Asymmetric, physical envelopes.** Vactrol-like (fast-ish attack, long nonlinear release); RC curves, not linear ramps.
8. **Two slightly different stereo chains** rather than a perfectly mirrored stereo effect (SOLAR's twin effector).
9. **No perfect silence.** When idle, an engine settles into a faint living hiss rather than digital zero (applied subtly so stopping still sounds clean).

## Low-pass gate (Buchla 292 style)

- One vactrol resistance R drives both cutoff and gain. With 292-style values, ωn = 4.61×10⁸ / R; R from about 1 MΩ to under 10 kΩ sweeps about **70 Hz → 7 kHz**. Q = 2.17 / (2 + 4.7(1 − K)), with 1 ≤ K ≤ 2 for resonance (stable below about 1.4).
- VCA mode: G = 2·R5 / (R5 + 2R), R5 = 10 kΩ. Combo mode: unity input plus a first-order LP with fc = 1/(4π·R·Cg).
- Drive: above about 100 µA of LED current the LDR drops under 10 kΩ and the gate is fully open. An input RC network near 170 Hz gives a brief extra opening on fast CV, the "pluck".
- **Engineering note — vactrol dynamics:** model the LDR conductance as a one-pole follower with an asymmetric time constant (attack about 5–20 ms; release a few hundred ms with a long tail), then map conductance → cutoff on an exponential curve and → gain with a slight square-law, so the decay darkens as it fades.

## Buchla 259 wavefolder (Esqueda, Pöntynen, Välimäki, Parker, DAFx-17)

Five folding cells in parallel with a direct path. For input V (volts; ±5 V nominal) and s = sgn(V):

```
V1 = 0.8333 V − 0.5000 s   if |V| > 0.6000, else 0
V2 = 0.3768 V − 1.1281 s   if |V| > 2.9940, else 0
V3 = 0.2829 V − 1.5446 s   if |V| > 5.4600, else 0
V4 = 0.5743 V − 1.0338 s   if |V| > 1.8000, else 0
V5 = 0.2673 V − 1.0907 s   if |V| > 4.0800, else 0
Vout = −12.000 V1 − 27.777 V2 − 21.428 V3 + 17.647 V4 + 36.363 V5 + 5.000 V
```

- A fixed **one-pole low-pass at ≈ 1.33 kHz** follows (tone control, 6 dB/oct); bilinear b0 = b1 = wcT/(2 + wcT), a1 = (wcT − 2)/(wcT + 2).
- Antialiasing: **BLAMP at the fold corners with 8× oversampling** in the paper. **Engineering note:** on the FM-1 we run the folder at the half rate with first-order ADAA of the piecewise-linear map (its antiderivative is piecewise-quadratic, so it is cheap), and keep fold drive modest. Dark drones rarely need the brightest folds.

## Wavefolder alternatives (CCRMA notes)

- Triangle folder: y = 4·|x′/p − floor(x′/p + 0.5)| − 1, with x′ = x + p/4. Rich but harsh.
- Hybrid closer to analog: **y = tanh(x) + G·sin(2π·x·k)**, with G from −0.5 to −0.1 (−0.2 typical).
- Feedback folder: y[n] = tanh(x[n]) + 0.9·tanh(y[n−1]) − 0.5·tri(x[n]). Its integrating feedback tames the top harmonics.

## Antiderivative antialiasing (ADAA)

- First order: y[n] = (F1(x[n]) − F1(x[n−1])) / (x[n] − x[n−1]); if |Δx| < tol, use y = f((x[n] + x[n−1])/2).
- Hard clip: F1 = x²/2 for |x| ≤ 1, else x·sgn(x) − ½.
- tanh: F1 = ln cosh x = |x| + ln(1 + e^(−2|x|)) − ln 2 (overflow-safe).
- ADAA1 with about 2× oversampling is a good compromise. ADAA costs one F1 evaluation and one divide per sample.

## Rungler (Benjolin)

- On each rising clock edge of oscillator A: `reg = (reg << 1) | bit`. In **inject** mode, bit = (oscillator B's square > 0), traditionally XORed with the recycled high bit. In **loop** mode, bit = the bit leaving the top, so the 8-step pattern repeats.
- Output: the 3 most recent stages through a weighted DAC (4:2:1) → 8 levels, smoothed slightly → added to **both** oscillators' pitch (independent depths). The loop between the two oscillators and the register makes "doublings and bifurcations".
- **Engineering note:** for musical use, quantise the 8 DAC levels to scale degrees of the scene's pool at low Tension, and let them run raw (microtonal) at high Tension.

## Nonlinear filters (engineering notes)

- **Transistor ladder (Moog-style, 24 dB):** four one-pole stages with tanh at each stage input and in the feedback (Huovilainen-style). A cheap approximation is one tanh in the feedback plus a soft clip on input. Add input gain compensation as resonance rises (about +k·0.5) to keep the bass.
- **Korg35 (MS-20):** 2-pole Sallen-Key with nonlinear feedback; the LP and HP variants share the structure. Push the feedback through a diode-like clipper (asymmetric soft clip) so self-oscillation turns into a gritty scream.
- **Diode ladder (VCS3/TB-style):** coupled stages, so it is less "clean" than the transistor ladder, with a buzzier resonance; approximate it with a ladder whose stages feed back into the previous stage.
- **Nonlinear SVF:** saturate the band-pass state (`bp = tanh(bp)`) each sample. Resonance then self-limits smoothly. This is already used by Penumbra and in our TPT SVF ([../PENUMBRA-STUDY.md](../PENUMBRA-STUDY.md)).
- **OTA (CEM/SSM) character:** a tanh on the input of each integrator gives a soft, rounded 24 dB sound (PPG/Prophet-like).

## Oscillator character (engineering notes)

- **Negistor/relaxation saw (Solar, Trautonium neon):** a ramp that resets when it reaches a threshold that itself wobbles slightly. This gives a saw with gentle period jitter and a slightly rounded reset. Model it with a PolyBLEP saw, per-cycle jitter of ±0.1–0.3 %, and a one-pole rounding of the edge.
- **Schmitt-trigger square (Papa Srapa):** a hysteresis oscillator. FM changes the charge current, AM gates the output. It is band-limited with PolyBLEP.
- **Triangle core with SHARP (LYRA):** blend triangle → square; at high SHARP the square still has rounded edges (a one-pole filter).
- **Divide-down (organ/subharmonics):** a flip-flop chain gives square subharmonics with phase coherence; a slight capacitor-coupled droop (high-pass at about 10 Hz) makes them analog.
