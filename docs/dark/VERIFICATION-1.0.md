# FM1 Dark 1.0.0 verification

Package: `fm1-dark-1.0.0.fwsc`, 611,828 bytes, identity `FM-1_108010000`. Image 534,476 B. RAM (.data + .bss) 98,264 B of 98,304. Pool 335,564 B of 344,064, so the 8 KB headroom gate passes. Release checksums are in the release's `SHA256SUMS`.

## What 1.0 changes

- **Living music** ([LIVING-MUSIC.md](LIVING-MUSIC.md)):
  - the chord loop develops by small steps and returns home;
  - pulse motifs develop note by note.
- **Tethered Evolving ALGORITHM** ([DRONE-ENGINES.md](DRONE-ENGINES.md)): the drone visits near neighbours of its home position and returns. It is never more than two moves away and never wanders off.
- **Even level per ALGORITHM position:** each position carries its own measured correction, so changing the position does not change the loudness.
- **Load-aware chord change** (below).

## Host gates

| Gate | Result |
| --- | --- |
| `tools/check_dark.sh` (every host test, 108 legacy audio baselines) | pass |
| `scene_levels.py --check` (BS.1770, target −16 LUFS) | median −16.0 LUFS, range −16.0 to −15.8, worst miss 0.16 dB, peak −2.3 dBFS |
| `scene_trims.py --check` (engine median vs voicing median per scene) | worst 0.46 dB, mean 0.06 dB |
| `variant_levels.py --check` (each position vs its scene, 12 scenes × 64) | worst 0.19 dB, rms 0.04 dB |
| `engine_survey.py` (distinct, loudness, bass, alive) | all four pass |
| `repetition.py --check` (74 scenes × 30 min) | 0 loop. The longest exact repeat is 18.0 s; the lowest fresh share is 0.81 |
| `dark_progression_test` (10 scenes × 40 min) | the loop changes 8–14 times and always comes home. With Evolve and Drift at 0 it never changes |
| `dark_develop_test`, `dark_evolve_test`, `dark_load_test` | pass |

The survey's per-engine loudness tolerance is now ±4 dB on its four probe scenes, up from ±1.5 dB. Each scene's median still has to sit within ±1.5 dB. An engine's level moves with the scene's register by a few dB. Its own level is now set across twelve scenes by the per-position table, and `variant_levels.py --check` holds that table to 0.5 dB rms.

## On the firmware, in the FM-1 emulator (160 MHz, timed LCD)

| Run | Result |
| --- | --- |
| CPU stress: scenes 64 and 6, all 64 positions, P25Q80 and UC25HQ80 (256 runs, notes played, mixer pushed) | 0 late halves, slowest block 6,282 µs, every run still playing at the end |
| Soak: scenes 1, 9, 22, 41, 64 on P25Q80 and 1, 6, 31 on UC25HQ80, 30 min each. A hand burst at 15 min: scene change and back, ALGORITHM turned, GLO, EDIT held, HOLD on/off, SAVE, then 24 notes | 0 late halves, 0 crashes, 1 boot each, slowest block 6,208 µs. Every run was still playing at the end, and ALGORITHM had gone out and come home 4–6 times |

A nominal half is 5,804 µs. The firmware renders one half ahead, so a single longer block is absorbed. A late half needs a run of them.

### Load-aware chord change

A chord change sounds both drone banks, ten voices, for the old chord's whole release (up to 15 s). In the first 1.0 soak of scene 1, that overlap plus a busy texture ran blocks to 6.0–6.4 ms. Five halves were lost in 30 minutes. 0.16.1 renders chord changes the same way; its walk simply did not reach those positions in that run.

The firmware now reads the previous block's load:

- **Over 87% of the half:** the old chord falls eight times quicker, in about a second.
- **Over 100%:** the old chord falls 32 times quicker, in about a third of a second, and the new chord rises four times quicker so the drone does not dip.

Below 87% nothing changes. The busiest blocks without an overlap run at 5.0 ms, which is 87%. On the host the load reads 0, and every host render is bit-identical to the build before this change.

In the scene 1 soak, late halves went from 5 to 0. `dark_load_test` checks the fall and rise times at loads 0, 87, 88, 100 and 101.

### Corrections to earlier records

**PLAY at 4 s.** Until 1.0, `bench_engines.py` and `soak_dark.py` pressed PLAY at 4 s. Under the emulator's strict model that press is not taken, so their strict runs measured a resting device. This includes 0.16.1's "strict profile, 0 late halves". Both tools now press PLAY at 6 s and fail unless the music is still playing at the end. The soak also fails unless ALGORITHM has moved.

**Strict model.** The strict model is harsher than the device. Since VERIFICATION-0.15, every build from 0.14 on runs late and resets under it soon after PLAY. It is therefore used only side by side, never as a gate. Under identical strict conditions (13 s, P25Q80):

| Scene | 0.16.1 (rebuilt from its tag, byte-identical to the release) | 1.0.0 |
| ---: | ---: | ---: |
| 1 | 7,994 µs, 71 late | 8,001 µs, 68 late |
| 6 | 8,085 µs, 111 late | 8,341 µs, 109 late |
| 22 | 7,680 µs, 46 late | 7,437 µs, 23 late |
| 41 | 5,359 µs, 0 late | 5,654 µs, 0 late |
| 64 | 5,565 µs, 0 late | 5,267 µs, 0 late |

1.0 runs no more late than 0.16.1 in any scene. At a fresh start, scene 1's positions 1, 2, 3, 6 and 11 load the device identically in both builds (65–72%).

## Hardware

FM1 Dark has been installed and played on a physical FM-1 since 0.15. This release changes neither storage, USB nor the loader. A listening check of 1.0 on the device is still worth doing, especially over a long session.
