# Independent source review

Reviewed by a fresh-context code reviewer against AISLING upstream a29b1bea25ddc236d7e3798ceee35452e11a5c54.

Findings fixed:
- Black/white keys could share a scale-degree ID and a release could stop a still-held key. The UI now tracks physical key ownership, ignores unrelated releases and restores a held fallback. The host regression failed before the fix (`keyboard-red.log`) and passes in `final-checks.log`.
- Audio control fingerprints lacked a same-setting repeatability oracle. Every comparison now forks from identical process state and first asserts equal output for identical settings. The previous failure is in `determinism-red.log`; final checks pass. Patch noise is explicitly seeded at engine boot.
- Restart evidence only checked continued playback. The test now checks restoration of the scene air and the Emerge arrangement state.
- The verification report was being written during review; it is now present.

Reviewer rechecked these fixes and reported no remaining important firmware bug in the reviewed changes. This was a source/log review, not an independent rerun of the firmware or emulator. Final package hash and emulator results are refreshed separately after rebuild.

## 0.5 texture and animation review

A separate review of the new visual/texture modules found an asynchronous Play/view selection race. It was corrected by selecting the view from the predicted `sp_tp.playing` transport state. The reviewer rechecked that fix and the bounded program/knob smoothing and reported no remaining important issue. Actual final-package timing is recorded separately in the 0.5 report.
