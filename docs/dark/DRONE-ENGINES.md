# Drone Engines (ALGORITHM 33–64)

FM1 Dark 0.15 doubles ALGORITHM from 32 to 64 positions. Positions 1–32 are the drone voicings you already know. Positions **33–64 are 32 drone engines**: each one rebuilds the drone from different analog circuitry, from Soviet negistor choirs to tanpura strings, Buchla gates and decaying tape.

Turn **ALGORITHM** past 32 on any scene. The scene keeps its melody, timing, envelopes, Drone Layers, echo and room. Only the instrument playing the drone notes changes. The screen names the engine, and the change passes through silence so it never clicks.

## Evolving ALGORITHM (0.16; tethered in 1.0)

ALGORITHM no longer has to stay put. From 0.16 it **evolves by default**: while a scene plays, the drone moves on every 75–110 seconds (each scene has its own pace) to the **nearest-sounding** of all 64 positions that it hasn't played lately.

- **Not in number order, and not at random.** A map measured from every position's timbre (`tools/evolve_map.py`) decides which positions sound alike. Ember moves to Ember Veil or Ember Edge; the Negistor Choir moves to its Soviet-iron neighbours.
- **Tethered to the scene's own sound (1.0).** The position the scene starts on, or the one you turn to by hand, is home. The drone visits three or four of home's near neighbours, then comes back home, and leaves by a different route next time. It is never more than two moves from home, never goes straight back, and never enters a dead end. For example, scene 1 plays 1 → 17 → 25 → 5 → 1 → 6 → 30 → 22 → 1 ….
- **Even level (1.0).** Each position carries its own measured level correction (`tools/variant_levels.py`), so a change of ALGORITHM, by hand or evolving, no longer makes the scene louder or quieter. Measured A-weighted on the drone alone across twelve calibration scenes, a position differed from its scene's usual level by up to 4.6 dB (1.9 dB rms) before the correction; after it, by at most 0.2 dB (0.04 dB rms). Each scene's overall loudness stays set by its own trim, at −16 LUFS.
- **The song stays.** The motif, notes, lead, pulses, Drone Layers and your edits all carry on. Only the drone's instrument changes.
- **Seamless.** The drone breathes out over 3 s, changes voice at its quietest point, and breathes back in over 5 s while everything else, and the room's tail, keeps playing. Tests measure the hand-over against each drone's own movement, and it never moves the level more than the drones do by themselves.
- **You can see it.** ALGORITHM's number and name on the screen follow each move, and the home screen shows **Evolve** in place of Blend or Restart.
- **You stay in charge.** Turn ALGORITHM yourself at any time: the evolution continues from your choice after the full wait. To keep one position, hold **SEL** for Live Tools, press **SEL** again for **Motif and algorithm**, and turn **K2** left to **Fixed**. Turn it right for **Evolving**. The setting returns to Evolving at power-on.
- **SAVE** keeps the position playing at that moment.

## The controls every engine answers

| Control | What it does in an engine |
| --- | --- |
| **Grit** (HOME) | Drive, folding, buzz and FM depth: from clean to scorched |
| **Drift** (HOME) | Tuning wander, component tolerance and slow instability |
| **Distance** (HOME) | Darker, softer and further away; filters close and the room opens |
| **Activity** (HOME) | How often strikes, swells, steps and events happen |
| **SELECT** (Tension) | Each engine's most dramatic control: VOLT cross-FM, resonance, siren depth, Risset stepping |
| **Colour / Tone** | Brightness of the engine's filter or spectrum |

Every engine shares an analog output stage. Bass under 120 Hz is kept mono so it fills a room, subsonic rumble is removed below 24 Hz, and a soft output stage saturates like hardware. A warm floor tone follows the lowest note, so small speakers still hear the root. Every engine is level-matched to positions 1–32, so switching never jumps in volume.

## The 32 engines

### Soviet iron (33–40)

| # | Engine | Listen for |
| --- | --- | --- |
| 33 | **Negistor Choir** | Five drifting relaxation saws per note. Past half Tension (VOLT) the cluster closes and growls with cross-FM |
| 34 | **Srapa Siren** | Schmitt-trigger wails that sweep three to eight semitones, cycling through FM and AM modes like distant air-raid sirens |
| 35 | **Organism** | Paired organ voices in a closed FM loop that answers its own envelopes; low notes react most |
| 36 | **Standing Wave** | Two cross-fed delay lines tuned to the chord and held at self-oscillation; the delay itself is the oscillator |
| 37 | **Iron Throat** | Pulse and saw with a chest an octave down, through a clipping, slewing integrator filter that breathes vowels |
| 38 | **Rungler** | Shift-register chaos that steps through the chord, then doubles and bifurcates at high Tension |
| 39 | **Twin Scream** | MS-20-style high-pass and low-pass peaks that whistle and scream near self-oscillation |
| 40 | **Ring Matrix** | Ring products between neighbouring notes, trapezoid noise swells and a rattling spring tank |

### West coast and undertone (41–48)

| # | Engine | Listen for |
| --- | --- | --- |
| 41 | **Mixtur** | A neon saw with undertone dividers through two vowel formants: the uncanny Trautonium voice |
| 42 | **Undertow** | Two VCOs with flip-flop subharmonics beating polymetrically under a 24 dB ladder |
| 43 | **Timbre Fold** | A complex oscillator into a five-cell Buchla-style folder (anti-aliased) that slowly blooms and folds |
| 44 | **Vactrol Rite** | Low FM tones struck through nearly closed vactrol gates. Each strike has a woody "thwak" and sometimes a softer answer |
| 45 | **Sideband** | Through-zero FM, folding and multiplication with an agitation delay: shimmering inharmonic sidebands |
| 46 | **Dusk Brass** | Two layers per note (saw, PWM pulse) whose brilliance swells and resonates, through a wide ensemble and big room |
| 47 | **Vector Wraith** | A sixteen-step formant wavetable walked by a slow vector orbit into a 24 dB ladder: ghostly turning vowels |
| 48 | **Still Partials** | A few pure partials with near-unison partners, beating at rates that themselves drift over forty seconds |

### Resonant bodies (49–56)

| # | Engine | Listen for |
| --- | --- | --- |
| 49 | **Jawari** | Four tanpura strings (Pa, Sa, Sa, low Sa) plucked in turn, with a buzzing bridge and a slowly rising formant |
| 50 | **Bowl Beat** | Sparse beating partials rubbed by a slow friction exciter, like singing bowls |
| 51 | **Tam-tam Bloom** | A dense metallic bank swelled by slow noise: a bowed gong with sub rumble |
| 52 | **Ash Organ** | Divide-down organ ranks with wind, chiff and a broken mixture, scorched through tape and valve with slow surges |
| 53 | **Kargyraa** | Period-doubled glottal chant with vowels and a whistle stepping through the harmonics |
| 54 | **Earth Pipe** | Lip buzz into odd tube resonances with vowel sweeps and a circular-breathing cycle |
| 55 | **Spectral Bank** | Six scale-tuned resonant bands under a rotating spotlight: a choral halo without voices |
| 56 | **Sympathetic** | High comb strings tuned to the chord, excited only by the bed's own bleed, like a sitar's tarab strings |

### Industrial and cosmic (57–64)

| # | Engine | Listen for |
| --- | --- | --- |
| 57 | **Transformer** | Rectified mains hum locked to the root, magnetostriction buzz and flickering contacts |
| 58 | **Ventilation** | Air through slowly rotating fan blades, with a sub pulse at blade-pass rate tuned to the chord |
| 59 | **Iron Bells** | Inharmonic iron bells struck rarely and far away, ringing into a spring-like tail |
| 60 | **Shortwave** | Heterodyne whistles that drift onto scale notes, AM fades, carrier buzz and static |
| 61 | **Risset Descent** | Octave-spaced partials falling forever. Low Tension steps through the chord; high Tension glides |
| 62 | **Disintegration** | The drone recorded into a short tape loop that sheds oxide, drops out and wows as you listen |
| 63 | **Grain Cathedral** | Grains from a frozen buffer of the bed, pitched to chord tones and diffused into a frozen choir |
| 64 | **Seismic** | A 30–45 Hz pressure pedal with harmonic support, slow tectonic swells and distant impacts |

## Where to start

- **57. Abyssal Lung** with **33 Negistor Choir**, then raise SELECT past half for VOLT.
- A Ritual scene with **44 Vactrol Rite** or **49 Jawari**, Activity low.
- An Industrial scene with **57 Transformer**, **58 Ventilation** or **62 Disintegration**, Distance high.
- Any scene with **48 Still Partials** and Drift low, for near-motionless listening.

A saved scene remembers its ALGORITHM, engines included. Scenes saved by earlier versions load unchanged.

The research behind each engine is in [research/engines-0.15.md](research/engines-0.15.md).
