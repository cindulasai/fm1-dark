# FM-1 installation audit

Scope: M-VAVE FM-1 only. Reviewed 2026-11-29. Emulator results do not guarantee physical-device safety, successful recovery or compatibility with every installed firmware.

## Official references

- [M-VAVE FM1 Workbench](https://open.m-vave.com/fm1-workbench): backup and power requirements, migration warnings and the official V15 return route. Its documented interface does not accept arbitrary external firmware files; do not describe it as an FM1 Dark uploader.
- [Official Open source](https://github.com/m-vave/fm1_open/tree/4c7496daac04a95ff10d1afdcc8f9ead2dbabc41): reviewed README and update validator at this fixed revision. This does not change our AISLING-based firmware into an Official Open SDK build.
- [M-VAVE downloads](https://www.cuvave.com/download): the current stock download is V16; the product page still lists V15. Check the actual file/version rather than treating those pages as interchangeable.

The source URLs, retrieval hashes and sizes are in [official-sources.json](../../evidence/dark/safety/official-sources.json). The reviewed `sdk/WebUpdate.js` SHA-256 is `8b24005fed8d69b8e5f68687a5948e4a028c670546a8a9053dac69c7d2749191`.

## Defect found and corrected

The historical v0.7 package advertises an 8,672-byte stored loader span but contains only its 8,644-byte payload at the end of the file. M-VAVE's current validator rejects the missing 28 bytes. This is a package-format compatibility defect; no physical damage was observed or tested.

`tools/fm1pkg_make.py` now emits the declared final padding. `tools/check_fwsc.py` checks identity, chip, directory and payload CRCs, offsets, overlapping entries, stored lengths and the required flash/loader entries. The firmware build validates the result before writing its package. Structural acceptance does not establish updater/device compatibility.

Old versioned binaries and backups remain unchanged for reproducibility. Do not recommend the historical v0.7 download for a hardware installation based on this audit. The padding-only test candidate is a development artifact, not a newly hardware-qualified release.

## What passed

- The official validator rejects historical v0.7 and accepts the corrected candidate. Its firmware and loader payloads are byte-identical; the package identity is preserved as `FM-1_353000700`. Candidate SHA-256: `86a8500aa93f9d226bed7d6ad16339fc5ce8c450e0612441ab8e092cbd991f43`, 611,828 bytes.
- Padding regression: loader lengths 1–65, including 32-byte boundaries. Truncated packages, damaged payloads and a non-FM1 identity are rejected.
- OTA staging: valid identity, loader CRC/readback, commit record, host disconnect and missing-success handling. Staging writes stay within `0xE0000..0xE4FFF`.
- Portable loader: writes/verify only the application area, preserves flash head `0x0000..0x3FFF`, refuses an incompatible key/damaged app header before erase, and skips identical sectors. Seven injected page-program interruptions retain the resume record; a new session completes the exact application with the head untouched. These are host-model tests, not a physical power-cut test.
- Installer simulation: model/identity checks, disconnects, stalled loader and resume handling. One existing cross-language package comparison was skipped because its separate `build/amb.fwsc` fixture was absent.
- Rescue simulation: supported Puya `0x856014` and UCUN `0xB36014`, refused unknown chips, backups and write-window checks. Actual vendor-package rescue fixtures and physical USB recovery were not run.
- Four native emulator runs: play/edit/Stop/SAVE then process restart on each supported flash model at 160 MHz with timed LCD. All 149 live parameters survived reload; the head and entire program remained byte-identical. Zero late halves, one boot per run, zero reported crashes; maximum render time 4,649 µs. Default JIT timing was used, not the calibrated strict interpreter.

[Native measurements](../../evidence/dark/safety/padding-candidate-native.json) · [OTA tests](../../evidence/dark/safety/ota-test.txt) · [loader tests](../../evidence/dark/safety/loader-test.txt)

## Hardware and listing gate

No physical FM-1 has been flashed, no on-device backup has been obtained, and installing from stock/another firmware and returning again remain unverified. Match the exact release package and its running USB identity during hardware acceptance. Keep projects, patches and samples backed up separately; formats are not interchangeable between instruments.

[The Firmware Hub's submission requirements](https://thefirmwarehub.com/submit/) require installation from V15 and another firmware, leaving again and real-device checks. Its form explicitly asks the submitter to confirm these happened. An emulator-only build cannot truthfully satisfy that requirement. Prepare its metadata and public source/release first; submit only after the required physical tests and ownership confirmation are actually completed.
