# FM1 Dark: haunted psychedelic sound pass

User direction: immersive, evolving drones and haunted, psychedelic soundscapes with stronger emotional impact. References inform expectations; FM1 Dark keeps original scenes and motifs.

## Source research (read from pinned local checkouts)

- [FRASIL](https://github.com/styvesgoupil/frasil), Styves Goupil, `dd3cd7d11ce16b1cf345daf6b8d06a9cc7d31697`, MPL-2.0: `engine/dsp/frasil.c`. CHOEUR, independently evolving partials, resonant breath/noise; block-rate Ornstein–Uhlenbeck movement. Useful design insight: evolve the spectrum and beating inside a held note rather than merely raising/repeating notes.
- [GR!MM](https://github.com/GRiMMBIENT/grimm), `b519acbee7dbdb3e0fb82b15b86a913898c6f8f5`, GPL-3.0-only with MIT physical-model portions: `firmware/src/formant.c`, `phys_dsp.c`, `phase.c`, `grain.c`. Useful design insight: combine voiced tone, breath and resonant/inharmonic structure. Full sample/choir/grain imports would exceed this checkout’s remaining pool budget.
- [ChoralRoot](https://github.com/Quixotic7/ChoralRootFM1), `66ea8411cae16c2767723de0499d6bfa47bbea73`, GPL-3.0-only: `eng_grain.c`, `cr_fx.c`. Its generated grain materials and stereo diffused effects are useful references; AISLING already provides a grain cloud, tape echo and plate, so those are reused rather than importing another large effects stack.
- Niagara Drift, existing pinned checkout: constrained FM/cross-modulation, DC removal and gain-matched drive. Existing adapted drive remains attributed.

## Original implementation brief

Add a compact texture layer beneath AISLING’s sustained drone: four evolving partials, a low stable foundation, a feedback phase-modulated strand, and three shared resonant breath modes. A separate deterministic random stream evolves amplitude and cents independently; the musical scheduler’s random stream is untouched. Half-rate synthesis interpolates back to 44.1 kHz, using the existing effect sends. Per-scene ratios, envelopes, resonances, breath, FM and stereo placement distinguish each texture. Drift controls internal movement; Grit strengthens coupling and roughness; Activity continues controlling musical density; Distance continues controlling space and softened tone.

Alien scenes emphasize slow spectral orbit and warm pitch memory; Ritual scenes emphasize hollow breath, bowed/wooden resonance and unstable voices; Industrial/Cosmic scenes emphasize low pressure, irregular metallic sidebands and evolving machine texture. Preserve the original short motifs as distant punctuation. Aim for force through contrast and low/mid body, not just higher output level.

Verify output bounds, no DC growth, spectral evolution during held notes, controls, scale replies and 160 MHz emulator timing. Render several minutes per scene for audition. Automated metrics cannot establish psychedelic impact or long-listening merit.

No FRASIL, GR!MM or ChoralRoot source has been copied into the new layer; its implementation and data are original. Source references and any subsequent adaptations must remain accurately credited.
