# FM1 Dark verification — 2026-11-29

## Actual CPU-emulator execution

Executable: `/Users/bot/Claude/Projects/fm1-composer/vendor/fm1-emu/fm1-live`, version `0.5.1 (c7e47c4fc, 2026-11-14)`, native Mach-O arm64.

Package: `dist/fm1-dark.fwsc`, 611800 bytes.
SHA-256: `f74caac734829b73ef6fafa97282877cdf1127d0fb56422de842cd778b8d51a7`.

Every run used `--fwsc dist/fm1-dark.fwsc --mhz 160 --midi none --bench 45000` and its own fresh emulator state. Exact input scripts and command lines are retained as `evidence/dark/emulator/<0..7>/command.txt`.

Input sequence per scene: select it through PRESETS at 3 s; Play at 4 s; tap/release C4 at 12/12.2 s; add 25 to Grit at 25 s and to Drift at 35 s. Actual panel captures show the selected scene and changed values; audio files contain nonzero output. The package was actually executed, rather than replacing it with the host simulator.

The table reads the firmware’s own `en_dbg` struct from each final emulated RAM image (magic `0x44424731`, address resolved from `build/amb.dis`). `late` counts an audio half missed by the firmware. One 256-frame audio block has a nominal 5804 us budget.

| Scene | Emulated time | Max render us | Late halves | Boots | Recorded crash | Speed vs real time |
|---|---:|---:|---:|---:|---:|---:|
| Glass Orbit | 45.002 s | 4515 | 0 | 1 | 0 | 4.56× |
| Pale Signal | 45.002 s | 3614 | 0 | 1 | 0 | 4.48× |
| Sleep Satellite | 45.002 s | 4296 | 0 | 1 | 0 | 4.48× |
| Ash Chapel | 45.003 s | 3883 | 0 | 1 | 0 | 4.37× |
| Bone Lantern | 45.000 s | 4425 | 0 | 1 | 0 | 4.34× |
| Last Procession | 45.002 s | 4100 | 0 | 1 | 0 | 4.42× |
| Rust Horizon | 45.002 s | 3925 | 0 | 1 | 0 | 3.36× |
| Star Foundry | 45.002 s | 4312 | 0 | 1 | 0 | 3.40× |

All eight had audible samples and nonzero RMS. See `evidence/dark/emulator-summary.json`, per-scene `run.log`, `bench.json` and `panel.png`. The raw audio and RAM captures are retained locally; they are regenerable and excluded from Git/source archives.

A separate 45 s binary run exercised scene list → Blend change → HOME → GLO Restart mode → next scene → help → HOME → EDIT restart → Stop. Its final RAM report also has `late=0`, `boots=1`, `crash_seen=0`, maximum render 4286 us. Selected actual emulator frames at 21, 25, 31, 33, 35 and 41 s, the audio and `timing.json` are in `evidence/dark/transitions/`. The 41 s frame shows READY after Stop; the help and Restart frames were visually inspected.

The first milestone was separately built and run at 160 MHz before adding the other scenes. Its binary, earlier screen/audio and logs are retained under `dist/fm1-dark-m1-glass-orbit.fwsc` and `evidence/dark/m1/`. The first attempted headless run mistakenly set `FM1_BENCH_NOKEYS=1`, which suppresses the entire supplied key script; it captured only silence at rest. It is retained as a failed harness attempt, not counted as a playing test. The corrected `active.log`/`active.png`/`active.raw` run contains sound and changed Grit/Drift values.

## Host acceptance checks

`./tools/check_dark.sh` exited 0; complete output is `evidence/dark/final-checks.log`.

- Eight scenes: audible bounded output; note events marked `LR_ANSWER` after a one-key invitation; all lead events in each scene’s scale; 0/100 control endpoints; transport stop/tails; Blend preserving the running bar; interpolation reaching its target; Restart accepted while running.
- All 32 scene/control pairs produce different rendered audio at 0 vs 100, from identical forked process state. Identical-setting fingerprints are first checked equal; this controls for random and oscillator histories. Out-of-range control values clamp to 0/100.
- Actual app input scenario: begins stopped, Play starts it, Grit changes from 12 to 52, Drift from 42 to 72, SELECT chooses scene 2, and Play stops it. An overlapping black/white-key regression verifies a held key remains sounding after its neighbor is released. Ready, playing, scene-list, Restart and help images are retained in `evidence/dark/ui/` and visually inspected for clipping and readable labels.
- The package’s existing OTA host test passes: staged-loader identity/CRC checks, commit path, boot cleanup and aborted-transfer behavior. No update was sent to a real device.

These are separate oracles. The exact in-scale/answer-role proof is a host engine test. The binary emulator test proves key-input/audio/UI operation and timing; it does not independently decode and validate every emitted MIDI note.

## Build and listening exports

`./tools/build_dark.sh --release 0.3` exited 0. A second build compared equal byte for byte with the delivered package (`cmp dist/fm1-dark.fwsc build/aisling-0.3.fwsc`, exit 0). Logs are `evidence/dark/readable-build.log` and `reproducible-build.log`. The final build also includes the independently reviewed key-ownership and patch-noise reset fixes.

- Firmware image 293480 bytes.
- RAM .data+.bss 93524 / 98304 bytes; pool 333152 / 344064 bytes.
- No software double-precision routines, register access restricted to HAL, RAM render section checks pass.
- Eight 180 s WAVs from the same native C engine, each with an invitation at 45 s, are in `dist/listening/`. The output sample bounds were asserted. Distinct patches/motifs/recipes are in `amb.c`; the WAVs have eight distinct SHA-256 hashes, different note counts and different spectral profiles. Those measurements demonstrate actual different renders, not a judgment of musical merit. See `evidence/dark/listening-analysis.json` and MIDI CSVs.

## Scope and limitations

- The original AISLING broad test runner was started during exploration; its first nine platform/math/USB checks passed. It was not a clean completed baseline: later tests compiled after Dark changes. The legacy runner reports failures against AISLING’s old golden sound, presets, UI flows and packfile expectations. Those tests were not rewritten to silently pass. Its full output is retained as `evidence/dark/legacy-suite.log`. The focused Dark checks above are the passing acceptance gate; do not describe the whole upstream suite as green.
- These runs use the existing emulator’s default JIT timing at a configured 160 MHz, not its slower hardware-calibrated strict interpreter. They do not establish real-hardware cycle or analog behavior.
- No physical FM-1 was flashed; hardware input calibration, USB/MIDI hardware, physical save recovery and hours-long soak remain untested. The local package-load and host OTA checks do not certify hardware installation.
- The new three-screen UI and its scripts were checked, but not usability-tested with children or adults. Long-listening appeal needs human audition. No automated metric proves that quality.
- Corresponding source, scripts and notices are supplied. The compiler/SDK remain adjacent pinned external build prerequisites. Nothing was pushed, published or deployed.
