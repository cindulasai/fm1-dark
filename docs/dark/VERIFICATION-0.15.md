# FM1 Dark 0.15.0 verification

Package `fm1-dark-0.15.0.fwsc`, **611,828 bytes**, M-VAVE FM-1 identity `FM-1_108001500`.

```
SHA-256 e27427e967c431a9dd81d284b858ad9f0bb7cf9460386addfcc17c36a0277682
```

0.15 adds ALGORITHM positions 33–64: 32 drone engines ([guide](DRONE-ENGINES.md), [research](research/engines-0.15.md)). Positions 1–32 are unchanged.

## At 160 MHz

Joakim Eriksson's native FM-1 emulator ran the exact release package with timed LCD. `tools/bench_engines.py` repeats the 0.14 stress for every ALGORITHM position:

- all eight drone layers raised, with Tone and Motion moved;
- Beat and Room on every layer;
- both pulse lanes up;
- a four-note phrase played for 60 s.

Each run reads `active_engine` back from emulator RAM, which proves the intended engine was playing.

| Run | Runs | Longest render | Late halves | Resets |
| --- | ---: | ---: | ---: | ---: |
| All 64 positions, scenes 6 and 64, P25Q80 | 128 | 5,284 µs | 0 | 0 |
| All 64 positions, scenes 6 and 64, UC25HQ80 | 128 | 5,284 µs | 0 | 0 |
| Engines only (33–64), same runs | 64 per chip | 5,141 µs | 0 | 0 |
| Integration (`bench_dark.py`) | 1 | 5,616 µs | 0 | 0 |
| Solar lifecycle | 4 | 2,839 µs | 0 | 0 |
| Solar scenes | 72 | 3,534 µs | 0 | 0 |
| Anchor scenes | 32 | 5,207 µs | 0 | 0 |

The same stress on a build of the `v0.14.0` tag took 5,285 µs at worst. The heaviest engine is lighter than the heaviest 0.14 voicing. A nominal audio half is 5,804 µs, and the firmware renders one half ahead.

**Strict profile.** The emulator's strict model has become harsher since 0.14 was verified. Under it, 0.14 itself now runs late 131 times in 12 s and resets after 16 s, so 0.14's published strict figures (7,159 µs, 1 late half) cannot be reproduced. A side-by-side run under identical conditions (scene 6, 13 s) gave these results:

| Build | Longest render | Late halves |
| --- | ---: | ---: |
| 0.15, heaviest engine (52 Ash Organ) | 7,920 µs | 122 |
| 0.15, ALGORITHM 1 | 7,915 µs | 119 |
| 0.14, ALGORITHM 1 | 8,330 µs | 149 |

See `evidence/dark/engines-0.15/cpu/`.

## Memory

| Region | Used | Note |
| --- | ---: | --- |
| RAM `.data+.bss` | 98,184 B of 98,304 | |
| Pool | 335,872 B of 344,064 | The 8 KiB reserve is kept |

The engines' 2,408-byte state shares memory with the legacy Strings ensemble line, which is never reached while an engine plays. Choosing or leaving an engine clears it, and a test checks this.

## Sound

`tools/engine_survey.py` renders each scene's drone alone for 30 s on scenes 6, 41, 64 and 71. The results are in `evidence/dark/engines-0.15/survey.json`:

- **Distinct:** every engine pair, and every engine against positions 1–32, differs by more than either changes during its own render (d′ ≥ 1.0; lowest 1.14).
- **Loudness:** each engine is within 0.1 dB of the voicings' median on average. Per scene, the engines' median sits within 1.1 dB of the voicings' median.
- **Bass:** bass under 120 Hz is mono: side −8.1 dB or lower, against −0.3 dB for the originals. Energy under 30 Hz stays at −17.4 dB or lower.
- **Alive:** over 60 s every engine drifts by more than 1.9 cents and never repeats exactly.

`tools/scene_trims.py` measures all 74 scenes at all 64 positions. A per-scene engine level brings the engines' median within 0.01 dB of each scene's voicings. Before that table existed, a scene could jump by up to 12.7 dB when ALGORITHM passed 32. On a scene change the level glides in decibels, and a test bounds each step.

**Known variation:** on the deepest Solar scenes, Seismic, Earth Pipe, Transformer and Iron Bells play up to about 5 dB above the loudest voicing (A-weighted), because their harmonic support stands out over very low notes.

## Host checks

`sh tools/check_dark.sh` passes. It covers the engine tests (determinism, sanity, level follower, floor, subsonic, shared memory, scene level), the kit tests, the legacy-audio identity check, storage, and the UI scenarios.

The UI scenarios include a new `dark_engines.amb`: ALGORITHM 41 is saved, comes back after a reboot, and wraps both ways at 64.

The release tests also pass: `check_fwsc.py`, `package_test.py`, `build_config_test.py` and `dark_site_test.py`.

## Compatibility

- Saves from earlier versions load unchanged.
- A 0.15 save that uses ALGORITHM 33–64 fails 0.14's record check if you downgrade, so 0.14 does not load that save. Re-save after downgrading.

Physical installation and rollback on an FM-1 are still pending, so this is a pre-release.
