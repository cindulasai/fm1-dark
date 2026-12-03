# FM1 Dark 0.9 development verification

This report covers a local development build, not a public release or a hardware installation. The 0.8.0-rc1 public package and its historical report remain unchanged.

## Package and target build

- Package: `build/fm1-dark-0.9.fwsc`, **611,828 bytes**.
- SHA-256: `0a205ed1533a5d69bf519be9eaf4f98e845afdc37933fd1c70e06e7af18553a9`.
- Device identity: `FM-1_108000900`.
- App image: **362,184 bytes**; `.data + .bss`: **92,464 / 98,304 bytes**; pool: **334,108 / 344,064 bytes**.
- RAM flash routines: **909 instructions**, with no calls. No software double-precision routines. Register access stays in `hal/`.
- Build command: `EN_JOBS=2 sh tools/build_dark.sh --release 0.9`.

## Joakim's FM-1 emulator at 160 MHz

Native `fm1-live` 0.5.1 (`c7e47c4fc`), timed LCD enabled. Every run loaded the exact package above. The benchmark read firmware timing, crash and Solar bank-level values back from the emulator's RAM.

| Check | Runs | Per run | Result |
| --- | ---: | ---: | --- |
| Solar scenes 32–47 at algorithm positions 1, 28 and 32 | 48 | 32 s | All produced nonzero audio and active Solar banks; no crashes or late blocks. |
| Hold | 1 | 32 s | Score stopped near 16 s while frozen; playback remained active. |
| Resume | 1 | 44 s | Score resumed to about 28 s; the expected third bank returned. |
| MIDI Start | 1 | 28 s | Grid restarted and the held key remained active. |
| Panel Play restart | 1 | 22.5 s | Grid restarted and playback remained active. |

Across all **52 emulator processes**, each booted once, no process recorded a crash, and the late-audio-block count was zero. The 48-scene matrix's maximum render was **3,128 µs**; the nominal 256-frame block period is **5,804 µs**. No measured run exceeded the nominal period. The maximum measured peak was below full scale. Exact per-case inputs and metrics are in [`evidence/dark/solar-0.9/solar/summary.json`](../../evidence/dark/solar-0.9/solar/summary.json) and [`evidence/dark/solar-0.9/solar-lifecycle/summary.json`](../../evidence/dark/solar-0.9/solar-lifecycle/summary.json).

This is evidence from the emulator's timing model, not a claim about analog sound, real-device timing or subjective long-listening quality.

## Host and interface checks

- All 48 scenes generated bounded audio, an in-scale reply and four responsive macro controls. **192 scene/control pairs** changed rendered audio; parameter limits clamped correctly.
- All 16 Solar scenes rendered at least two sustained banks. Their authored score tables, scales and control ranges were checked.
- Solar source tests passed for the six-pair drone, 32 distinct score arrangements, five oscillator palettes, measured 0.12 Hz beating, Hold/Resume, restart continuity, manual in-scale reply and controls.
- Scene storage passed for **48 scenes**, four snapshots and interruption/fallback cases.
- Legacy 0–31 twelve-second WAV and MIDI outputs remained byte-identical to the 0.7 hashes.
- The scene browser scenario passed through scene 47 and wrapped to scene 0. Performance and motion UI scenarios, four animated family screenshots, package/config/site checks, and host OTA staging passed.

The repository's older [0.8.0-rc1 verification report](VERIFICATION.md) records results for that release package. No physical FM-1 was flashed for this development build.
