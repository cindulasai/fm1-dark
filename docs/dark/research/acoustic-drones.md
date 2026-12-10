# Acoustic drone sources — facts for analog-voiced models

These instruments inspire some 0.15 engines, but the engines voice them with **analog means**: pinged resonant filters, comb filters, formant banks and nonlinear stages, the way SOLAR and LYRA imitate wind and sirens. They are not sample playback or clean digital physical models. Sources are in [sources.md](sources.md).

## Tanpura and the jawari bridge

- Standard tuning **Pa–Sa–Sa–Sa (5–8–8–1)**; open string about 1 m (male), 3/4 of that (female).
- The curved bridge gives a plucked string **intermittent grazing contact**. As the energy decays, the contact point **creeps up the bridge over 3–10 s**, so the emphasised harmonics keep changing: a time-varying, amplitude-dependent unilateral contact. A cotton thread (*jivari*) tunes the effect.
- **Model idea (engineering note):** four slow cyclic plucks; a string loop (comb) with an amplitude-dependent clipper at the bridge, whose threshold rises as the note decays, plus a formant band-pass whose centre sweeps upward through the harmonics over 3–10 s.

## Singing bowls (standing bells)

- Excited by a rotating suede mallet (stick-slip). Stable and unstable modes coexist; the unstable one **rotates with the mallet**, so beating is always present, even in a symmetric bowl.
- **Model idea:** a few partials, each a pair of near-identical resonators a fraction of a hertz apart (beating), driven by a slow, noisy friction exciter. Rotation speed sets the beat rate.

## Gongs and tam-tams

- Flat tam-tams give many modes, a "crash" rather than a pitch. Some gamelan bossed gongs are tuned with a **beat of about 1–5 Hz**. A light priming stroke makes the gong "bloom" sooner. **Bowing a tam-tam gives an eerie harmonic sound**. Wind gongs (40–55 cm) have "little fundamental pitch, heavy tuned overtones, and long sustain".
- **Model idea:** a dense inharmonic resonator bank swelled by low-passed noise (bowing/rubbing), pitched low so it rumbles, with slow priming swells.

## Overtone singing: khoomei and kargyraa

- Tuvan melodies use **harmonics 6, 8, 9, 10, 12, 13 (sometimes 16)**, a major pentatonic; the 7th and 11th are skipped.
- **Kargyraa** adds a second source from the false vocal folds ("false-folds diplophony"), heard as a deep undertone.
- **Model idea:** a low glottal pulse train where every second pulse is attenuated (period doubling = octave-below undertone), into vowel formants, plus a very narrow resonant peak that steps between harmonics 6–13.

## Didgeridoo

- Typically 1–3 m (most about 1.2 m); fundamentals about A2–G3. A cylindrical tube resonates at **1:3:5**; a real bore is irregular, so its resonances are not harmonic; the overblown resonance is about **8:3** (an eleventh). Lip excitation has harmonics 1:2:3. Vocal-tract resonances carve formant bands that shift through circular breathing.
- **Model idea:** a lip-buzz pulse into odd-harmonic tube resonators with a slow vowel-formant sweep and a breathing cycle.

## Organ mixtures

- A rank marked X′ sounds 8/X times the 8′ pitch: 4′ = 2×, 2⅔′ = 3×, 2′ = 4×, 1⅓′ = 6×, 1′ = 8×, ⅔′ = 12×, ½′ = 16×. Mixtures (Fourniture, Plein jeu, Cymbale) stack octaves and fifths (for example harmonics 6, 8, 12, 16, 24), with breaks back down each octave.
- **Model idea:** a divide-down or additive organ (8′, 4′, 2⅔′, 2′ plus a broken mixture), chiff and wind noise, through a slightly overdriven valve/tape stage with slow volume swells (Hecker).

## Shepard–Risset tones

- Octave-spaced sines; each component's loudness is a **raised cosine of its distance from a central frequency**, tapering to inaudible at the extremes. Risset's version glides continuously.
- **Model idea:** 6–8 octave-spaced partials descending very slowly under a fixed bell-shaped spectral window, centred low; an endless fall.
