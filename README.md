# FM1 Dark

Eight original dark generative scenes for the M-VAVE FM-1, built on AISLING. Version 0.5 adds an original evolving texture engine and audio-reactive Listen view. This checkout lives independently at `/Users/bot/fm1_dark/fm1-dark`; existing work in `~/Claude/Projects/fm1-composer` was left unchanged.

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
4. Turn **PRESETS** or **SELECT** to choose a scene. **SEL** shows all eight names; **HOME** returns to Play. Knobs and keys still work in the scene list and help.
5. **Blend** is the default: continuous levels, tone, space and the four controls glide for three seconds, retaining the effects tails and arrangement clock. Key, mode and voice change at a render boundary; this is not two independent engines crossfading. **GLO** toggles Blend/Restart for future scene changes. **EDIT** restarts the current scene’s arrangement and motif memory immediately.
6. **FX** opens the short guide. **REC** holds/releases the sound; **SAVE** saves edits. Stopping also lets the normal autosave store edits once the sound settles. The old deep editing pages are replaced by Play controls, Listen, the scene list and help; ENV/LFO/ARP/SEQ and octave buttons have no action in this interface.

Stop with Play/Space; effects tails decay. Close the emulator with Esc. The script disables external MIDI so a connected device cannot unexpectedly start it; remove `--midi none` if you want MIDI input.

## Scenes

These are original FM1 Dark motifs, patches and recipes. AISLING supplies the running instrument and musical memory, rather than prerecorded music. References guided the intended character; no LIRA-8 patches or tunes were copied.

| # | Scene | Family | Musical identity |
|---|---|---|---|
| 1 | Glass Orbit | Alien & Meditative | D minor pentatonic; a soft inharmonic FM-glass answer, 13/11-step orbit, low sub and held glass drone. |
| 2 | Pale Signal | Alien & Meditative | A Dorian; drifting organ transmission, choir bed, sparse analog sequence, a low six-note memory. |
| 3 | Sleep Satellite | Alien & Meditative | C Lydian; dim pulse-wave nostalgia over strings, a raised-fourth motif, 15/11-step overlapping returns. |
| 4 | Ash Chapel | Ritual & Haunted | E Phrygian; throat-like FM voice and choir, a semitone invocation, slow 9/7-step procession through a large room. |
| 5 | Bone Lantern | Ritual & Haunted | A minor; breathy wooden FM knocks, reed drone and 13/9-step uneven pulse; shorter, more percussive gestures. |
| 6 | Last Procession | Ritual & Haunted | C minor hexatonic; worn detuned reed over organ and sub, a descending seven-note lament, 12/16-step recurrence. |
| 7 | Rust Horizon | Industrial & Cosmic | D Phrygian; narrow pulse, sub and noisy grit; compact 7/11-step machinery, darker and more active. |
| 8 | Star Foundry | Industrial & Cosmic | F-sharp minor pentatonic; high-ratio FM metal, low glass foundation, 16/13-step cycles and long interstellar echoes. |

The new three-minute WAV previews are in `dist/listening-v0.5/scene-0.wav` through `scene-7.wav`, in the order above. Each includes a one-key invitation at 45 seconds. Their MIDI event logs are beside them. These are renders from the same C engine on the Mac; CPU-emulator audio is separately captured under `evidence/dark/emulator/`.

## New texture engine and motion

The drone foundation now includes four independently evolving partials, a coupled phase-modulated strand and three shared breath resonances. Drift changes internal wandering; Grit increases coupling and roughness. Program and knob changes glide, and the layer uses a private deterministic random stream. It feeds the existing echo, grain cloud and reverb. This is an original compact layer, not a wholesale import of another synth. [Sound design and source research](docs/dark/SOUND-DESIGN.md) records FRASIL, GR!MM, ChoralRoot and Niagara sources consulted.

Listen renders at up to 10 fps, updating only a 216×98 pixel area between state changes. The orbital family reacts with a waveform ribbon and orbiting lights; the ritual family uses breathing halos and rising embers; the industrial family uses broken horizons and moving ribs. These are designed as restrained visual interpretations of the music; audience appeal has not been measured. No full-field flashes are used.

A [37-second actual-emulator sound and screen preview](dist/fm1-dark-preview.mp4) shows the three families. The new audio exports are listed in [the listening guide](dist/listening-v0.5/README.md).

## What was verified

See **[docs/dark/VERIFICATION.md](docs/dark/VERIFICATION.md)** for exact commands, timing, limitations and evidence. All eight actual package scenes ran for 45 seconds each at 160 MHz in the existing `fm1-live 0.5.1` binary, with nonzero audio, zero late audio halves, one boot and no recorded crash. All eight also passed a separate 180-second all-controls-max/Hold/Stop stress run. A 60-second timed-LCD animation test also had zero late halves. This is emulator evidence, not a hardware certification.

The interface was visually inspected in host captures and actual emulator frames. Host checks prove answer-role notes are in scale, output bounds, audible control changes, clamping, Blend and Restart. No claim of listening quality follows from the tests: the three-minute previews are supplied for auditioning. An hours-long listening/hardware soak has not been done.

## Build locally

The FM-1 uses JieLi **pi32v2**, not ARM GCC. The local setup uses Colima’s `fm1-dark` profile, Docker, JieLi toolchain `jieli-linux-toolchains-20260730.1` and the pinned AC79 SDK. Colima/Lima/Docker and Rosetta were installed on this Mac during setup. No login service was enabled.

```sh
colima start --profile fm1-dark
cd /Users/bot/fm1_dark/fm1-dark
./tools/build_dark.sh --release 0.5
./tools/check_dark.sh
```

The build emits `build/aisling-0.5.fwsc`; the upstream build filename and package identity are retained for the existing update format. `dist/fm1-dark.fwsc` is the named delivery copy. The wrapper defaults to the adjacent `../toolchain/toolchain` and `../toolchain/ac79-sdk`. Override `JIELI_TOOLCHAIN`, `AC79_SDK`, `PYTHON` or `FM1_EMULATOR` for another installation.

The Colima profile now enables Apple’s Rosetta Linux translation for the x86 compiler; the initial QEMU-based setup intermittently crashed compiler subprocesses.

Pillow in `.venv` generates the screen fonts. `EN_FONT_NORAQM=1` uses AISLING’s existing fallback because this Pillow lacks libraqm; digits lose OpenType tabular spacing. Plain proportional fonts are used in the new UI; no decorative Uncial face is displayed. The build checks RAM/pool size, hardware-register access and absence of software double-precision routines.

For a new environment, follow `BUILDING.md` for compiler/SDK downloads, create `.venv` with Python and install Pillow. NumPy was used only for local listening-file analysis and is not a firmware/build dependency. The original host/sound docs remain in `README-AISLING.md`, `BUILDING.md` and `EMULATOR.md`.

## Preservation and licensing

AISLING upstream is pinned at `a29b1bea25ddc236d7e3798ceee35452e11a5c54`. The previous static-interface build is preserved as `dist/fm1-dark-0.3.fwsc`, and the animated-only stage as `dist/fm1-dark-animated.fwsc`. The first milestone is preserved at commit `2910240`, with `dist/fm1-dark-m1-glass-orbit.fwsc`; that earlier package has the earlier interface and sound patch. The final package is the recommended build.

FM1 Dark has a different project-save magic from AISLING and does not import its saves. Its save area is still the upstream firmware’s flash area; installing it on hardware can replace another firmware’s saved project. No physical FM-1 was flashed here.

GPL-3.0-only; upstream LICENSE, LICENSING.md and third-party headers/notices are retained. The adapted Niagara drive and reference/source revisions are documented in [docs/dark/PROVENANCE.md](docs/dark/PROVENANCE.md). Supply corresponding source with distributed firmware. Nothing was published or pushed.
