# FM1 Dark: haunted psychedelic sound pass

User direction: immersive, evolving drones and haunted, psychedelic soundscapes with stronger emotional impact. References inform expectations; FM1 Dark keeps original scenes and motifs.

## Source research (read from pinned local checkouts)

- [FRASIL](https://github.com/styvesgoupil/frasil), Styves Goupil, `dd3cd7d11ce16b1cf345daf6b8d06a9cc7d31697`, MPL-2.0: `engine/dsp/frasil.c`. CHOEUR, independently evolving partials, resonant breath/noise; block-rate Ornstein–Uhlenbeck movement. Useful design insight: evolve the spectrum and beating inside a held note rather than merely raising/repeating notes.
- [GR!MM](https://github.com/GRiMMBIENT/grimm), `b519acbee7dbdb3e0fb82b15b86a913898c6f8f5`, GPL-3.0-only with MIT physical-model portions: `firmware/src/formant.c`, `phys_dsp.c`, `phase.c`, `grain.c`. Useful design insight: combine voiced tone, breath and resonant/inharmonic structure. Full sample/choir/grain imports would exceed this checkout’s remaining pool budget.
- [ChoralRoot](https://github.com/Quixotic7/ChoralRootFM1), `66ea8411cae16c2767723de0499d6bfa47bbea73`, GPL-3.0-only: `eng_grain.c`, `cr_fx.c`. Its generated grain materials and stereo diffused effects are useful references; AISLING already provides a grain cloud, tape echo and plate, so those are reused rather than importing another large effects stack.
- Niagara Drift, existing pinned checkout: constrained FM/cross-modulation, DC removal and gain-matched drive. Existing adapted drive remains attributed.

## Solar-inspired drone pass

The [ELTA SOLAR 42 product page](https://www.eltamusic.com/solar-42) describes six drone voices, two V/oct voices, noise and sample-and-hold generators, and multiple LFOs. Its [manual](https://www.eltamusic.com/_files/ugd/12d408_d4c9881033524945ae276dc3559589ff.pdf) identifies the sound instrument as fully analogue apart from its touch-sensitive digital control. That circuit and touch behavior cannot be reproduced by the FM-1. The goal here is to borrow broad musical ideas—interacting sustained voices, independent movement, imperfect beating, and long openings—while writing original digital scenes and code.

FM1 Dark now has 16 such original scenes in slots 32–47. Each one has six independently scored source banks, a low sustained foundation, separately panned upper arrivals, slow phase beating, a restrained third oscillator, one of five algorithm palettes, and its own filter, return timing, scale and motif. The existing PRESETS control selects the parent; ALGORITHM chooses a repeatable palette/voicing variation. Activity changes level and return spacing; Grit changes oscillator balance and drive; Distance darkens and spaces the sound; Drift changes beating and slow movement. This is a small source designed for the FM-1’s available CPU and memory, not a port of Solar 42 circuitry or preset data.

The FM-1 code review covered M-VAVE’s [official open-source repository](https://github.com/m-vave/fm1_open) and the [FM-1 emulator source](https://github.com/stevez0r/fm-1). The vendor repository exposes the application and its firmware SDK boundary; this project keeps AISLING’s existing scheduler and platform. FRASIL’s [FM-1 drone source](https://github.com/styvesgoupil/frasil) informed the choice to make slow movement and beating happen inside sustained voices. Penumbra was studied in [PENUMBRA-STUDY.md](PENUMBRA-STUDY.md). These repositories were studied as references; none of their drone implementations or preset tables was copied into this engine.

The source and measurements are documented in [SOLAR-INSPIRED.md](SOLAR-INSPIRED.md) and [the 0.9 development verification](VERIFICATION-0.9-dev.md). Emulator metrics check that each score produces audio and fits timing limits; they cannot establish a subjective match to Solar 42 or prove long-listening appeal. A comparison with the analog unit and physical FM-1 listening remain open.

## Original implementation brief

Add a compact texture layer beneath AISLING’s sustained drone: four evolving partials, a low stable foundation, a feedback phase-modulated strand, and three shared resonant breath modes. A separate deterministic random stream evolves amplitude and cents independently; the musical scheduler’s random stream is untouched. Half-rate synthesis interpolates back to 44.1 kHz, using the existing effect sends. Per-scene ratios, envelopes, resonances, breath, FM and stereo placement distinguish each texture. Drift controls internal movement; Grit strengthens coupling and roughness; Activity continues controlling musical density; Distance continues controlling space and softened tone.

Alien scenes emphasize slow spectral orbit and warm pitch memory; Ritual scenes emphasize hollow breath, bowed/wooden resonance and unstable voices; Industrial/Cosmic scenes emphasize low pressure, irregular metallic sidebands and evolving machine texture. Preserve the original short motifs as distant punctuation. Aim for force through contrast and low/mid body, not just higher output level.

Verify output bounds, no DC growth, spectral evolution during held notes, controls, scale replies and 160 MHz emulator timing. Render several minutes per scene for audition. Automated metrics cannot establish psychedelic impact or long-listening merit.

No FRASIL, GR!MM or ChoralRoot source has been copied into the new layer; its implementation and data are original. Source references and any subsequent adaptations must remain accurately credited.
