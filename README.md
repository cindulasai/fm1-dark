# FM1 Dark development checkout

See [repository boundaries and current status](REPOSITORY-SPLIT.md). This checkout has its own firmware development scope.

# FM1 Dark

32 original dark generative scenes with 32 repeatable algorithm variations each for the M-VAVE FM-1, built on AISLING. Version 0.7 adds real ENV/LFO/ARP/SEQ/mixer/effects editing to the evolving texture engine and readable audio-reactive interface. This checkout lives independently at `/Users/bot/fm1_dark/fm1-dark`; existing work in `~/Claude/Projects/fm1-composer` was left unchanged.

## Play on this Mac

The ready-to-load package is **`/Users/bot/fm1_dark/fm1-dark/dist/fm1-dark.fwsc`**.

```sh
cd /Users/bot/fm1_dark/fm1-dark
./tools/play_dark.sh
```

Or run Joakim’s existing emulator directly:

```sh
/Users/bot/Claude/Projects/fm1-composer/vendor/fm1-emu/fm1-live \
  --fwsc /Users/bot/fm1_dark/fm1-dark/dist/fm1-dark.fwsc \
  --mhz 160 --midi none
```

1. Press **Play** on the panel, or **Space** on the computer keyboard. The firmware starts at rest.
2. Play opens **Listen**: orbital traces, ember halos or broken machine horizons, driven by the actual audio waveform and layer activity. **HOME** switches between Listen and the detailed controls. Tap a panel key, or **A** on the keyboard. Every panel key is mapped into the scene’s scale. Release it; a short answer follows after the engine’s breath (typically a few seconds). The phrase engine remembers and develops invitations.
3. Turn the four top-right knobs: **Activity** = more notes; **Grit** = rougher post-effects sound; **Distance** = more space and softer tone; **Drift** = more slow movement. These meanings stay the same in every scene. The values remain visible in Listen; HOME restores the large sliders and descriptions. The emulator supports mouse dragging and scrolling on knobs.
4. Turn **PRESETS** to choose a parent scene; **SEL** opens its eight-row page in the 32-scene library. Turn **ALGORITHM** for variation 1–32. Turn **SELECT** for Tension 0–100. **OCT−/OCT+** shift the keyboard invitation and its reply together, within −2 to +1 octaves; background/drone pitch stays anchored. Knobs and keys still work in the scene list and help.
5. **Blend** is the default: continuous levels, tone, space and the four controls glide for three seconds, retaining the effects tails and arrangement clock. Key, mode and voice change at a render boundary; this is not two independent engines crossfading. **GLO** toggles Blend/Restart for future scene changes. **Hold EDIT for 700 ms** to restart the current arrangement and motif memory; a short tap opens the mixer.
6. **FX** opens echo/cloud/room/feedback; FX again opens the guide. **REC** holds/releases the sound; **SAVE** saves edits. Stopping also lets the normal autosave store edits once the sound settles. HOME restores Play/Listen and the main macros. ENV, LFO, ARP, SEQ, EDIT and FX open clearly labelled sound editors.

Stop with Play/Space; effects tails decay. Close the emulator with Esc. The script disables external MIDI so a connected device cannot unexpectedly start it; remove `--midi none` if you want MIDI input.

## New expressive pages

| Button | Four labelled controls |
| --- | --- |
| ENV | Played-voice Attack, Decay, Sustain, Release |
| LFO | Rate, Depth, Shape, Target: Tone/Texture/Tremolo/Pan |
| ARP | In-scale Style, Division, Octaves, Gate |
| SEQ | Tempo, lane Length, Chance, Evolve; press again for lane 2 |
| EDIT | Drone, Lead, Sequence 1, Sequence 2 mix; hold to restart |
| FX | Echo, Cloud, Room, Feedback; press again for help |

These pages use K1–K4 for the visible labels; HOME/Listen keeps Activity/Grit/Distance/Drift. PRESETS, ALGORITHM, SELECT and OCT retain their roles on every page. All 12 new edits are saved per parent and retained through algorithm changes. Existing 0.6 saves migrate. The [performance guide](docs/dark/PERFORMANCE-GUIDE.md) explains envelope timing/defaults, LFO shapes, arpeggio behavior and useful starting settings; [source study](docs/dark/PERFORMANCE-SOURCES.md) records GR!MM, FRASIL and Prysm code inspected.

## Scenes and variations

32 original anchors: eight Alien & Meditative, twelve Ritual & Haunted and twelve Industrial & Cosmic. The [scene library](docs/dark/SCENE-LIBRARY.md) describes all 32 motifs, harmonies, pulse geometries, registers and textures. Original scene identities 0–7 remain stable.

Each parent has 32 repeatable algorithm variations: **1,024 selectable combinations**, not 1,024 separately composed scenes. Variation 1 is the original recipe. Later variations generate compatible in-scale motifs, phrase durations, played lead patches, sequence lengths/tone, texture ratios/resonances and effect character. Five synthesis building blocks—Hybrid, Spectral, Hollow, Feedback and Phase—make the generator audibly different; ALGORITHM selects a complete variation rather than just cycling five fixed voices. Each parent remembers its selected variation and edited settings; SAVE persists 32 memories, not 1,024 full edited copies.

Feedback uses an original C adaptation of frequency-relative rectified pair FM and linked square LFO behavior studied from LIRA-8. The texture has a private random stream; AISLING supplies the generative scheduler, phrase memory and in-scale invitation/reply. This is not a LYRA-8 hardware emulation. [LIRA source study](docs/dark/LIRA-STUDY.md) distinguishes actual source findings, implemented behavior and future proposals.

Activity spans drone-only automatic behavior to dense patterns; manual invitations remain available at zero. Grit spans clean through level-compensated biased saturation and stronger texture coupling. Distance moves from close/dry to dark, spacious returns. Drift spans steady partials through faster spectral and stereo motion. SELECT sets harmonic Tension from settled to more inharmonic/feedback-rich. Reproducible settings still evolve over time and react to played invitations.

Listen renders restrained orbital traces, ember halos or broken machine horizons at up to 10fps, driven by actual waveform/layer activity. HOME restores the explanatory sliders. No full-field flashes are used.

Native C-engine WAVs/MIDI logs are in `dist/listening-v0.6/`; eight control endpoint comparisons are in its `controls/` folder. Actual binary emulator audio is retained separately under `evidence/dark/expanded/`. These are synthesized renders, not recordings or presets copied from reference instruments.

[Watch the 52-second expressive-controls preview](dist/fm1-dark-0.7-preview.mp4).

## Verification

[The verification report](docs/dark/VERIFICATION.md) records the exact package hash, build, host checks, emulator 160MHz runs and practical limits. Historical evidence is retained for [0.6](docs/dark/VERIFICATION-0.6.md) and [0.5](docs/dark/VERIFICATION-0.5.md). Hardware analog behavior, long listening preference and hours-long stability still require device audition. Automated differences do not establish emotional impact.

## Build locally

The FM-1 uses JieLi **pi32v2**, not ARM GCC. The local setup uses Colima’s `fm1-dark` profile, Docker, JieLi toolchain `jieli-linux-toolchains-20260730.1` and the pinned AC79 SDK. Colima/Lima/Docker and Rosetta were installed on this Mac during setup. No login service was enabled.

```sh
colima start --profile fm1-dark
cd /Users/bot/fm1_dark/fm1-dark
./tools/build_dark.sh --release 0.7
./tools/check_dark.sh
```

The build emits `build/aisling-0.7.fwsc`; the upstream build filename and package identity are retained for the existing update format. `dist/fm1-dark.fwsc` is the named delivery copy. The wrapper defaults to the adjacent `../toolchain/toolchain` and `../toolchain/ac79-sdk`. Override `JIELI_TOOLCHAIN`, `AC79_SDK`, `PYTHON` or `FM1_EMULATOR` for another installation.

The Colima profile now enables Apple’s Rosetta Linux translation for the x86 compiler; the initial QEMU-based setup intermittently crashed compiler subprocesses.

Pillow in `.venv` generates the screen fonts. `EN_FONT_NORAQM=1` uses AISLING’s existing fallback because this Pillow lacks libraqm; digits lose OpenType tabular spacing. Plain proportional fonts are used in the new UI; no decorative Uncial face is displayed. The build checks RAM/pool size, hardware-register access and absence of software double-precision routines.

For a new environment, follow `BUILDING.md` for compiler/SDK downloads, create `.venv` with Python and install Pillow. NumPy was used only for local listening-file analysis and is not a firmware/build dependency. The original host/sound docs remain in `README-AISLING.md`, `BUILDING.md` and `EMULATOR.md`.

## Preservation and licensing

AISLING upstream is pinned at `a29b1bea25ddc236d7e3798ceee35452e11a5c54`. The previous static-interface build is preserved as `dist/fm1-dark-0.3.fwsc`, and the animated-only stage as `dist/fm1-dark-animated.fwsc`. The first milestone is preserved at commit `2910240`, with `dist/fm1-dark-m1-glass-orbit.fwsc`; that earlier package has the earlier interface and sound patch. The final package is the recommended build.

FM1 Dark has a different project-save magic from AISLING and does not import its saves. Its save area is still the upstream firmware’s flash area; installing it on hardware can replace another firmware’s saved project. No physical FM-1 was flashed here.

Legacy USB whole-project backup is unavailable for the expanded 32-scene format; native SAVE/reload and bounded slot commands are verified. See [storage details](docs/dark/SCENE-STORAGE.md).

GPL-3.0-only; upstream LICENSE, LICENSING.md and third-party headers/notices are retained. The adapted Niagara drive and reference/source revisions are documented in [docs/dark/PROVENANCE.md](docs/dark/PROVENANCE.md). Supply corresponding source with distributed firmware. Nothing was published or pushed.
