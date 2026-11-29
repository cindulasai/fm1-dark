# Performance controls: source study and original implementation

This records actual primary-source reading for the original `firmware/src/dsp/dark_performance.h` module. No GR!MM, FRASIL or Prysm code, generated coefficient tables, wave tables, sound data or UI assets were imported. Source-informed concepts are distinguished below from implemented behavior. Existing AISLING-derived voices, scheduler and arpeggio integration remain in `amb.c`; this standalone module supplies envelope and LFO arithmetic only.

## Pinned sources inspected

| Project | Revision | Source inspected | License identified |
|---|---|---|---|
| [GR!MM](https://github.com/GRiMMBIENT/grimm) | `b519acbee7dbdb3e0fb82b15b86a913898c6f8f5` | `firmware/src/lfo.c`; `firmware/src/voices.c:217–285` | GPL-3.0-only in inspected files; `voices.c` credits Leo Kuroshita/Hügelton/Felucca for its envelope lineage |
| [FRASIL](https://github.com/styvesgoupil/frasil) | `dd3cd7d11ce16b1cf345daf6b8d06a9cc7d31697` | `engine/dsp/bass.c:290–316`; `engine/core.c:3868–3976` | MPL-2.0, repository `LICENSE` |
| [Prysm](https://github.com/NicholasPratt/Prysm) | `da29042725affd501d498f6d269bed886a09413f` | [`firmware/src/engine.c`](https://github.com/NicholasPratt/Prysm/blob/da29042725affd501d498f6d269bed886a09413f/firmware/src/engine.c), lines 712–734, 1035–1053, 2434–2460 | GPL-3.0-only in source; repository `LICENSE`, `LICENSING.md`, `LICENSES` contain broader provenance |

GR!MM and FRASIL were read from the local `../references/` checkouts. Prysm's exact revision and file contents were fetched from the author's GitHub API/raw source. These are implementation observations, not claims based solely on project descriptions.

GR!MM supplies a useful separation of free-running phase, normalized depth, destination and shape. Its LFO runs per control step, refreshes random cycle targets, interpolates a drifting shape and smooths discontinuous waves; its mixer ramps moved gains. Its envelope caches per-track coefficients, uses a linear attack and exponential movement toward sustain/release, and follows edited sustain. This informed the use of cached control calculations, private modulation state, smoothed output and explicit held/released stages, rather than copying its fixed-point implementation or particular ranges.

FRASIL's bass derives attack, decay and release coefficients at chunk boundaries with exponential time mappings, while sustain is interpreted through that voice's squared gain law. Its core LFO separates waveform, phase/cycle and destination routing. FM1 Dark uses linear envelope level and its own requested time ranges, not FRASIL's gain convention, chunks, routing or parameter format.

Prysm's envelope advances in control blocks, with an attack stage, decay toward sustain and exponential release. Its LFO dispatches waves and refreshes sample-and-hold when phase wraps. FM1 Dark instead advances a float envelope per sample and interpolates block-computed LFO endpoints. It does not import Prysm's fixed-point engine, tables or modulation matrix.

Retain upstream source notices and license terms if implementation is subsequently imported or translated. Do not relabel an adaptation original. This module is original GPL-3.0-only project code, and its header points to this provenance record. Existing third-party notices elsewhere in the project remain applicable to those existing components.

## Implemented envelope contract

`dp_env_t` stores current level, stage, gate history, residual distance and cached coefficients/controls. Zero initialization is valid. Call `dp_env_set(state,attack,decay,sustain,release,base_attack,base_release)` at block boundaries, then `dp_env_tick(state,gate)` once per rendered sample. All four public controls are integers 0–100. Base attack/release arguments are the existing voice's **per-sample one-pole coefficients**, not seconds.

- Attack 0 uses the original coefficient. Attack 1–100 maps logarithmically from 0.002 to 12 seconds.
- Decay 0–100 maps logarithmically from 0.02 to 12 seconds, toward sustain 0–1.
- Release 0 uses the original coefficient. Release 1–100 maps logarithmically from 0.3 to 30 seconds.
- Explicit times describe approximately 60 dB of approach. Attack switches to decay when residual distance reaches 0.001; decay enters sustain within 0.001; custom release finishes below 0.000001. Times are not linear ramp durations or a promise of immediate mathematical zero.
- A rising gate attacks from the current level; a falling gate releases from the current level. Held/legato gates do not retrigger. Changing sustain during sustain/decay approaches the new target without jumping the current level.
- A0/S100/R0 uses the exact original `level += (target-level)*coefficient` arithmetic, without endpoint snapping; decay has no effect in this case. The test compares every float result exactly, including on/off/retrigger transitions.

A slow float attack requires care: repeatedly adding a tiny increment to a level near one can round to zero before reaching the stage threshold. The custom envelope therefore multiplies a separately stored residual distance, then derives the displayed/output level. The compatibility path preserves the old arithmetic explicitly. Transcendental coefficient calculations occur only when controls/base coefficients change; no transcendental function is called by the per-sample tick.

## Implemented LFO contract

`dp_lfo_t` occupies 32 bytes on the host ABI: six floats plus private RNG and remaining-sample counters. `dp_lfo_reset(state,seed)` resets deterministically; a zero-initialized state seeds itself deterministically on its first nonempty block. It does not consume the scheduler's RNG.

Call `dp_lfo_block(state,n,rate,depth,shape)` once per block, then `dp_lfo_tick(state)` exactly `n` times. The public rate and depth controls are integers 0–100. `dp_lfo_hz(rate)` provides the same logarithmic 0.003–5 Hz mapping for UI/readout. Phase keeps running at zero depth. Shape indices are sine, triangle, rising ramp, sample-and-hold, and smooth random wander (0–4). Random targets change at cycle boundaries. Wander interpolates consecutive random targets through a cubic easing curve; it is not a bank of prerecorded modulation.

The block function advances phase and computes the waveform endpoint. The tick derives each sample from its bounded block endpoint and remaining ramp distance, avoiding accumulated rounding drift; bounds are validated at block boundaries. Endpoint ramps use at least 30 ms, including shape/depth edits and ramp/sample-and-hold discontinuities. With blocks shorter than 30 ms, recomputing those ramps behaves as a smoothing response rather than reaching every discontinuous endpoint within a single block. Initial depth zero returns exactly zero. Switching an active LFO to depth zero fades its modulation instead of creating an instantaneous discontinuity. Below 0.000001 at depth zero, the output and step snap to exact zero so callers can bypass inactive modulation routes; phase and private RNG continue running. A zero-length block changes nothing; ticks after the block retain the last value.

No heap, long audio buffers, polyphony or sample-rate sine/exp calls are added. The module has no destination ownership: the caller applies its output to tone, texture, tremolo or pan with suitable ranges, and must test those integrated sound paths separately.

## Verification and remaining integration work

`tests/host/dark_performance_test.c` tests exact default-envelope compatibility; fast/slow attack behavior; edited sustain; held gates; long and short release; retrigger during release; public LFO rate endpoints; distinct shapes; bounded/slewed samples; private-seed repeatability; zero-depth output and exact-zero settling after fade; empty blocks; tick exhaustion; and periodic sine behavior after settling. It compiles with C99, `-O2 -Wall -Wextra -Werror -Wpedantic -Wdouble-promotion -ffp-contract=off` and passes with undefined-behavior sanitization.

The standalone tests do not establish the integrated UI routing, persistence migration, arpeggio ordering, real-device CPU/RAM budget or subjective audibility. Those require the parent integration checks documented in `PERFORMANCE-PLAN.md`.
