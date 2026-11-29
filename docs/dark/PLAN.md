# FM1 Dark implementation and verification

User-directed design: AISLING remains the firmware base, including its generative scheduler, phrase memory, voice allocation, effects, UI and hardware platform. A separate checkout protects existing work. LIRA-8 is a sound reference, with no copied patches. Niagara Drift supplies the GPL drive curve and level-matched, DC-filtered drive approach.

1. Record upstream revisions and local toolchain; run the upstream host baseline.
2. Add four 0..100 scene controls: Activity (phrase/sequence density), Grit (post-effects saturation), Distance (space and softened tone), Drift (slow movement amount). Map HOME and PERFORM identically. Begin stopped so Play starts the scene.
3. Build first Alien & Meditative scene, Glass Orbit. Preserve motif memory and in-scale key invitation. Produce a distinct milestone .fwsc.
4. Run the actual binary in Joakim’s existing fm1-live emulator at --mhz 160; retain audio, screen and performance logs. Verify Play, one-key invitation, Grit, Drift and stop/tails. Distinguish host proofs from emulator proofs.
5. Develop eight recipes: Glass Orbit, Pale Signal, Sleep Satellite (Alien & Meditative); Ash Chapel, Bone Lantern, Last Procession (Ritual & Haunted); Rust Horizon, Star Foundry (Industrial & Cosmic). Distinguish timbre, harmony, pulse, motif and texture.
6. Scene changes default to Blend (retained effects tails and eased sound parameters); Restart explicitly retriggers the arc and phrase memory. Test all scenes and control limits; save a final package, exact loading steps, licenses and verification limitations.

Acceptance: actual installable package, locally reproducible build, actual emulator execution at 160 MHz, no claim of hardware validation or perceptual quality based solely on automated checks. Sound identity and long-listening merit remain listening judgments.
