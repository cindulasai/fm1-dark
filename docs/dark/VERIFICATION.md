# FM1 Dark 0.8.0-rc1 verification

This report applies to the public v0.8.0-rc1 package. For the newer local 48-scene development build, use [VERIFICATION-0.9-dev.md](VERIFICATION-0.9-dev.md); its package has not been published.

Emulator-tested preview for the **M-VAVE FM-1 only**. No physical device was flashed or qualified.

## Exact package

- File: `dist/fm1-dark-0.8.0-rc1.fwsc`, 611,828 bytes.
- SHA-256: `038996e5cc40a4b22f8ea825c3334a8c2c7cac2d3f8f0ae22660f22721e774ee`.
- Package/running identity configured by the release build: `FM-1_108000800`. USB product: `FM1 Dark FM-1`.
- Application: 343,816 bytes of a 581,564-byte slot. Main data/BSS: 88,244 / 98,304 bytes; pool: 334,108 / 344,064 bytes. Static headroom is not a measurement of worst-case stack depth.
- RAM flash routines: 909 instructions, no calls. HAL register-access check and absence of software double-precision routines passed. All three pinned AC79 SDK inputs match their expected SHA-256 values.
- Accepted by M-VAVE’s package validator at the [pinned official revision](DEVICE-SAFETY.md), including complete stored padding. Structural acceptance does not certify an installation route.

## Native CPU emulator

Joakim Eriksson’s existing `fm1-live` 0.5.1, configured for 160 MHz with timed LCD. These runs execute the package above. The current build’s `amb.dis` resolves `en_dbg` for each RAM dump.

| Test | Runs | Duration per run | Maximum render |
| --- | ---: | ---: | ---: |
| All 32 parent scenes, invitation and macro changes | 32 | 45 s | 4,956 µs |
| ENV/LFO/ARP/SEQ/mixer/macros, held key and Stop | 12 | 90 s | 5,912 µs |
| Scene/algorithm, octave and transition integration | 1 | 120 s | 5,599 µs |
| Play/edit/Stop/SAVE and fresh-process reload, two flash models | 4 | 22 s + 5 s per model | 4,649 µs |

**All 49 runs:** zero reported late halves, one boot per process and zero reported crashes. The first 45 also check nonzero audio; maximum measured peak across them was 0.943 full scale.

Four expressive cases exceeded the nominal 5,804 µs half-buffer period. The inherited platform renders a half ahead, and its late-half counter stayed zero. This is not a claim that every callback fits within one period or that physical hardware cannot underrun. Timing uses the default JIT model, not the calibrated strict interpreter.

Both emulated 1 MiB flash models—Puya P25Q80 and UCUN UC25HQ80—retained all 149 live parameters after explicit SAVE and process restart. This does not replace testing a physical flash chip.

[Scene measurements](../../evidence/dark/release-0.8.0-rc1/anchors.json) · [Expressive measurements](../../evidence/dark/release-0.8.0-rc1/performance.json) · [Transitions](../../evidence/dark/release-0.8.0-rc1/integration.json) · [Save/reload](../../evidence/dark/release-0.8.0-rc1/save-chips.json)

## Host and packaging checks

The focused Dark gate passed: bounded audio/control behavior, 32 × 32 deterministic variations, texture/drive, packed parameter codec, scene storage/migrations and failure cases, storage, expressive controls, arpeggiation, smoothing, scene-link handling, UI scenarios, changing animation frames and OTA staging. [Gate log](../../evidence/dark/release-0.8.0-rc1/host-gate.log).

The cleanup removed 71 compiler-identified unused UI helpers/tables. All 32 baseline 12-second WAV/MIDI pairs remained byte-identical; ten UI screenshots were also byte-identical before the deliberate preset-ordinal update. [Cleanup evidence](../../evidence/dark/cleanup/audio-regression.json). The refactor preserves sound rather than claiming an unmeasured improvement in clarity.

Package tests cover stored padding across 65 loader lengths, CRCs, truncated/damaged inputs and wrong-model rejection. SDK configuration tests reject changed inputs. USB descriptor tests passed with audio/MIDI and with the diagnostic CDC configuration. The read-only package checker runs during firmware build and browser export.

The portable update loader passed seven injected page-write interruptions and resumed to the exact application with the flash head untouched. Installer and rescue simulations and their skipped fixtures are detailed in [DEVICE-SAFETY.md](DEVICE-SAFETY.md). No physical power-cut result is claimed.

## Browser acceptance

Headless Chromium ran the exact package through Joakim’s browser CPU emulator at a selected 160 MHz. Play produced nonzero audio; the test sent a manual key press, turned Grit/Drift through the real panel hit targets, changed an FX parameter, saved the firmware state and reloaded the page. The Grit display was retained after reload; IndexedDB held four changed flash sectors for the exact package hash. No page errors occurred. A 390-pixel-wide outer layout had no horizontal overflow. This is not a real-phone touch or cross-browser certification.

[Local browser evidence](../../evidence/dark/release-0.8.0-rc1/browser-local.json). The reproducible optional test is `tests/browser/dark_page_test.py` (Playwright/Chromium required). It compares the same Ready-page parameter region before and after reload; Listen and Ready use different layouts.

The deployed page at https://cindulasai.github.io/fm1-dark/ passed the same browser flow. Firmware and corresponding-source downloads match both the site manifest and GitHub release digests. [Public browser result](../../evidence/dark/release-0.8.0-rc1/browser-public.json) · [Public download checks](../../evidence/dark/release-0.8.0-rc1/public-downloads.json). The release tag/source archive freeze the code; this later documentation records deployment acceptance without changing that firmware.

## Limits and remaining work

Physical installation from V15 and another firmware, leaving again, interrupted-update recovery, analog output and sustained hardware operation remain unverified. The Firmware Hub requires real-device acceptance before listing. The browser preview is checked separately and is not a hardware certification.

Authored sequences retained across presets and reusable sequence save/load are not implemented in this preview. Eight-channel expansion is also deferred. Existing scene edits/variation/captures are per-scene memories. No subjective listening-panel result or analog-synth match is claimed. The retired broad AISLING site/plugin suite is not the focused Dark acceptance gate.

Historical results: [v0.7](VERIFICATION-0.7.md), [v0.6](VERIFICATION-0.6.md), [v0.5](VERIFICATION-0.5.md). Those reports apply to their recorded packages.
