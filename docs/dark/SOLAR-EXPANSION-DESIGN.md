# Solar-inspired expansion design

Status: researched design for review, **not implemented**. Baseline: FM1 Dark 0.7, commit `8481b23`. Work order is binding: complete and verify the Solar bank first, then research, plan and implement the eight-channel enhancement as a separate feature.

## Result and preserved behavior

Append sixteen original dark ambient anchors at IDs 32–47, giving **48 parent scenes**. Keep IDs 0–31, their deterministic variations, saved values, motifs and sound paths stable. Preserve the 0.7 package and source snapshot. Continue using AISLING's scheduler, phrase memory, platform and shared effects; retain all upstream license notices. No Penumbra scene tables, source implementation, artwork or recorded sound is imported.

The new bank targets clear, weighty harmonic bodies, audible beating, long quiet intervals and unsettling slow change. Each anchor has its own register plan, motif, articulation and motion score, recorded in [SOLAR-SCENE-DESIGN.md](SOLAR-SCENE-DESIGN.md). Sixteen names over one generic pad are not sufficient. The SOLAR 42 reference informs mechanisms and playing relationships; neither hardware-identical sound nor a circuit-accurate filter is promised.

Research: [original manufacturer manual](SOLAR-MANUAL-STUDY.md), [DSP evidence and source integration](SOLAR-DSP-RESEARCH.md), [pinned Penumbra study](PENUMBRA-STUDY.md), [48-scene storage feasibility](SOLAR-STORAGE-DESIGN.md). No reference-recording listening comparison has been performed.

## Approaches considered

1. **Dedicated clean engine for the new bank — recommended.** Reuse the existing BLEP/TPT primitives, feed the established mixer/effects, and completely bypass the old drone/texture renderer for Solar scenes. This creates a distinct controllable sound while retaining the old library. It needs a carefully bounded family transition and real CPU measurements.
2. **Extend existing Dark texture modes.** Smaller code change, but keeps the layered old drone/texture cost and makes it easier to deliver variations of the same sound. It does not satisfy the requested independently conceived bank well enough.
3. **Port Penumbra's drone and scene director.** Provides a coherent reference implementation, but imports another project's authored architecture and character, overlaps existing effects and still needs target profiling. Reject for this feature: study its engineering, then implement our own design using current project primitives.

## Source engine and motion

Create `firmware/src/dsp/dark_solar.h` as a small original module included by the current unity build. Start with **six independently weighted oscillator pairs**, twelve oscillators at full sample rate. This is a software topology with six bank fundamentals, not a claim to duplicate the original instrument's mixed voice architecture. Reuse the existing band-limited saw/pulse helpers and bounded sine helper; choose waveform evaluation outside the inner loop where possible. No new delay/reverb buffers, heap allocation or per-sample exponential conversion.

The six bank roles are foundation, fifth/upper root, characteristic interval, suspended color, slow entrance and distant response. A scene can leave roles silent. Keep low notes comparatively stable and centered; expose one deliberate beat relationship rather than detuning everything equally. Oscillator phase remains independent. Prepare pitch, pan, level and filter targets at a control boundary, then ramp without phase resets. Independent slow curves and private random targets control long movement without altering the phrase scheduler's RNG.

Sum panned sources into two shared two-pole filters using existing TPT helpers. Maintain a useful dry identity before effects. Defaults avoid noise, audio-rate FM, excessive resonance, shimmer and master clipping. Stronger controls can introduce bounded pulse modulation, edge and more pronounced beating. Test aliasing and nonlinear extremes; a lowpass after an aliased oscillator is not a correction for aliasing.

At the start of `render_drone`, an exclusive Solar branch fills `drl/drr` and returns before the legacy per-voice loops, `dark_texture_process`, ensemble and phaser. New active/envelope state controls its own output so the legacy early-return flags cannot accidentally mute it. Existing lead/reply, two pulse lanes, layer gains and bus effects remain connected. Played voice patches must support the clean bank's register and articulation, with in-scale remembered replies still audible.

### Scene and family transitions

Within the Solar bank, Blend retargets existing oscillator phases, voicings, level envelopes and filter targets over a slow bounded transition. Common tones are retained where possible; motion and phrase clocks continue. Restart explicitly resets the scene's musical state and entrance score.

Cross-family Blend uses a bounded source handoff: ramp the old source down, change the exclusive renderer at silence, and ramp the new source up while shared effect tails continue. Do not simultaneously run both complete engines for a multi-second crossfade. Measure the handoff and tune its duration for continuity; describe this behavior accurately in the guide. Legacy-to-legacy transitions retain their current path.

## Performance controls

| Control | New-bank behavior |
| --- | --- |
| PRESET | Select one of 48 parent anchors; preserve per-scene edits. |
| ALGORITHM | Select one of 32 bounded, deterministic sub-scenes for the current anchor. Change bank voicing/register, waveform allocation and motion arrangement, while preserving the scene's characteristic interval and authored motif identity. Variation zero is the curated parent. |
| SELECT | Tension remains a live, temporary gesture: emphasize suspended intervals, filter edge and modulation depth while preserving root/scale. It does not duplicate scene selection. |
| Activity | Change entrance frequency, phrase space and supporting pulse density. Zero stops autonomous replies/pulses while manual invitation still works; held drone body remains. Respect explicit lane chance zero. |
| Grit | Move from clean body into a clearly audible, bounded harmonic edge and pulse complexity; retain the established master drive behavior and match level during evaluation. |
| Distance | Keep the existing dry/room balance and air filtering; preserve low-end clarity at the far setting. |
| Drift | Deepen differential beating, independent amplitude/timbre movement and upper stereo motion. Avoid moving the whole bass chord unpredictably out of tune. |
| OCT− / OCT+ | Retain invitation/reply octave control, rather than retuning every drone. |
| ENV / LFO / ARP | Retain working performance pages and saved controls; route tone/texture/pan destinations audibly into the new branch, including depth-zero settling and held-note behavior. |
| SEQ / EDIT / FX | Retain sequence editing, current four-layer mixer and shared effects. The eight-channel mixer belongs to phase two. |
| SAVE | Persist the active variant, all controls and captures for all 48 parents. It does not record audio. Stop before manual SAVE, matching the current documented flash behavior. |

There are 48 authored parents with 32 variations each; this is **1,536 combinations**, not 1,536 separately composed scenes. Old 1,024 combinations remain stable. New variants must differ in actual musical/source structure, with scale, register, level and timing bounds tested.

## Lossless scene storage

Replace resident full-width slot parameter arrays with a frozen 149-parameter bit schema: 114 parameter bytes plus the full 82-byte capture and five metadata bytes, 201 bytes per scene. Retain one live decoded parameter vector. Encode/decode outside audio processing with explicit unsigned byte operations and validated ranges. Keep the original first-eight wire format through adapters; audit direct slot access in `project.c`, `link.c` and Journey tempo lookup.

Use the four current A/B storage pairs, with twelve scenes per format-3 record. Proposed payload is 2,604 bytes within the current 3,840-byte stage; no sample, installed-pack, panel or OTA sectors are reassigned. Preserve complete-generation atomicity, opposite-copy writes and record-zero-last commit. Match format/schema as well as generation during recovery.

Import DRK1, 0.6 DRK2 and 0.7 DRK2 using their explicit layouts. Preserve all old values, captures, pools, views and variants; initialize only the new sixteen. Read migration without writing until SAVE. Keep raw emulator fixtures and verified older package/source archives for recovery tests. Never claim a physical-device backup has been made without actually obtaining one. Repeated saves eventually reuse the old-format A/B copies, so permanent downgrade protection requires an external backup.

Estimated main RAM after packing is 91,008 bytes, leaving 7,296 before new DSP state. Pool remains estimated at 334,108, leaving 9,956; the build's 8,192-byte reserve remains mandatory. These are estimates, not a successful link result. Freeze the parameter schema so future parameter-range changes cannot silently reinterpret saved bits.

## Ordered implementation and evidence gates

1. **Preservation and codec:** retain baseline artifacts and fixture hashes; prove all legal parameter values and all sixteen-bit mask patterns round-trip. Exercise malformed records, old-format decoding and raw restoration with the old emulator image.
2. **Storage migration:** implement packed resident slots and format-3 records; edit every parent, visit other scenes without saving, then save/reboot and compare every field. Inject interrupted writes during every migration/save path; preserve complete old or new snapshots and unrelated sectors.
3. **Engine prototype:** implement one low, clear anchor with independent pairs, sustained body and invitation/reply. Test phase continuity, DC, level, mono compatibility, audible control endpoints and oscillator alias behavior before expanding recipes. Confirm the old renderers are skipped and measure the actual package at 160 MHz.
4. **Sixteen compositions:** implement their distinct voicings, entries, motifs and long arcs; add deterministic family-specific sub-scenes. Validate old 32 scenes and their generated payloads against the baseline. Check the complete 48-scene UI, save access and all performance pages.
5. **Release verification:** run all 48 anchors and new engine/variant/control extremes in Joakim's actual emulator at 160 MHz, including timed LCD, held invitations, ARP, effects and cross-family changes. Require zero late halves, no crash, one boot and valid memory bounds. Report nominal-period overruns separately; existing one-block-ahead scheduling is not permission to label every block under budget. No hardware result is inferred.
6. **Reviewable deliverable:** export multi-minute dry/wet scene renders and representative control comparisons, a new versioned `.fwsc`, matching source archive, exact byte size/hash/path and self-load instructions. State exactly which tests passed, what was listened to and what remains unverified. Do not declare subjective quality or SOLAR fidelity from scalar signal checks.

## Eight-channel phase follows the completed Solar feature

The user has authorized this second feature, but **no eight-channel implementation starts before the Solar release gates above pass**. Keep this requirement visible after the first release rather than treating the release as completion of the whole request.

Then study the completed engine's real memory/render profile alongside the pinned `cindulasai/fm1-composer` scheduler and allocation design. Define eight useful musical roles, a shared bounded voice budget, allocation/stealing and release-tail rules, per-channel control/persistence and a clear mixer workflow. Compare the current six-note shared pulse pool and mono invitation against the desired architecture. Eight channels must not be advertised as eight heavyweight independent engines without measured evidence.

Produce a separate concrete design and implementation plan before that phase's code changes. Its acceptance cases must include all eight roles active, maximum legal effects/motion, note-off/panic/Stop behavior, voice stealing without clicks, per-channel save/reload, and zero late halves at 160 MHz. Preserve the verified Solar package as the next rollback baseline.
