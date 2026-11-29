# FM1 Dark expressive controls

Goal: give the panel real envelope, motion, arpeggio, rhythm, mix and effects control while preserving the32-parent/32-variation instrument. New code remains original, using AISLING platform/scheduler/voices and source-informed ideas from GR!MM, FRASIL and Prysm.

Design: HOME/Listen retains Activity, Grit, Distance, Drift. PRESET always selects parent; ALGORITHM always generates variation; SELECT always Tension; OCT remains invitation/reply register. A lit page button and explicit knob labels identify contextual edits. ENV opens played-voice ADSR; LFO opens Rate/Depth/Shape/Target; ARP opens Style/Division/Octaves/Gate; SEQ opens Tempo/Length/Chance/Evolve for the selected pulse lane (press again switches lane). EDIT opens Drone/Lead/Seq1/Seq2 mixer. FX opens Echo/Cloud/Room/Feedback, FX again help. GLO retains Blend/Restart. HOME exits all editors. EDIT held restarts the current scene, retaining the former explicit restart use case.

Parameters: append12 IDs, never renumber137 current IDs. Envelope Attack0,Decay50,Sustain100,Release0 preserves original response by default; explicit controls extend attack/decay to12s and release to30s. LFO Rate25/Depth0/Shape0/Target0; shapes Sine/Triangle/Rise/Steps/Wander; targets Tone/Feedback/Tremolo/Pan. Arp Style0(off)/Division1(eighths)/Octaves1/Gate65; styles Off/Rise/Fall/Pendulum/Random, div quarter/eighth/sixteenth. Active ARP uses held keys to make in-scale figures; release hands a captured invitation to the existing answer memory. Default Off preserves normal one-key invitation. All12 edits saved per parent and preserved through ALGORITHM generation, alongside the four macro positions and keyboard octave.

Safety: preserve old0.6 DRK2 and original DRK1 saves via explicit137-parameter decode/migration; keep atomic A/B snapshot recovery. No added long audio buffers or extra polyphony. Block-rate LFO with sample-ramped output; fixed-cost envelope arithmetic; arpeggio aligned to existing musical ticks. Stop/panic/scene transition must clear pending arp gates and avoid stuck notes. External MIDI retains existing behavior unless explicitly passed through the same key path.

Implementation/verification:
- [x] Read source implementations and pin provenance; inspect existing routing.
- [x] Red tests: ADSR timings/sustain/release, bounded LFO shapes/rates/reset; arp scale/order/release; UI page routing;137-parameter save import.
- [x] Implement bounded performance module and12 parameter definitions; integrate actual sound/arp paths.
- [x] Implement contextual pages, diagrams, values, active LEDs and help; keep HOME macros and global encoder roles.
- [x] Update storage codec and migration/power-cut tests.
- [x] Host checks including default sound compatibility, output bounds, functional audio differences and no stuck notes.
- [x] pi32v2 build/memory checks, real package160MHz parent regression plus expressive-controls stress/timed LCD and persisted save/reload.
- [x] Review, exact size/timing/hash report, preserved0.6 artifact, final package/source/listening evidence.

Final results are recorded in VERIFICATION.md, including the occasional above-period render and zero late halves with the inherited ahead buffer. No hardware claim follows from emulator results.
