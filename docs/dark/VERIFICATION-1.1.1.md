# FM1 Dark 1.1.1 verification

Package: `fm1-dark-1.1.1.fwsc`, 611,828 bytes, identity `FM-1_108010101`. Image 537,284 B. RAM (.data + .bss) 98,264 B of 98,304 and pool 335,644 B of 344,064, both unchanged from 1.1.0. Release checksums are in the release's `SHA256SUMS`.

## What 1.1.1 changes

**Lighter in the browser and desktop emulators.** Until 1.1.0 the main loop never slept: between interrupts it polled for input, round after round. The emulators skip only the time a firmware sleeps (the chip's `idle` instruction, which the stock firmware's idle task runs on every pass), so they simulated all 160 MHz all the time, though the music needs about half of it. The main loop now sleeps until the next interrupt (`fm1_sleep`, `firmware/hal/fm1_irq.h`). Input (the 10 kHz key scan), audio, USB and the 60 frames/s screen clock all arrive by interrupt, so nothing waits longer than one key-scan tick (100 µs). On the FM-1 itself the chip rests instead of spinning, which saves power.

**The Journey's stage name redraws when the stage changes.** Before, it waited for the next redraw. With Evolve on, ALGORITHM moves often enough that the delay was rarely visible: in a 6-minute untouched run, 1.1.0 and 1.1.1 both showed Unfold, as the engine was.

The sound engine (`firmware/src/dsp`) is unchanged, so every sound gate of 1.1 stands. Removing scenes or ALGORITHM positions would not make the firmware lighter: only the playing scene costs CPU, and positions own no RAM.

## Emulator cost (native fm1-live, 160 MHz, same emulator as the browser's)

| Run | 1.1.0 | 1.1.1 |
| --- | --- | --- |
| 40 s, scene 33 playing: instructions emulated | 6.26 G | 3.04 G (−51%) |
| the same: time skipped as idle | 2% | 52% |
| the same: emulation speed | 3.2× real time | 7.1× real time |
| `tools/check_idle.py` (scenes 1, 25, 59: share of the time asleep) | 2%, 2%, 2%: FAIL | 34%, 33%, 55%: pass |
| all 74 scenes, 25 s from boot: busy share | ~98% | 46–70%, mean 57% (`evidence/dark/release-1.1.1/scenes-busy.txt`) |

Where the busy time goes (emulator profile, scene 33): the sound engine 81%, the key and LED scan 8%, USB polling 4%, the screen under 1%. The engine already skips silent voices and unused oscillators, so further savings would mean changing the sound. USB polling was left as it is: a change there alters how the FM-1 meets a computer, which needs a physical device to confirm.

## Host gates

| Gate | Result |
| --- | --- |
| `tools/check_dark.sh` (every host test, 108 legacy audio baselines) | pass, bit-identical |
| `tests/package_test.py`, `tests/build_config_test.py`, `tests/host/dark_site_test.py` | pass |

## Firmware in the emulator (160 MHz, standard timing, timed LCD)

| Run | Result |
| --- | --- |
| CPU stress: the Journey held at the Summit (`EN_JOURNEY_BENCH=1`), scenes 64 and 6, all 64 ALGORITHM positions, both flash chips | 256 runs, 0 late, slowest block 5,416 µs (1.1.0: 5,416 µs) |
| Soak of the exact package: scenes 1, 9, 22 and 64, 30 minutes each, with hands in the middle, on P25Q80 and UC25HQ80 | 8 runs, 0 late, 0 crashes, 1 boot each, still playing, ALGORITHM moved in every run; slowest block 6,022 µs (1.1.0: 6,023 µs) |

Evidence: `evidence/dark/release-1.1.1/` (CPU stress summaries and runs, soaks, per-scene busy shares).

## Not yet confirmed

On the physical FM-1: the sleep is the instruction the stock firmware's idle task runs, and the boot guard still covers a hang (two failed boots open safe mode, which does not sleep, with USB on). Installing 1.1.1 on a device and playing it remains the final confirmation, as for every release.
