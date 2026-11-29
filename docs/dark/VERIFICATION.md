# FM1 Dark 0.5 verification — 2026-11-29

## Delivered artifact

`dist/fm1-dark.fwsc`, 611800 bytes; SHA-256 `6a5349ea5fed337e187563e11bb61791d87d80b4b95553f35fbd07218bc76f6c`.

Firmware source changes: `firmware/src/app/dark_visual.h`, the Listen view in `ui.c`, original hybrid texture layer `firmware/src/dsp/dark_texture.h`, its integration in `amb.c`, and scene-specific spatial/noise settings. Scheduler and in-scale phrase memory remain AISLING’s. [Sound/source research](SOUND-DESIGN.md) records pinned FRASIL, GR!MM, ChoralRoot and Niagara source checkouts.

`tools/build_dark.sh --release 0.5` passed. Repeating the build produced an identical package (`cmp dist/fm1-dark.fwsc build/aisling-0.5.fwsc`, exit 0). Build logs: `evidence/dark/texture/build.log` and `reproducible-build.log`.

- Firmware image: 300984 bytes.
- RAM .data+.bss: 93732 / 98304 bytes; pool: 333152 / 344064 bytes.
- RAM render section, no software-double routines and HAL register-access checks passed.

## Actual firmware emulator runs at 160 MHz

Executable: `/Users/bot/Claude/Projects/fm1-composer/vendor/fm1-emu/fm1-live`, version `0.5.1 (c7e47c4fc, 2026-11-14)`, Mach-O arm64. Runs use the real package above, not a replacement host program.

Each scene ran in fresh state twice: a 45 s functional run and a 180 s stress run. Both used `--fwsc ... --mhz 160 --midi none --bench ...`. Exact command/input scripts are saved beside each result under `evidence/dark/texture/emulator/<0..7>/` and `soak/<0..7>/`.

The 45 s run selects the scene, presses Play, taps/releases a key, then increases Grit and Drift. The 180 s stress run sets Grit, Drift, Activity and Distance to 100 in turn, holds sound at 90 s, releases Hold at 120 s and stops playback at 170 s. Each scene completed with audible/nonzero samples, **zero late audio halves, one boot and no recorded crash**.

The table reads each final RAM image’s `en_dbg` struct (magic `0x44424731`, address resolved from that build’s `amb.dis`). A 256-frame audio block has a nominal 5804 us budget. Timings are emulated, not measured on hardware.

| Scene | 45 s max render us | 180 s stress max render us | Late halves in either run | Boots per run | Recorded crash |
|---|---:|---:|---:|---:|---:|
| Glass Orbit | 4741 | 5623 | 0 | 1 | 0 |
| Pale Signal | 3960 | 4494 | 0 | 1 | 0 |
| Sleep Satellite | 4563 | 5108 | 0 | 1 | 0 |
| Ash Chapel | 4203 | 4796 | 0 | 1 | 0 |
| Bone Lantern | 4699 | 5248 | 0 | 1 | 0 |
| Last Procession | 4437 | 4773 | 0 | 1 | 0 |
| Rust Horizon | 4264 | 5130 | 0 | 1 | 0 |
| Star Foundry | 4543 | 5344 | 0 | 1 | 0 |

Summaries: `evidence/dark/texture/emulator-summary.json` and `stress-summary.json`. Per-scene audio, final RAM and screen captures are retained locally. Regenerable raw audio/RAM/PPM files are excluded from Git/source archives; logs, JSON and selected PNGs are retained.

A separate **60 s test with `FM1_LCD_TIMED=1`** exercised animation, keys, Grit/Drift, switching HOME to controls and back, switching families and Stop. It had zero late halves, one boot, no recorded crash and a 4741 us maximum render. Evidence: `evidence/dark/texture/lcd-timed/`.

The **37 s preview capture** switches Glass Orbit → Ash Chapel → Rust Horizon and includes a key invitation. Its RAM report had zero late halves, one boot, no recorded crash, maximum render 4609 us. The actual LCD frames and audio form `dist/fm1-dark-preview.mp4`: H.264 480×480, 10 fps, stereo AAC, 37.000 seconds, successfully decoded. The capture’s raw audio begins at 138.3 ms after boot; the video adds that measured delay for alignment. FFmpeg encode/decode and ffprobe evidence is in `evidence/dark/texture/film/`. No generated mock screen or reference recording is used.

## Host acceptance checks

`tools/check_dark.sh` exited 0; log `evidence/dark/texture/final-checks.log`.

- All eight scenes: bounded audible output, in-scale answer-role note events after a one-key invitation, 0/100 controls, output differences across all 32 scene/control pairs. Identical-setting fingerprints are first checked equal using identical forked state; invalid control inputs clamp to 0/100.
- Blend retains the running bar and reaches its parameter target; Restart restores the scene air and Emerge arrangement state.
- Real app input scenario: initially stopped, Play starts it, overlapping black/white keys keep the held note sounding until released, Grit and Drift reach expected values, scene selection works, and Stop works.
- Actual rendered images change over time in all three visual families. Selected host and emulator screenshots were inspected for readable labels, clipping and layout. Controls remain visible in Listen; HOME restores explanatory sliders.
- Standalone texture tests: eight programs render deterministic, distinct audio; Drift and Grit change it; finite/bounded samples and mean DC limits pass. The layer has a private RNG; no reference engine’s source or sample/preset data is imported.
- Existing OTA package host test passes staging, CRC/identity checks, commit, boot cleanup and aborted-transfer behavior. No firmware was sent to a real device.

Exact in-scale/answer-role proof is a host-engine oracle. Emulator tests establish actual key/UI/audio operation and timing, but do not independently decode every MIDI note and prove its pitch class.

## Listening exports and review

Eight three-minute native C-engine renders, with a key invitation at 45 s, are in `dist/listening-v0.5/`, with MIDI event CSVs and a listening guide. `evidence/dark/texture/listening-analysis.json` records levels and spectral measurements. All renders contain nonzero audio and headroom below digital full scale. Different spectra/hashes establish different sound data; they do not prove emotional impact or musical quality.

Independent source review found and fixed an asynchronous Play/view race, then rechecked the program/knob smoothing. It found no remaining important defect in the reviewed changes. The reviewer inspected source and saved evidence rather than independently rerunning the suite. Earlier overlapping-key and fingerprint issues were fixed in 0.3; see its retained report.

## Limits

These are the existing emulator’s default JIT timing runs at 160 MHz, with an additional timed-LCD run. The slower calibrated strict interpreter was not run. Real-hardware instruction/cache/analog behavior is unverified; no physical FM-1 was flashed. No claim of hardware readiness follows from these results.

There was no human listening panel or usability study. Long-listening appeal, haunted/psychedelic impact and preferred balance still need audition. The three-minute stress runs are longer functional tests, not an hours-long hardware soak.

The legacy AISLING broad suite remains incompatible with changed golden sounds, presets, UI and pack expectations; it is not described as green. The focused Dark gate above is green. Initial compiler subprocesses intermittently crashed under QEMU; the task-specific Colima VM now uses Apple Rosetta Linux translation. One integration build also exposed an unavailable freestanding `string.h`; it was removed in favor of the existing platform declaration. Passing builds/tests above are after these corrections.

The earlier 0.3 report, with its exact historical package hash and evidence, remains in `VERIFICATION-0.3.md`. Nothing was pushed, published or deployed. Upstream notices remain in the tree and source bundle.
