# FM1 Dark scene library

32 original curated anchors: **8 Alien & Meditative**, **12 Ritual & Haunted**, **12 Industrial & Cosmic**. Indices 0–7 retain their names, parameter results, lead patches, motifs and texture programs. The other 24 are new compositions. None uses a reference tune, LIRA preset or copied sound data. Engine algorithms are synthesis choices, not additional scenes.

`firmware/src/dsp/dark_scenes.h` is the data source. `family` is 0/1/2 in the order above. Motif pitches are semitones relative to the root; durations are sixteenth notes. Stored pulses are actual gate masks, with independent sequence lengths. New anchors use the eighth-note grid at 60–96 BPM; pulse spacing and long note durations make the perceived pace considerably slower. Probability varies the fixed gate skeleton without erasing the anchor.

| ID | Scene | Family | Tempo / scale | Musical and timbral identity |
|---:|---|---|---|---|
| 0 | Glass Orbit | Alien & Meditative | 60 / D minor pentatonic | Soft FM glass, fifth-to-flat-seventh call, 13/11-step bell memory. |
| 1 | Pale Signal | Alien & Meditative | 66 / A Dorian | Low organ transmission and Dorian sixth; breathy close partials. |
| 2 | Sleep Satellite | Alien & Meditative | 60 / C Lydian | Dim pulse with raised fourth, upper fifth shimmer and slow half-frequency FM. |
| 3 | Ash Chapel | Ritual & Haunted | 62 / E Phrygian | Low throat formants and close semitone invocation. |
| 4 | Bone Lantern | Ritual & Haunted | 72 / A minor | Wooden FM knock; minor-third ascent and breathy upper ratios. |
| 5 | Last Procession | Ritual & Haunted | 64 / C hexatonic minor | Worn detuned reed, held bass and long root-return answer. |
| 6 | Rust Horizon | Industrial & Cosmic | 84 / D Phrygian | Narrow pulse grit, short low semitone call and irrational metal ratios. |
| 7 | Star Foundry | Industrial & Cosmic | 78 / F# minor pentatonic | Upper pentatonic leap, decaying FM metal and spacious stereo wake. |
| 8 | Violet Estuary | Alien & Meditative | 60 / G hex maj | Open sixths over a low glass tide; three uneven beacon strikes. 15/11-step pulses. |
| 9 | Moth Antenna | Alien & Meditative | 69 / B dorian | High falling wing calls answer a narrow-band subterranean carrier. 7/13-step pulses. |
| 10 | Frozen Meridian | Alien & Meditative | 60 / C# pent maj | Almost stationary fifths; a descending low pentatonic sentence under icy upper partials. 16/9-step pulses. |
| 11 | Tidal Observatory | Alien & Meditative | 63 / F lydian | Raised fourth beacon crosses wide stereo rings, then settles into a warm major third. 11/14-step pulses. |
| 12 | Opal Sleep | Alien & Meditative | 65 / Ab hex min | Hollow low choir with a hesitant minor-six-note lullaby and a late bass answer. 13/15-step pulses. |
| 13 | Sepulchral Choir | Ritual & Haunted | 60 / Eb phrygian | Close semitone supplication against a low, wide mouth resonance. 9/16-step pulses. |
| 14 | Cinder Rosary | Ritual & Haunted | 73 / Bb pent min | Dry bead knocks count an asymmetric procession, answered by a smoke-like minor pentatonic line. 12/7-step pulses. |
| 15 | Drowned Reliquary | Ritual & Haunted | 61 / F# aeolian | Submerged minor-sixth chime floats above a descending cathedral foundation. 16/13-step pulses. |
| 16 | Witchlight Vespers | Ritual & Haunted | 76 / D dorian | An exposed Dorian sixth flickers through forked pulse shadows and breathy formants. 7/11-step pulses. |
| 17 | Ossuary Glass | Ritual & Haunted | 67 / C phrygian | High glass teeth and low semitone slabs; bright attacks dissolve into a dark chamber. 11/9-step pulses. |
| 18 | Blackwater Vigil | Ritual & Haunted | 60 / G hex min | The lowest register: a held reed vigil interrupted by distant floor-level knocks. 15/16-step pulses. |
| 19 | Thorn Benediction | Ritual & Haunted | 81 / E blues | A tritone thorn bends into the fifth; splintered organ attacks and ash-noise breathing. 9/13-step pulses. |
| 20 | Absent Congregation | Ritual & Haunted | 64 / A aeolian | Wordless choir arches over an empty minor-sixth aisle with very late movement. 13/11-step pulses. |
| 21 | Bell Without Tower | Ritual & Haunted | 70 / C# pent min | Paired high bell calls, a deliberately unequal seven-step shadow and a low glass fundamental. 16/7-step pulses. |
| 22 | Ion Furnace | Industrial & Cosmic | 92 / C phrygian | Hot clipped pulses scrape against an octave-below carrier and hard semitone returns. 7/9-step pulses. |
| 23 | Vacuum Cathedral | Industrial & Cosmic | 60 / F lydian | Huge almost-empty Lydian vault; widely spaced metallic pillars and a cold low signal. 16/15-step pulses. |
| 24 | Neutron Loom | Industrial & Cosmic | 88 / Ab dorian | Eleven-step narrow-pulse weave meets a seven-step undercurrent; high Dorian sixth as a tracer. 11/7-step pulses. |
| 25 | Derelict Array | Industrial & Cosmic | 71 / B hex min | Broken transmissions in low sixthless minor, with detuned near-unisons and long tape wakes. 13/16-step pulses. |
| 26 | Basalt Reactor | Industrial & Cosmic | 96 / Eb blues | Dense low basalt grinding; blue-note pressure and a short, hollow fifth answer. 9/11-step pulses. |
| 27 | Eventide Machine | Industrial & Cosmic | 79 / F# mixolydian | Warm major-third memory bent by a flat seventh, with slow saw-formant opening. 15/8-step pulses. |
| 28 | Quasar Wound | Industrial & Cosmic | 83 / D phrygian | A bright high semitone scar cuts through asymmetric metal and deep fifths. 7/16-step pulses. |
| 29 | Magnetar Dust | Industrial & Cosmic | 90 / Bb pent min | Elastic pentatonic radio calls arc over irrational upper partials and resonant dust. 11/13-step pulses. |
| 30 | Redshift Hull | Industrial & Cosmic | 62 / E aeolian | A descending minor hull groans in the sub register; heavy body, narrow image, immense tail. 16/11-step pulses. |
| 31 | Pulsar Terminus | Industrial & Cosmic | 86 / A hex maj | Last navigation pulse: major-sixth hope against beating fifths and wide cold resonances. 13/9-step pulses. |

## Composition and motion

The alien group favors suspended fifths, sixths, octave folding and near-harmonic ratios, with occasional raised-fourth and noninteger resonances. Violet Estuary makes a major-sixth landing; Frozen Meridian stays low and still; Moth Antenna places a jagged call above an unstable carrier. The five additions deliberately occupy different registers and different pulse geometries.

The ritual group uses semitone approaches, minor-sixth arches, sixthless minor spaces and blues tritones. Sepulchral Choir dwells on its flat second; Cinder Rosary makes short knock patterns; Blackwater Vigil keeps its melody two octaves down; Bell Without Tower puts a bright FM answer above a low glass root. Their chord walks vary between two-, three- and four-degree routes (the new ritual anchors use four), with gaps represented by held slots rather than new roots.

The industrial group combines close beating, irrational partials, subharmonics and stronger ring/FM interaction. Basalt Reactor uses low 1:sqrt(2):2sqrt(2) weight; Magnetar Dust uses the golden-ratio series; Derelict Array clusters near-unisons; Vacuum Cathedral uses almost harmonic octave pillars. Furnace and Reactor have faster internal pulses; Hull and Cathedral leave long empty intervals. Each remains a composition with a motif, harmony and pulse identity when the texture engine changes.

New motifs contain six to eight pitches with deliberate returns, leaps and held endings. All notes, including negative octave folds, belong to each anchor’s mode. Lead attacks range from sharp struck metal to slow voice-like onset; signed patch bytes retain the engine’s existing encoding. Texture programs separately set four partial ratios and weights, three formants, FM ratio/depth, noise air, ring, body and stereo spread.

Long-form motion uses independently staged filter widths, times, rates and intros, alongside 32–100-bar sequence arcs and slower chord spans. A late bass entrance is part of the design, not a missing layer. The three families cover distinct harmony, envelopes, registers and spectral weight rather than progressively changing one parameter. Activity, Grit, Distance and Drift retain their existing parameter IDs, so scene recipes remain compatible with the 137-parameter engine.

## Verification

The library is checked for 32 entries and an 8/12/12 family distribution; unique names, motifs and lead patches; recipe bounds; nonempty valid rhythm lengths; in-mode motif pitch classes; positive finite texture values and normalized design ranges. Indices 0–7 are compared against the captured pre-expansion recipes after applying their former cloud/noise/lead overrides. Listening on the actual hardware remains necessary for final loudspeaker balance and performance assessment.
