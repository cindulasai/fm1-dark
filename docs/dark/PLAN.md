# FM1 Dark implementation and verification

User-directed design: AISLING remains the firmware base, including its generative scheduler, phrase memory, voice allocation, effects, UI and hardware platform. A separate checkout protects existing work. LIRA-8 is a sound reference, with no copied patches. Niagara Drift supplies the GPL drive curve and level-matched, DC-filtered drive approach.

1. Record upstream revisions and local toolchain; run the upstream host baseline.
2. Add four 0..100 scene controls: Activity (phrase/sequence density), Grit (post-effects saturation), Distance (space and softened tone), Drift (slow movement amount). Map HOME and PERFORM identically. Begin stopped so Play starts the scene.
3. Build first Alien & Meditative scene, Glass Orbit. Preserve motif memory and in-scale key invitation. Produce a distinct milestone .fwsc.
4. Run the actual binary in Joakim’s existing fm1-live emulator at --mhz 160; retain audio, screen and performance logs. Verify Play, one-key invitation, Grit, Drift and stop/tails. Distinguish host proofs from emulator proofs.
5. Develop eight recipes: Glass Orbit, Pale Signal, Sleep Satellite (Alien & Meditative); Ash Chapel, Bone Lantern, Last Procession (Ritual & Haunted); Rust Horizon, Star Foundry (Industrial & Cosmic). Distinguish timbre, harmony, pulse, motif and texture.
6. Scene changes default to Blend (retained effects tails and eased sound parameters); Restart explicitly retriggers the arc and phrase memory. Test all scenes and control limits; save a final package, exact loading steps, licenses and verification limitations.

Acceptance: actual installable package, locally reproducible build, actual emulator execution at 160 MHz, no claim of hardware validation or perceptual quality based solely on automated checks. Sound identity and long-listening merit remain listening judgments.

## User-directed 0.6 expansion

Completed: 32 original anchors across 8/12/12 families, 32 repeatable algorithm variations per parent, five dark texture building blocks, generated played lead patches/motifs, PRESET-only parent selection, SELECT Tension and OCT invitation/reply shift. Retained AISLING scheduler/phrase memory/platform and Blend default/Restart option. Broadened and measured Activity/Grit/Distance/Drift; retained audio-reactive visual families.

Completed validation: 1,024 bounded in-scale deterministic payloads; 32 parent audio/reply checks; quiet-signal drive and signed sine regressions; 32-parent save/reload and 60 repeated power-cut boundaries; legacy migration/link bounds; actual 160 MHz package runs for 32 parents and 15 generated variants, timed LCD, preview and persisted flash reload. Exact results and limits are in VERIFICATION.md. Curated and generative listening exports are supplied for audition.
