# FM1 Dark

Free, open-source hobby project. No affiliation. Made with ❤️ for the love of music.

**A generative music instrument for dark ambient on the M-VAVE FM-1.**

### ▶ [Play FM1 Dark in your browser](https://cindulasai.github.io/fm1-dark/)

Click **Start** in the emulator, then **PLAY** on the panel.

[Play FM1 Dark in your browser](https://cindulasai.github.io/fm1-dark/) · [Download firmware](https://github.com/cindulasai/fm1-dark/releases) · [Voicing guide](docs/dark/DRONE-VOICINGS.md)

[![FM1 Dark running in the browser emulator, with numbered scenes and four main controls](docs/dark/browser-preview.png)](https://cindulasai.github.io/fm1-dark/)

Press Play and the instrument generates evolving drones, rhythms, and melodies. Tap a key to invite an in-scale reply, or leave a scene playing and hear how its motifs develop over time. Four controls let you shape the music as it unfolds.

Use it to find a film-score atmosphere, start an experimental track, or spend an evening exploring one evolving sound. The aim is a living musical conversation: motifs return, textures shift, and silence has a place.

[Firmware Hub](https://thefirmwarehub.com/firmware/fm1dark/) · [Watch the v0.7 controls preview](dist/fm1-dark-0.7-preview.mp4) · [Explore the scenes](docs/dark/SCENE-LIBRARY.md) · [Control guide](docs/dark/PERFORMANCE-GUIDE.md)

## Music that travels (1.1)

Leave a scene playing and it unfolds in **movements** of 20 to 40 minutes. Each movement:
- emerges from the dark;
- opens in four terraces;
- develops its theme;
- reaches a summit;
- dissolves and rests on the home chord before the next begins.

No two movements share a shape, and every PLAY starts a new journey. The stage shows at the right of the home screen. Evolve at 0 turns it off. [How the Journey works](docs/dark/JOURNEY.md)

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

FM1 Dark includes **74 original scenes**. Start at preset **57, Abyssal Lung**, to try the eighteen deep-drone scenes. Pressure, Reed and Interference each approach darkness differently, from deep sustained bass to wavering harmonics and slow sidebands. [Research and scene guide](docs/dark/LONG-LISTENING.md)

- **Alien & Meditative:** suspended tones, glassy memories and room to breathe.
- **Ritual & Haunted:** low voices, uneasy intervals and repeating invocations.
- **Industrial & Cosmic:** metallic patterns, unstable harmonics and distant machinery.
- **Solar / Haunted:** broad low foundations, independently beating voices and slowly arriving upper tones.

**PRESETS chooses the scene. ALGORITHM changes the drone voice and its treatment.** Each scene offers 64 positions. Positions 1–32 are eight voicings across four treatments. Positions 33–64 are **32 drone engines**, from Soviet negistor choirs and Buchla gates to tanpura strings and decaying tape, each playing the scene's own notes. From 0.16 ALGORITHM **evolves on its own** by default, moving slowly to the nearest-sounding position while the song plays on; Live Tools sets it to Fixed. [Drone engine guide](docs/dark/DRONE-ENGINES.md) The scene sets the musical material and starting voice. Turning ALGORITHM changes oscillator color, tuning spread, filter shape, and echo and room sends.

**SELECT changes Tension**, making the harmony and texture more unsettled. **OCT− / OCT+** move your played notes and their replies through the available octaves. **SEL** opens the scene list.

Scene changes use **Blend** by default, easing levels, tone and space into the next setting while effects tails continue. Press **GLO** to choose Restart instead. Hold **EDIT for 700 ms** to restart the current arrangement and motif memory.

**Listening over USB:** when a computer starts reading the FM-1's USB audio, the FM-1's own speaker and jack fade out, the same way a plugged-in cable silences the speaker, and the screen says *USB AUDIO · FM-1 muted*. MASTER sets the USB level. When the computer stops reading, the FM-1 comes back after half a second.

The [scene library](docs/dark/SCENE-LIBRARY.md) describes each scene’s musical character.

## Go deeper when you want to

Each page labels the four knobs on screen. PRESETS, ALGORITHM and SELECT keep their usual jobs.

| Button | Shape this |
| --- | --- |
| **ENV** | Envelope and [Lead Pitch](docs/dark/LEAD-AND-DRONE.md). Switch between Off, Legato and Scene glide. |
| **LFO** | Repeating or wandering changes in tone, texture, loudness or pan. |
| **ARP** | Turn a held key into an in-scale repeating figure. |
| **SEQ** | Tempo, sequence length, note chance and evolution. Press again for the second lane. |
| **EDIT** | Press repeatedly for Mixer, Lead Sound, Drone Sound, Drone Layers, and Drone Space and Beat. Hold to restart the scene. |
| **FX** | Echo, Cloud, Room and Feedback. Press again for the guide. |

**REC holds or releases the current sound. SAVE keeps the scene settings and pattern when the instrument is at rest.** Drone Layer edits and A/B versions stay in the current session. Return HOME for the four main controls.

Tap **EDIT** through the mixer, Lead sound and Drone sound to reach [Drone Layers](docs/dark/DRONE-LAYERS.md). Shape up to eight voices with individual level, tone, motion, beat and room controls.

Hold **SEL** to open [Live Tools](docs/dark/LIVE-TOOLS.md) for mute and solo, motif hold, reply controls and A/B comparison. For examples of the main controls, see the [performance guide](docs/dark/PERFORMANCE-GUIDE.md).

## Try the downloadable firmware

Test a `.fwsc` package with [Joakim Eriksson’s FM-1 emulator](https://github.com/joakimeriksson/fm1-emu), without flashing a device. The browser emulator and release downloads include 74 scenes.

```sh
fm1-live --fwsc fm1-dark-0.14.0.fwsc --mhz 160 --midi none
```

On the configured development Mac, `./tools/play_dark.sh build/fm1-dark-0.14.0.fwsc` opens the specified build in the existing emulator. On another machine, set `FM1_EMULATOR` to your `fm1-live` executable before running that script. In the desktop emulator, Space controls Play and the panel knobs support dragging or scrolling.

**Release status.** 1.1 adds the Journey to the first production release (1.0) for the M-VAVE FM-1. 1.1.1 makes it about twice as light in the browser and desktop emulators: the firmware now sleeps between interrupts, as the stock firmware does, and the emulators skip the time it sleeps (on the FM-1 itself, it saves power). FM1 Dark has been installed and played on an FM-1 since 0.15. Every release still passes the full host checks, all 64 ALGORITHM positions on both flash chips at 160 MHz with no late audio, and 30-minute soaks of the real firmware in the emulator. Open Lead Pitch and select Off for direct note attacks.

## What has been tested?

Each release is checked in two places: on the host (every test in `tools/check_dark.sh`, the loudness and repetition gates) and on the real firmware in the FM-1 emulator (CPU stress on every ALGORITHM position, long soaks). FM1 Dark has also been used on a physical FM-1 since 0.15. The [device safety audit](docs/dark/DEVICE-SAFETY.md) explains the packaging checks and the remaining hardware acceptance work.

The [1.1.2 verification report](docs/dark/VERIFICATION-1.1.2.md) ([1.1.1](docs/dark/VERIFICATION-1.1.1.md), [1.1](docs/dark/VERIFICATION-1.1.md), [1.0](docs/dark/VERIFICATION-1.0.md)) records the exact package, the host gates and the firmware runs in Joakim Eriksson’s FM-1 emulator at 160 MHz (CPU stress on both flash chips, 30-minute soaks that confirm the music is still playing and evolving).

Back up existing device data before changing firmware: installations can replace another instrument’s saved project. Expanded whole-project USB backup is currently unavailable; see [storage details](docs/dark/SCENE-STORAGE.md).

## Build and contribute

FM1 Dark is written in C and builds for the FM-1’s JieLi **pi32v2** processor. Start with [BUILDING.md](BUILDING.md) for compiler and SDK setup. The local wrapper expects an adjacent toolchain directory, or explicit `JIELI_TOOLCHAIN` and `AC79_SDK` paths, plus a Python environment with Pillow.

```sh
./tools/build_dark.sh --release 0.14.0
./tools/check_dark.sh
```

The build emits `fm1-dark-0.14.0.fwsc`. Use the matching source revision and package together when reproducing a result.

Useful bug reports include the firmware version, scene, variation, control settings and steps to reproduce what happened. Describe what you expected to hear or see, too. Suggestions grounded in a particular musical gesture are welcome.

## Built on generous work

FM1 Dark builds on [AISLING](https://github.com/stephencummins/fm1-aisling), retaining its generative scheduler, phrase memory, effects and platform foundation. Its drive adapts DSP from [Niagara Drift](https://github.com/evanyerburgh/niagara-drift). The Solar-inspired source is an original six-pair digital drone engine, informed by the voice layering and slow motion described in the [ELTA SOLAR 42 manual](https://www.eltamusic.com/_files/ugd/12d408_d4c9881033524945ae276dc3559589ff.pdf) and by FM-1 drone work such as [FRASIL](https://github.com/styvesgoupil/frasil) and [Penumbra](https://github.com/MadMooneyham/Penumbra). These sources inform design choices; FM1 Dark contains no Solar 42 presets or copied drone implementation.

See [provenance](docs/dark/PROVENANCE.md) and [LICENSING.md](LICENSING.md) for authors, source revisions and retained notices. FM1 Dark is **GPL-3.0-only**; keep the corresponding source and license notices with redistributed firmware.
