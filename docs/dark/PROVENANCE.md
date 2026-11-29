# FM1 Dark provenance

FM1 Dark is a GPL-3.0-only derivative of AISLING, checked out independently from https://github.com/stephencummins/fm1-aisling at a29b1bea25ddc236d7e3798ceee35452e11a5c54 on 2026-11-29. The original LICENSE, LICENSING.md, source headers, assets and third-party notices remain present. The scheduler, phrase memory, scale-aware keys, arrangement, sound engine, effects and platform are AISLING/NACHTFAHRT code; see the upstream LICENSING.md for its fuller chain of attribution.

firmware/src/dsp/dark_drive.h adapts Niagara Drift’s biased rational clip, gain ramp, input/wet power matching and DC blocker from drone_fx.c and drone.c at 887c3d7aa5dcb78eca2778dd910a637096438e4f, https://github.com/evanyerburgh/niagara-drift, by Evan Yerburgh, GPL-3.0-only. The adaptation follows the previous block’s power to avoid a second traversal. Niagara’s licensing notes and GPL text are copied into licenses/. Version 0.6 extends its drive range to 48 dB and adds transition-aware matching; no whole second instrument was imported.

https://github.com/MikeMorenoDSP/LIRA-8 at 6a6b6cbc3359a20d7741c9270c7690ab6b21c92a was studied as actual Pure Data source. FM1 Dark implements original C frequency-relative rectified FM between a pair of triangle/rounded-square oscillators, plus linked bipolar LFO behavior inspired by that study. It does not import the Pd patches, samples, presets or a complete LIRA synth. The full upstream BSD notice is retained in `licenses/LIRA-8-BSD.txt`; [LIRA-STUDY.md](LIRA-STUDY.md) records exact source observations and differences. This is not a hardware LYRA-8 emulation and is not affiliated with SOMA.

The update package uses three unmodified AC79 SDK files under the SDK’s Apache-2.0 terms (see upstream LICENSING.md), from tag AC79NN_SDK_V1.2.1_2023-12-13, commit d179b4484759423312073f5fbb232501aa491047. SDK source is in the adjacent toolchain/ac79-sdk checkout.

Joakim Eriksson’s existing local fm1-live binary is used for CPU emulation, without changing its checkout or the existing composer project.

Distribute the complete corresponding source, including this checkout, build scripts and retained notices, alongside any firmware distribution. Hardware behavior and long-listening merit require listening/device testing beyond automated emulator checks.

Version 0.7 adds original envelope/LFO and arpeggio code plus contextual editing pages. The [performance study](PERFORMANCE-SOURCES.md) pins and describes actual GR!MM, FRASIL and Prysm source reading. No new source/tables/audio from those engines were imported. AISLING voices, phrase memory, scheduler and effects are reused; the original C performance layer is GPL-3.0-only. Existing notices remain applicable.
