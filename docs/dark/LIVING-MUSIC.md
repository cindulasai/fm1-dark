# Living music (1.0)

FM1 Dark is meant to be left playing for hours without looping. Through 0.16, three things held it back. 1.0 measures each one and fixes it.

## What was wrong

`tools/repetition.py` renders every scene for 30 minutes and reads the notes it plays. It reports three things:

- **loop:** the longest stretch whose notes and timing come back exactly;
- **fresh:** the share of 8-note phrases in the last ten minutes that never sounded in the first ten;
- **drift:** how far the harmony has moved between the first and last ten minutes.

In 0.16.1 no scene looped exactly (the longest exact repeat was 16 s), but **11 of the 74 scenes recycled their material**. These were the busy pulse scenes 10, 15, 17, 20, 23, 25 and 27–30, plus 32 (numbered as on the device). Only 22–48% of their late phrases were new, and their harmony barely moved (drift 0.02–0.06). There were two causes:

1. **The chord progression was a fixed loop.** Every scene plays a 2–4-chord Loop, which cycled unchanged forever.
2. **The pulse sequences barely developed.** The performer mostly flipped a step's skip or octave on and off, so it returned to states already heard. The Pattern scenes (9–32) skipped the performer entirely.

## The living progression

When a chord changes, the loop may vary at about one change every 3 minutes, sooner with more Evolve or Drift:

- one chord (never the home chord) moves to a neighbour the scene's chord walk would choose;
- the loop gains or loses a chord;
- or one changed chord returns to the scene's own. The further the loop has wandered, the likelier this becomes.

The loop is never more than 2 chords from the scene's own and stays 2–6 chords long. It comes back home and never cycles.

Turning **Evolve** and **Drift** to 0 holds the loop exactly. A progression you write becomes the new home. **Lock** keeps everything as it is.

`dark_progression_test` plays ten scenes for 40 minutes each and checks these rules. Each changed its loop 8–14 times, took 4–11 forms, and came home 1–5 times. With Evolve and Drift at 0, the loop never changed.

## Motif development

At the bar lines where the performer works, each pulse lane's motif may take one development step (`seq_develop`):

- a note moves a step or two along the scale, never a leap;
- a note moves its rhythm to a neighbouring empty step;
- or, likelier the further it has drifted, one step returns to the motif as it was.

The root step never changes, and the number of notes playing stays the same. The motif is never more than a third of its steps away from its original. In Pattern scenes the scene's rhythm is its identity, so only the notes develop there.

`dark_develop_test` checks these rules on 200 patterns over 3000 steps each.

## The result

| Scene | fresh, 0.16.1 | fresh, 1.0 | drift, 0.16.1 | drift, 1.0 |
| ---: | ---: | ---: | ---: | ---: |
| 10 | 0.48 | 0.96 | 0.19 | 0.38 |
| 15 | 0.37 | 0.92 | 0.05 | 0.08 |
| 17 | 0.24 | 0.99 | 0.04 | 0.28 |
| 20 | 0.27 | 0.96 | 0.05 | 0.30 |
| 23 | 0.32 | 0.81 | 0.03 | 0.30 |
| 25 | 0.33 | 0.97 | 0.05 | 0.22 |
| 27 | 0.27 | 0.84 | 0.02 | 0.30 |
| 28 | 0.48 | 0.90 | 0.06 | 0.21 |
| 29 | 0.22 | 0.99 | 0.06 | 0.29 |
| 30 | 0.28 | 0.99 | 0.13 | 0.26 |
| 32 | 0.30 | 0.97 | 0.04 | 0.21 |

The longest exact repeat in these scenes is now 4.9 s. Across all 74 scenes over 30 minutes it is 18.0 s, and the lowest fresh share is 0.81.

## Release gates

Before each release:

- `python3 tools/repetition.py --check` must pass: no scene with an exact repeat over 60 s or fresh below 0.5 across 30 minutes.
- `tools/variant_levels.py build/host/render_dark --check` must pass: every ALGORITHM position within 0.5 dB rms and 2 dB worst of its scene's level.
