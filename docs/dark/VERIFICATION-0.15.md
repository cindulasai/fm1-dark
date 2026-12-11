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

## 0.15.1: louder and clearer

Package `build/fm1-dark-0.15.1.fwsc`, 611,828 B, identity FM-1_108001501, SHA-256 `fa4c2eb3fdac780ca889669d0b9346a912d59302d203a69e9f65de63162c0d3c`.

0.15.0 played far quieter than AISLING: its 74 scenes had a median of −30.9 LUFS and spanned 31 dB (−47.7 to −17.0). AISLING's output stage is the same code, so the difference was in the scenes' own levels. 0.15.1 adds a master stage after PERFORM's effects (`firmware/src/dsp/dark_master.h`):

- **Scene level:** each scene's measured gain (`tools/scene_levels.py`, `dark_scene_levels.h`) brings the whole mix to −18 LUFS at MASTER's start position. It is the mean over voicings 1, 9, 17 and 25. Changing scene glides the level in dB.
- **Clarity tilt:** −2 dB at 50 Hz, flat mids, +2.7 dB at 6 kHz.
- **Peak limiter:** stereo-linked, instant attack and 150 ms release, ahead of the soft clip. Output peaks stay at −2.3 dBFS. It reduces transient peaks by at most about 4.3 dB (scene 17).

| Measurement (host, 40 s, voicing 1, no keys) | 0.15.0 | 0.15.1 | AISLING 1.9 (8 pieces) |
| --- | ---: | ---: | ---: |
| Median loudness | −30.9 LUFS | −18.0 LUFS | −20.5 LUFS |
| Range across scenes | −47.7 to −17.0 | −21.4 to −14.2 | −26.6 to −18.5 |
| Loudest peak | −4.6 dBFS | −2.3 dBFS | −2.2 dBFS |
| Median spectral centroid | 155 Hz | 167 Hz | 311 Hz |

In the emulator with the same three keys played, the first scene measures −13.9 LUFS. AISLING 1.9 measures −15.6 LUFS and 0.15.0 measured −37.6 LUFS. AISLING remains brighter, because the dark scenes are filtered by design. Lower DISTANCE to open them up.

**Checks:**
- `scene_levels.py --check` puts all 74 scenes within 0.02 dB of −18 LUFS.
- `scene_trims.py --check` stays within 1.01 dB.
- `engine_survey.py` passes all four gates.
  - The alive gate now measures drift within each partial it tracks. Undertow's loudest low partial hops along its undertone series, which had made the old metric read 0.
- `check_dark.sh` passes.
  - The new `dark_master_test` covers the ceiling, transparency, tilt and level glide.
  - The legacy-audio baseline was re-recorded for the new master. MIDI is unchanged.
  - The expression test renders at MASTER −24 dB so the limiter leaves the envelope alone.

**Emulator, standard profile, 160 MHz:** all 64 positions on scenes 64 and 6, on both flash chips. 128 runs per chip, 0 late halves, 0 restarts. The slowest block is 5,343 µs, up from 5,284 µs. RAM is 98,232 B of 98,304, and the 8 KiB pool reserve holds.

## 0.15.2: welcome screen

Package `build/fm1-dark-0.15.2.fwsc`, 611,828 B, identity FM-1_108001502, SHA-256 `3eb63c50adaac7e6201ba0f1cbf7bce89819c43229d88590c397f34ba72cec53`. The sound is unchanged from 0.15.1.

The plain launch text is replaced by a dark-ambient welcome screen (`firmware/src/app/dark_splash.h`):
- a black sun in eclipse, its corona igniting from rose into violet among faint stars;
- standing drone waves on the horizon;
- **FM1 DARK**, *Dark ambient instrument*, and the version.

Over 26 frames the corona and the waves rise and the words fade in. A 4 × 4 ordered dither keeps the glow free of 16-bit banding. Frames are paced by the clock, so the launch still takes 1.4 s.

The Firmware Hub card `docs/dark/card.png` is the final frame, shot by the host build. `tests/host/dark_card_test.py`, part of `check_dark.sh`, keeps the two identical and within the hub's rules (240 × 240 PNG, 300 KB at most; it is 173 KB).

![The device emulator at 0.4 s, 1.0 s, 1.8 s and 3.0 s after power-on](welcome-boot.png)

**Checks:**
- `check_dark.sh` and `check_fwsc.py` pass.
- The device emulator draws the launch shown above and reaches the main screen by 3 s.
- Scenes 64 and 6 at ALGORITHM 1, 32, 33 and 64 pass on both flash chips: 0 late halves, slowest block 5,318 µs.

## 0.16.0: Evolving ALGORITHM, USB volume, open Distance, louder

Package `build/fm1-dark-0.16.0.fwsc`, 611,828 B, identity FM-1_108001600, SHA-256 `aad5868975f4f063bb1af12e8a7d118103f5ff0bcd79dbc3e91e60ad9e14fdbe`.

**USB followed no knob.** From AISLING 0.5 to 0.15.2, USB audio was held at MASTER's start level, so recordings wouldn't follow the knob. Once 0.15.1 made the scenes loud, anyone listening over USB had no volume control. USB now follows MASTER, with its own peak limiter, and is silent at MASTER 0.

`tests/host/usbtap_test.c` pinned the old rule but had been rendering silence since FM1 Dark replaced AISLING's pieces, so it never failed. It now starts each scene as the renderer does and checks that there is sound. It fails on the old code (148 failures) and passes on the new. It is now part of `check_dark.sh`.

**Distance opened.** Distance's low-pass on the whole mix ran from 12.8 kHz straight down to 2.2 kHz. At the scenes' defaults it averaged 5.5 kHz, which was the main reason FM1 Dark sounded duller than AISLING. It is now 18 kHz × 2^(−2.44 d⁴):

| DISTANCE | 0 | 0.5 | 0.7 | 0.9 | 1 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Cutoff | 18.0 kHz | 16.2 kHz | 12.0 kHz | 5.9 kHz | 3.3 kHz |

**Louder:** the per-scene target is now −16 LUFS at MASTER's start (was −18), and all 74 scenes sit within 0.01 dB of it.

**Evolving ALGORITHM, on by default:** each position's nearest-sounding neighbours are measured by `tools/evolve_map.py` → `dark_evolve_map.h`, using the survey's timbre features on four scenes. The walk is in `dark_evolve.h`, the hand-over in `amb.c` (3 s breath out, the switch, 5 s in), and the pace (75–110 s by scene), display and Fixed option in `ui.c`.
- `dark_evolve_test`: from all 64 starts, 64 steps each, every step goes to one of the six nearest, never stays put or goes straight back, and reaches at least 12 positions. The walk is deterministic.
- In each hand-over's 100 ms loudness envelope, the largest change is no more than either voice's own movement left alone. Each case runs in a fresh process.

| Hand-over | Switch | Largest change during the breath | Either voice alone |
| --- | ---: | ---: | ---: |
| Scene 6, 1 → 10 | 3.00 s | 4.18 dB | 4.24 dB |
| Scene 41, 4 → 41 | 3.02 s | 2.51 dB | 2.28 dB |
| Scene 64, 36 → 51 | 3.02 s | 3.03 dB | 3.32 dB |

- `dark_evolve.amb` (screen simulator, 253 s):
  - Evolving is on at start.
  - Scene 1 moves 1 → 25 after 75 s, and the engine voice follows.
  - It then moves 25 → 17, skipping 1, which it had just played.
  - Fixed holds 17 for 100 s.
- Device emulator, 92 s: the drone breathes out at 79 s while the scene plays on (the mix dips from −13 to about −23 dB for about 2 s), and the screen then shows V25/64 Ember Veil · Evolve. The release's `fm1-dark-0.16.0-evolve-demo.mp3` is that moment.

**Checks:**
- `check_dark.sh` passes.
  - The legacy-audio baseline was re-recorded for the open Distance and the −16 LUFS target. MIDI is unchanged.
- The sound gates pass:
  - `scene_levels.py --check` (0.01 dB);
  - `scene_trims.py --check` (1.35 dB at worst);
  - `engine_survey.py` (all four gates);
  - `evolve_map.py --check`.
- Emulator, standard profile, 160 MHz, all 64 positions on scenes 64 and 6, both flash chips: 128 runs per chip, 0 late halves, slowest block 5,327 µs.
- RAM 98,264 B of 98,304. The 8 KiB pool reserve holds.

## 0.16.1: the FM-1 mutes itself while a computer reads USB audio

While a computer reads the FM-1's USB audio, the FM-1's own output (speaker and jack) fades out over a straight 30 ms ramp, the same way a plugged-in jack silences the speaker. It fades back in 0.5 s after the computer stops reading, so a brief stall on the computer side doesn't blip the speaker. The screen says *USB AUDIO · FM-1 muted* or *FM-1 on*.
- **Signal:** the USB stream's own state (`uac.feed`: interface alt 1, configured, and packets taken). Plugging in a cable for MIDI or power alone doesn't mute.
- **Engine:** `en_dev_mute` gain on the analogue pair only (`amb.c`). The USB pair and the screen's scope are untouched.
- **Test:** `usbtap_test`, all 74 scenes, each muted from 10 s to 20 s:
  - the USB samples are identical to an unmuted run;
  - the FM-1's output is exactly 0 from 46 ms after the mute;
  - the first 5.8 ms still sound (a fade, not a click);
  - 0.5 s after unmuting, the samples are identical to the unmuted run.
  - Before the change, all 74 scenes failed; after it, 0.
- **Checks:** `check_dark.sh` passes. RAM 98,264 B of 98,304, unchanged.
- **Emulator stress:** strict profile, scenes 64 and 6, all 64 positions, P25Q80 and UC25HQ80 flash, 0 late halves.
