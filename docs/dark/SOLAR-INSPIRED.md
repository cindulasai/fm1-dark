# Solar-inspired scenes for FM1 Dark

This is an original digital drone layer for the M-VAVE FM-1. It borrows broad ideas from long-form analog drone instruments—several sustained voices, slow beating, sparse upper entries and movement inside held tones—without copying Solar 42 presets, patch data or circuitry. The Solar 42 is fully analog sound hardware; an FM-1 firmware cannot be a 95–99% reproduction of its circuit or sound.

## What is in this build

Scenes **32–47** are sixteen individually written drone scores. Each score defines six source roles, a scale and root, a different upper-voice schedule, filter range, motion rate, stereo placement and return behavior. Each starts from a low, stable foundation. Higher voices enter later, leave gaps, or return after the opening. These are complete parent scenes, not sixteen names over one shared preset.

The sound layer has six independently phased banks. Each combines its authored primary wave with a palette-selected companion and a very quiet, separately tuned third oscillator. Slow, small detuning creates audible beating without letting the bass foundation wander. A per-scene source filter shapes the banks before they join AISLING’s existing space and effect paths. Score time advances only while Play runs and stops during Hold.

**PRESETS** selects a parent scene. **ALGORITHM** offers 32 repeatable variations within each parent. Five oscillator palettes cycle through those variations; the remaining steps change the voicing of the returning Lead while leaving the parent score intact. Activity, Grit, Distance and Drift retain the existing FM1 Dark meanings and parameter IDs. The complete development tree therefore has 48 parents and 1,536 parent/variation combinations.

## Why this design

The official [SOLAR 42 overview](https://www.eltamusic.com/solar-42) lists six drone voices and two V/oct voices alongside noise, sample-and-hold and LFO sources. The [manufacturer's manual](https://www.eltamusic.com/_files/ugd/12d408_d4c9881033524945ae276dc3559589ff.pdf) identifies the audio instrument as fully analog apart from its touch control. Those facts motivate independent voices, continuous texture and long-lived motion. They do not make digital FM1 Dark equivalent to the analog product.

FM-1 source research included M-VAVE’s [official open-source repository](https://github.com/m-vave/fm1_open), Joakim Eriksson’s [FM-1 emulator](https://github.com/stevez0r/fm-1), and the FM-1 ambient-drone firmware [FRASIL](https://github.com/styvesgoupil/frasil). FRASIL’s independent voice motion suggested a useful design direction: let sustained notes evolve internally instead of relying on repeated note events. The more detailed Penumbra study is [here](PENUMBRA-STUDY.md). We retained AISLING’s scheduler, phrase memory, effects and platform, and wrote this source and its scene scores for FM1 Dark.

No Solar 42 audio, samples, banks, patches or recordings are included. No FRASIL or Penumbra drone code is copied. The engine and authored score tables remain under this repository’s GPL-3.0-only terms, with existing upstream notices preserved.

## Verification record

The 0.9 development package was run in Joakim’s existing `fm1-live` emulator at 160 MHz. The full Solar matrix tested each of the 16 scenes at algorithm positions 1, 28 and 32 for 32 seconds each. All 48 runs reported active Solar banks, nonzero audio, one boot, no crash and zero late audio blocks. The worst render was 3,128 µs; the nominal block period is 5,804 µs. Four separate runs passed Hold, Resume, MIDI Start and panel Play lifecycle checks. The exact package and logs are recorded in [VERIFICATION-0.9-dev.md](VERIFICATION-0.9-dev.md).

Automated timing and signal checks do not establish the sound's emotional impact, analog similarity or suitability for an extended performance. This report contains no human listening panel and no physical FM-1 test.
