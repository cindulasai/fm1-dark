# Public preview scope

The current milestone is FM1 Dark 0.8.0-rc1 for the M-VAVE FM-1: 32 scenes, 32 variations per scene, the existing performance controls and per-scene edits/captures, compact storage, preset ordinals, and a real-firmware browser testing page.

Solar is parked in a separate local repository; its eventual public name is `fm1-dark-solar`. No Solar or other-device development is included in this release.

This is an emulator-tested preview. The exact package, 49 native emulator runs, host regressions, measured limits and unfinished features are recorded in [VERIFICATION.md](VERIFICATION.md). Source cleanup preserves the established audio; it is not a claim of improved subjective sound quality.

Cross-preset authored sequence retention, reusable sequence save/load and eight-channel expansion remain upcoming work. A stable hardware-qualified release and The Firmware Hub listing also require physical installation/rollback acceptance. Do not label those requirements complete based on the preview.

Build/export/publishing steps are in [RELEASING.md](RELEASING.md); the official-package audit and hardware limitations are in [DEVICE-SAFETY.md](DEVICE-SAFETY.md). The README is the user-facing starting point. Historical packages remain available at their original versions.
