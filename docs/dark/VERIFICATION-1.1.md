# FM1 Dark 1.1.0 verification

Package: `fm1-dark-1.1.0.fwsc`, 611,828 bytes, identity `FM-1_108010100`. Image 537,412 B. RAM (.data + .bss) 98,264 B of 98,304, unchanged from 1.0. Pool 335,644 B of 344,064 (+80 B for the Journey), so the 8 KB headroom gate passes. No ALGORITHM position was removed. Release checksums are in the release's `SHA256SUMS`.

## What 1.1 changes

**The Journey** ([JOURNEY.md](JOURNEY.md)). The music unfolds in movements of 20 to 40 minutes, through six stages:
- Emergence;
- Unfolding, in four terraces;
- Development, where the Lead's theme is cued;
- the Summit;
- Dissolution;
- Rest, on the home chord.

Each movement has its own shape, and every PLAY starts a new journey. The Journey moves:
- brightness;
- activity;
- distance;
- level;
- harmony;
- motif development;
- the Lead's theme;
- the Evolving ALGORITHM.

It moves each of these as an offset on what the knobs set. Evolve at 0 turns it off.

## Host gates

| Gate | Result |
| --- | --- |
| `tools/check_dark.sh` (every host test, 108 legacy audio baselines) | pass. With the Journey held, the legacy renders are bit-identical to the baseline. The new tests `dark_journey_test` (the curve) and `dark_journey_engine_test` (through the engine) pass. |
| Journey held (`DARK_JOURNEY=0`) vs 1.0 | 10 scenes, WAV and MIDI, bit-identical |
| `journey_levels.py --check` (74 scenes, both kinds of position, at −1 and +1) | worst 0.77 dB off, all within 0.6 dB of the arc, except one named exception: scene 44 with a drone engine is held at the limiter, with a Summit of +0.85 dB. |
| `scene_levels.py --check` (Journey held) | median −16.0 LUFS, range −16.0 to −15.8, worst miss 0.16 dB, peak −2.3 dBFS |
| `scene_trims.py --check` | worst 0.46 dB, mean 0.06 dB |
| `variant_levels.py --check` | worst 0.19 dB within voicings and engines, rms 0.04 dB |
| `engine_survey.py` | pass |
| `repetition.py --check` (74 scenes × 30 min, Journey live) | 0 loop, every scene fresh ≥ 0.875 |
| `dark_progression_test`, `dark_develop_test`, `dark_evolve_test`, `dark_load_test` | pass |

**The longest exact repeat** is 50 s, in scene 53; in 1.0 it was 18 s. It is the Lead's theme coming back: the same 11 notes are heard at 142 s and again at 1,059 s, which is the movement's Development cue. The theme is mostly rests, so the repeat is long in time but short in notes. This return is by design, and the limit is 60 s.

**The level arc** is measured as K-weighted energy (Leq, ungated). The Solar scenes move in waves of up to 17 dB, and the BS.1770 relative gate dropped their troughs, so a cut there read louder. The Solar scenes are measured over 200 to 500 s.

**A 70-minute render of scene 1** shows the movements. Its quietest minutes are near 0, 20 and 45 min, at about −18.5 dB. Its summits are near 35 and 60 min, at about −12.5 dB. The notes per minute rise from about 160 to 390.

## On the firmware, in the FM-1 emulator (160 MHz, timed LCD)

| Run | Result |
| --- | --- |
| CPU stress at the Summit (a bench build that starts at the Summit, its heaviest stage): scenes 64 and 6, all 64 positions, P25Q80 and UC25HQ80, 256 runs | 0 late halves, slowest block 5,416 µs, every run still playing. Confirmed from RAM that each run was at the Summit with all offsets applied. |
| Soak, a development build: scenes 1, 9, 22, 64, 60 min each, on both chips | 0 late halves, 0 crashes, 1 boot each, slowest block 6,017 µs. Still playing at the end; ALGORITHM toured 4–7 times. |
| Soak, the exact `fm1-dark-1.1.0.fwsc`: scenes 1, 9, 22, 64, 30 min each, on both chips | 0 late halves, 0 crashes, 1 boot each, slowest block 6,023 µs. Still playing; ALGORITHM toured 2–4 times. |

A nominal half is 5,804 µs. The firmware renders one half ahead, so a single longer block is absorbed. A late half needs a run of them.
