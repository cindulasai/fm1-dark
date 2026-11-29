# FM1 Dark

**A small instrument for strange places, remembered melodies, and sounds that keep moving.**

FM1 Dark turns the M-VAVE FM-1 into a dark ambient companion. Press Play and let a scene unfold. Play a few notes and give it room to answer. Move from a quiet, distant drone to rough, restless machinery with four familiar controls.

Use it to find a film-score atmosphere, start an experimental track, or spend an evening exploring one evolving sound. The aim is a living musical conversation: motifs return, textures shift, and silence has a place.

### ▶ [Try FM1 Dark in your browser](https://cindulasai.github.io/fm1-dark/)

No install, device or API key needed. Click **Start** in the emulator, then **PLAY** on its panel.

[![FM1 Dark running in the browser emulator, with numbered scenes and four main controls](docs/dark/browser-preview.png)](https://cindulasai.github.io/fm1-dark/)

[Download firmware · v0.8.0-rc1 preview](https://github.com/cindulasai/fm1-dark/releases/download/v0.8.0-rc1/fm1-dark-0.8.0-rc1.fwsc) · [Watch the v0.7 controls preview](dist/fm1-dark-0.7-preview.mp4) · [Explore the scenes](docs/dark/SCENE-LIBRARY.md) · [Control guide](docs/dark/PERFORMANCE-GUIDE.md)

## Your first minute

1. **Press Play.** Start with a comfortable volume and let the background settle.
2. **Tap a key, then release it.** The keys fit the scene’s scale. Leave a little space: the instrument remembers your invitation and develops an answer.
3. **Make it yours.** Turn Grit for a rougher edge, Distance for a larger space, or Drift for more movement. Turn PRESETS when you want another place to explore.

Press Play again to stop. Echo and reverb fade naturally. HOME switches between the animated listening screen and the main controls.

## Four controls, wherever you go

| Control | What you hear |
| --- | --- |
| **Activity** | From sparse automatic playing to more frequent notes and patterns. You can still play the keys at zero. |
| **Grit** | From a cleaner texture to driven, rougher sound with stronger interaction between its layers. |
| **Distance** | From close and direct to softer, darker, more spacious sound. |
| **Drift** | From steadier tones to more movement in the texture and stereo space. |

Try low Activity, moderate Distance and slow Drift for a spacious beginning. Bring up Grit gradually when you want the sound to push back.

## Choose a scene. Discover its other sides.

There are **32 original scenes** in three families:

- **Alien & Meditative:** suspended tones, glassy memories and room to breathe.
- **Ritual & Haunted:** low voices, uneasy intervals and repeating invocations.
- **Industrial & Cosmic:** metallic patterns, unstable harmonics and distant machinery.

**PRESETS chooses the scene. ALGORITHM explores 32 repeatable variations within it.** A variation changes a combination of voice, motif, rhythm, texture and effects. That gives you 1,024 selectable combinations across 32 composed starting points.

**SELECT changes Tension**, making the harmony and texture more unsettled. **OCT− / OCT+** move your played notes and their replies through the available octaves. **SEL** opens the scene list.

Scene changes use **Blend** by default, easing levels, tone and space into the next setting while effects tails continue. Press **GLO** to choose Restart instead. Hold **EDIT for 700 ms** to restart the current arrangement and motif memory.

The [scene library](docs/dark/SCENE-LIBRARY.md) describes each scene’s musical character.

## Go deeper when you want to

Each page labels the four knobs on screen. PRESETS, ALGORITHM and SELECT keep their usual jobs.

| Button | Shape this |
| --- | --- |
| **ENV** | How your played voice and its replies arrive, sustain and fade. |
| **LFO** | Repeating or wandering changes in tone, texture, loudness or pan. |
| **ARP** | Turn a held key into an in-scale repeating figure. |
| **SEQ** | Tempo, sequence length, note chance and evolution. Press again for the second lane. |
| **EDIT** | Balance Drone, Lead, Sequence 1 and Sequence 2. |
| **FX** | Echo, Cloud, Room and Feedback. Press again for the guide. |

**REC holds/releases the current sound. SAVE keeps your scene edits when the instrument is at rest.** Saving stores settings and scene memory; it does not record an audio file. Each scene remembers its chosen variation and edits. Return HOME for the four main controls.

For practical examples and exact control behavior, see the [performance guide](docs/dark/PERFORMANCE-GUIDE.md).

## Try the downloadable firmware

Test the `.fwsc` package with [Joakim Eriksson’s FM-1 emulator](https://github.com/joakimeriksson/fm1-emu), without flashing a device. From this repository:

```sh
fm1-live --fwsc dist/fm1-dark-0.8.0-rc1.fwsc --mhz 160 --midi none
```

On the configured development Mac, `./tools/play_dark.sh` opens the existing emulator. On another machine, set `FM1_EMULATOR` to your `fm1-live` executable before running that script. In the desktop emulator, Space controls Play and the panel knobs support dragging or scrolling.

**Current status:** the current release candidate is v0.8.0-rc1, with compact scene storage and preset numbers. Cross-scene retention of a deliberately entered sequence, reusable sequence save/load, and eight-channel expansion are upcoming features. The separate Solar-inspired instrument is reserved for `fm1-dark-solar` after this release is wrapped up.

## What has been tested?

This is an **emulator-tested preview**, with physical installation and rollback still unverified. The [device safety audit](docs/dark/DEVICE-SAFETY.md) explains the packaging checks and the remaining hardware acceptance work.

The [verification report](docs/dark/VERIFICATION.md) records the exact package, host checks and actual firmware runs in the native FM-1 emulator at a configured 160 MHz. It includes timing results and their limits.

FM1 Dark has been developed and tested in emulation; a real FM-1 has not been tested here. Back up existing device data before changing firmware: installations can replace another instrument’s saved project. Expanded whole-project USB backup is currently unavailable; see [storage details](docs/dark/SCENE-STORAGE.md).

## Build and contribute

FM1 Dark is written in C and builds for the FM-1’s JieLi **pi32v2** processor. Start with [BUILDING.md](BUILDING.md) for compiler and SDK setup. The local wrapper expects an adjacent toolchain directory, or explicit `JIELI_TOOLCHAIN` and `AC79_SDK` paths, plus a Python environment with Pillow.

```sh
./tools/build_dark.sh --release 0.8.0-rc1
./tools/check_dark.sh
```

The build emits `build/fm1-dark-0.8.0-rc1.fwsc`. Use the source tag and versioned package together when reproducing a result.

Useful bug reports include the firmware version, scene, variation, control settings and steps to reproduce what happened. Describe what you expected to hear or see, too. Suggestions grounded in a particular musical gesture are welcome.

## Built on generous work

FM1 Dark builds on [AISLING](https://github.com/stephencummins/fm1-aisling), retaining its generative scheduler, phrase memory, effects and platform foundation. Its drive adapts DSP from [Niagara Drift](https://github.com/evanyerburgh/niagara-drift). Parts of its oscillator interaction were informed by studying [LIRA-8](https://github.com/MikeMorenoDSP/LIRA-8). These are software adaptations and references, rather than claims to reproduce an analog instrument.

See [provenance](docs/dark/PROVENANCE.md) and [LICENSING.md](LICENSING.md) for authors, source revisions and retained notices. FM1 Dark is **GPL-3.0-only**; keep the corresponding source and license notices with redistributed firmware.
