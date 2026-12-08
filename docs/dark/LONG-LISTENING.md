# Designing for long listening

These eighteen original FM1 Dark scenes explore a fixed low register, an identifiable motif and independent motion in the layers around it. The listener can follow a detail, play into the space, or let it pass into the background.

## Research and design choices

- Elizabeth Hellmuth Margulis describes how repetition can redirect attention to details and make music feel more participatory. Give each scene a short, recognizable interval contour. Let the contour return through a changed register, timbre or spacing while the low pedal holds. [On Repeat](https://academic.oup.com/book/9924)
- Omigie and Mencke measured how curiosity, perceived change and arousal evolve during unfamiliar excerpts. Listeners differed in how they responded to information and their own curiosity. Build several kinds of pacing, from almost still to intermittent swells, and give Activity enough range to invite more sound or leave an open space. [A model of time-varying music engagement](https://pmc.ncbi.nlm.nih.gov/articles/PMC10725767/)
- Salimpoor and colleagues found separate anticipatory and peak responses in listeners selected for reliable chills to their chosen music. The participants and stimuli matter. For this instrument, the design hypothesis is that a delayed return or a brief harmonic opening can make a long passage rewarding. [Anticipation and peak emotion to music](https://www.nature.com/articles/nn.2726)
- Pauline Oliveros writes about moving between focused and expanded attention. Use a sparse melodic foreground and a drone that continues moving quietly underneath. Robert Rich describes planning long changes in energy and tonal center around overlapping layers. Let the second voice enter late and give shared tails time to decay between foreground phrases. [Deep Listening](https://users.drew.edu/nlowrey/mus-101/texts/deep_listening.html) · [Robert Rich interview](https://robertrich.com/media/interviews/with-sylvain-mazars-january-2014/)
- David Toop’s account of ambient listening suggests leaving a scene open to several levels of attention. Steve Roach describes shaping a piece as it evolves in the studio, and Lustmord talks about silence between sounds and low layers cancelling one another. The scores leave deliberate gaps, the bass keeps a stable center, and the upper layers take turns becoming prominent. [Ocean of Sound](https://serpentstail.com/work/ocean-of-sound/) · [Steve Roach interview](https://steveroach.com/an-interview-with-steve-roach/) · [Lustmord interview](https://www.side-line.com/lustmord-interview-2026/)
- SOMA TERRA suggests soft melodic gestures against darker timbres. LYRA-8 suggests related oscillators interfering at slow rates. SOLAR 42 suggests a bank of sustained analog voices with an independent playable foreground. The FM-1 implementation uses original scores, bounded cross-modulation and scale-aligned replies. [TERRA](https://somasynths.com/terra/) · [LYRA-8 manual](https://somasynths.com/lyra8_specs/) · [SOLAR 42 documentation](https://www.eltamusic.com/solar-42f)

## Analog-style synthesis on the FM-1

The design emphasizes stable bass, free-running oscillator phases, gentle beating and smooth amplitude and filter movement. Slow independent drift affects companion oscillators while the fundamental and played scale keep a center. The new scenes use natural voice panning and room tails for width. Their dry bass bypasses the inherited short stereo widening delays. The drone sends also reduce bass before it reaches the room and echo, so the tails make space for the sustained foundation. [Sound On Sound on oscillator detune and bass](https://www.soundonsound.com/techniques/creating-analogue-sounds-digital-synths-part-4)

Saw and pulse voices keep the existing bandlimited oscillator path. A gentle cubic adds lower harmonics in Pressure, Reed mixes tracked harmonics with slow modulation, and Interference removes the slow offset from coupled oscillator products. The new low-register oscillator paths run at half rate with linear reconstruction to leave processing time for the lead and effects. The engines use the existing smooth state-variable and per-voice filters. [Välimäki and Huovilainen on virtual analog synthesis](https://research.aalto.fi/en/publications/oscillator-and-filter-algorithms-for-virtual-analog-synthesis/) · [Zavalishin on virtual analog filters](https://www.native-instruments.com/fileadmin/ni_media/downloads/pdf/VAFilterDesign_2.1.0.pdf)

## How to evaluate the scenes

Listen through the opening and at least one return before comparing. Match playback gain first and listen on headphones and a small mono speaker. Listen for an immediate identity below the first melody, a coherent change after a sparse passage, and audible differences when turning Algorithm, Activity, Grit, Distance and Drift. Check that an invited reply belongs to the scene and that its transient still reads over the bass. These are musical design and listening tests. People may experience them differently.

## The eighteen scenes

The first six use **Pressure**, a rounded bass waveform whose harmonics increase as it bends. The next six use **Reed**, with morphing odd and even harmonics that give sustained notes a changing vowel. The last six use **Interference**, which mixes low-level sidebands from slowly beating pairs. Each scene changes the role of the bass, the register and spacing of its melody, and the timing of its secondary voices.

| Preset | Scene | What to listen for |
| --- | --- | --- |
| 57 | Abyssal Lung | Single low D breath expands into a minor second, then a fifth across the room. |
| 58 | Mercury Trench | A rising pressure wave leans on a major sixth and falls through a quiet echo. |
| 59 | Drowning Sun | A connected descending shape threads through a largely mono foundation. |
| 60 | The Weight Below | Sub-octave bass alternates with an exposed fifth and a very long rest. |
| 61 | Obsidian Tide | Crossing waves move in opposite directions around a slow bass pedal. |
| 62 | Night Core | A quiet tritone color clears to a fifth against a thick bloom. |
| 63 | Throat of Stone | A dark vowel opens over a dry drone while the semitone returns in the distance. |
| 64 | Vesper Undertow | A drifting choir shape with a long mid-register suspended entrance. |
| 65 | Antechamber | A pair of muted reeds answer each other ahead of a delayed high voice. |
| 66 | Velvet Eclipse | A clear upper arc brightens on the Dorian sixth over a soft pedal. |
| 67 | Soot Prayer | A small, almost sung phrase uses a flat seventh to pull the listener back. |
| 68 | Hollow Witness | A bowed vowel moves from distant harmonic to close whisper. |
| 69 | Null Beacon | Quiet sidebands give a high answering beacon a direction across the stereo field. |
| 70 | Event Ash | The blue fifth hangs unresolved above an unusually steady low center. |
| 71 | Static Moon | Opposed beat cycles circle small Dorian phrases, with separated arrivals. |
| 72 | Afterimage Well | A narrow bright return disappears into a low chamber after each phrase. |
| 73 | Copper Dream | A chime-like counterline answers a slow, uneven pulse with low sidebands. |
| 74 | Far Between | Three waves arrive far apart around a final descent and a long quiet gap. |
