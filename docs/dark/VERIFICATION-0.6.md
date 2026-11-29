# FM1 Dark 0.6 verification — 2026-11-29

## Exact delivery

`dist/fm1-dark.fwsc` and `dist/fm1-dark-0.6.fwsc`: **611800 bytes**, SHA-256 `acd60d2fd08809455952d9799695d226946c65a65c77a3e26d061569bd97c26f`. Application image: **331536 bytes**, leaving 250028 bytes in the 581564-byte app slot. Main RAM: 96148/98304; pool: 333460/344064. Previous 0.5 firmware and its historical [verification](VERIFICATION-0.5.md) remain available.

Local Apple Silicon Mac checkout `/Users/bot/fm1_dark/fm1-dark`, independent branch based on AISLING `a29b1bea25ddc236d7e3798ceee35452e11a5c54`. The existing composer/emulator checkout was read only. No device was flashed, and nothing was pushed or published.

Build: `EN_JOBS=2 sh tools/build_dark.sh --release 0.6`; compiler JieLi pi32v2 using the adjacent pinned SDK/toolchain and task-specific Colima/Rosetta VM. RAM-text/no-calls, single-precision/no-soft-double, hardware-register scope and memory limits passed. Rebuild and `cmp dist/fm1-dark.fwsc build/aisling-0.6.fwsc` establish byte reproducibility; logs `build.log` and `reproducible-build.log` under `evidence/dark/expanded/`.

## Actual package in Joakim’s emulator

Executable `/Users/bot/Claude/Projects/fm1-composer/vendor/fm1-emu/fm1-live`, version 0.5.1(c7e47c4fc). Every run below uses the real package hash above with `--mhz 160 --midi none`. `tools/bench_dark.py` retains exact commands, input scripts, raw stereo audio, final panels, RAM and summaries. Timing comes from firmware `en_dbg`, resolved from this exact build's `amb.dis`; a 256-frame block has nominal 5804 us budget.

- **32 parent runs ×45 seconds**: select parent, Play, tap/release key, Tension, Grit, Drift, Activity and Distance. All produced nonzero audio, zero late halves, one boot and no recorded crash. Maximum across parents: **5037us**.
- **15 generated runs ×120 seconds**: five engine-building-block variations for each of scenes 0, 13, 26. Includes key, Tension, all four macro maxima, Hold at60s/release90s, Stop110s. All produced nonzero audio, zero late halves, one boot and no recorded crash. Maximum: **5347us**.
- **One 120second timed-LCD integration** (`FM1_LCD_TIMED=1`): generation, keys, octave buttons, HOME view changes, parent/variation changes, Blend/Restart, macro endpoints, Hold and Stop. Zero late halves, one boot, no recorded crash; max **5390us**.
- **45-second actual binary preview**: three scene/visual families, algorithm changes, keys, Tension, Grit, Drift and octave. Zero late halves, one boot, no recorded crash; max **4687us**. `dist/fm1-dark-0.6-preview.mp4` is 480×480,10fps,H.264/AAC,45s and passed FFmpeg decode. The film audio stream already includes boot padding: 1984500 frames at 44100 Hz, first signal 3.0068 s after Play 3.000 s. No extra delay was added. Original frames/audio and encode/ffprobe evidence are under `film/`.
- **Actual SAVE/reload**: a 26-second run edited parent 31 to internal variation 7 (display 8), octave +1, macros [54,92,82,78], then stopped/saved. A fresh 7-second process loaded the same task-owned 1 MiB flash file with no inputs. RAM values matched exactly before/after; panels and summary in `persistence/`. The earlier final-code octave capture is part of this test; the standalone pre-compatibility capture remains explicitly historical.

Parent timing table (all late halves0, boots1, crash_seen0):

| Scene index | Parent | Max render us |
| ---: | --- | ---: |
| 0 | Glass Orbit | 4860 |
| 1 | Pale Signal | 4024 |
| 2 | Sleep Satellite | 4945 |
| 3 | Ash Chapel | 4576 |
| 4 | Bone Lantern | 4804 |
| 5 | Last Procession | 4521 |
| 6 | Rust Horizon | 4645 |
| 7 | Star Foundry | 4886 |
| 8 | Violet Estuary | 4078 |
| 9 | Moth Antenna | 4260 |
| 10 | Frozen Meridian | 4244 |
| 11 | Tidal Observatory | 4282 |
| 12 | Opal Sleep | 4141 |
| 13 | Sepulchral Choir | 4157 |
| 14 | Cinder Rosary | 4302 |
| 15 | Drowned Reliquary | 4061 |
| 16 | Witchlight Vespers | 4471 |
| 17 | Ossuary Glass | 4624 |
| 18 | Blackwater Vigil | 3642 |
| 19 | Thorn Benediction | 4402 |
| 20 | Absent Congregation | 3979 |
| 21 | Bell Without Tower | 4119 |
| 22 | Ion Furnace | 5037 |
| 23 | Vacuum Cathedral | 3811 |
| 24 | Neutron Loom | 4547 |
| 25 | Derelict Array | 3992 |
| 26 | Basalt Reactor | 4898 |
| 27 | Eventide Machine | 4286 |
| 28 | Quasar Wound | 4433 |
| 29 | Magnetar Dust | 4459 |
| 30 | Redshift Hull | 3599 |
| 31 | Pulsar Terminus | 4478 |

Generated and integration timing details: `engines/summary.json`, `integration/summary.json`; the package hash is recorded in every summary row. Superseded development runs are in explicitly named provisional folders and are not evidence for the delivered binary.

## Host checks

`sh tools/check_dark.sh` exits 0; `evidence/dark/expanded/final-checks.log` records:

- All 32 parents: bounded nonzero audio, one-key invitation followed by answer-role notes, all emitted lead notes in scale, four control extremes/clamping, quiet-Activity invitation/reply, Blend keeps clock and reaches target, Restart returns motif/arrangement to Emerge.128 scene/control endpoint pairs have different output; equal-setting fingerprints first match in identical forked process state.
- 32 standalone texture programs: deterministic/distinct output, bounds/DC limits, responsive Drift/Grit/Tension, all five synthesis modes distinct and reproducible.
- 1,024 generator payloads: repeatability, distinct data, valid parameter ranges, in-scale motifs, positive durations, bounded texture definitions, and unique played-lead patches across 32 variations per parent. Family counts 8/12/12. This validates 1,024 combinations; it does not claim every combination was run in the CPU emulator.
- Production signed sine boundaries, tiny negative phases, ordered rapid scene updates and the strongest generated FM example pass UBSan/array-bounds checks. A negative shift in inherited fast-math was corrected to unsigned; the existing fastmath accuracy test passes. AddressSanitizer could not initialize on this Mac: the retained process sample shows a runtime shadow-memory initialization lock before main. ASan is not claimed passed.
- Real app UI scenario: PRESET-only parent selection, SELECT Tension clamps/independence, ALGORITHM variation wrap, four macro positions retained through generation, saved per-parent variation restore, octave clamps/lights in both views, four scene pages, Blend/Restart, Play/Stop and overlapping-key ownership. Actual screenshots were inspected. Rendered animations change frames in all three visual families.
- 32-scene storage retention, saved variants/globals/loops, malformed records, newest-legacy-save migration/corruption fallback and **60 real-NOR erase/program power-cut boundaries**, with repeated failure after reboot and successful retry. The committed complete snapshot remains recoverable. Safe flash map avoids samples/panel/OTA regions. Storage and legacy USB link bounds/copy/swap/reset tests pass.
- OTA tests against the delivery package pass staging, identity/CRC validation, commit, boot cleanup and aborted transfers; final-package log `ota-final-package.log`.

## Audibility evidence and listening exports

Eight45-second endpoint WAV/CSV pairs are in `dist/listening-v0.6/controls/`; exact source/renderer hashes and metrics are in `control-analysis.json`. Activity 0 versus 100 produces 0 versus 537 sequencer note-ons. Distance RMS differs −0.65dB while centroid changes 1851→980Hz and stereo correlation 0.830→0.642. Drift spectral flux rises about 16.5% in this fixture, with RMS change −0.36dB. These describe measurable consequences, not subjective listening quality.

The isolated drive test measures a 0.005-amplitude 100 Hz sine: full Grit harmonic ratio 11.46%, RMS/input 0.991, quiet 0→100→0 transition peak 0.005003. Quiet amplitudes 0.001–0.5 retain settled RMS/input 0.980–0.998, with silence/DC checks. In the complete engine Grit can raise RMS by about 5.14dB because it also changes synthesis coupling; it is not a globally loudness-normalized mix. Grit samples should be compared at matched playback level.

32 native C-engine parent WAVs are 180 seconds each;15 generated examples are 90 seconds each. Each includes a key invitation 45–46s. CSV note events and [listening guide](../../dist/listening-v0.6/README.md) accompany them. These are host renders, clearly separate from actual CPU-package captures. No reference recordings/presets/tunes are used.

## Limits and retained sources

Default emulator JIT timing at 160 MHz is used, with a timed-LCD test; calibrated strict interpreter and physical hardware were not tested. No hours-long device soak, analog-output validation, human listening panel or usability study was performed. Musical appeal and haunted/psychedelic impact require audition. The existing broad AISLING suite still has incompatible golden sounds/preset/UI/pack assumptions and is not described as green; the focused Dark gate above is green.

The 32-parent bank replaces live external pack switching. Legacy USB whole-project/raw-flash transfers are refused safely because their format cannot represent the expanded project; bounded legacy slot commands remain. Native SAVE preserves 32 edited parent memories and each selected variation, rather than 1,024 edited slot copies. See [storage details](SCENE-STORAGE.md).

AISLING scheduler, phrase memory and platform remain the base. Niagara-adapted drive notices, LIRA-8 BSD notice and all upstream license files are retained. [Provenance](PROVENANCE.md), [source study](LIRA-STUDY.md) and [scene library](SCENE-LIBRARY.md) distinguish inspiration, original code and actual implementation. Corresponding source is supplied in `dist/fm1-dark-source.tar.gz`.
