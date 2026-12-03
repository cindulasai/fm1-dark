# FM1 Dark expressive controls

This guide describes the expressive controls from the 0.7/0.8 releases and the 0.9 development bank. The development bank has 48 parent scenes, including 16 original Solar-inspired drone scores. [Solar-inspired design and scene guide](SOLAR-INSPIRED.md) · [Palimpsest Hall detail](SOLAR-PROTOTYPE.md)

HOME returns to the familiar Activity/Grit/Distance/Drift controls or Listen animation. Each lit editor button clearly relabels K1–K4 for that page. PRESETS always chooses a parent scene, ALGORITHM always chooses its repeatable variation, SELECT always changes Tension, and OCT−/+ always shifts the played invitation and reply. The four main macro meanings remain identical across all 48 scenes.

| Button | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| ENV | Attack | Decay | Sustain | Release |
| LFO | Rate | Depth | Shape | Target |
| ARP | Style | Division | Octaves | Gate |
| SEQ | Tempo | Length | Chance | Evolve |
| EDIT | Drone level | Lead level | Sequence 1 level | Sequence 2 level |
| FX | Echo | Grain cloud | Room | Feedback |

ENV shapes the **played voice and its generated replies**, not the sustained background drone. Attack and Release 0 retain that scene voice's original response. Attack 1–100 spans about 2 ms–12s, Decay spans 20 ms–12s, and Release 1–100 spans 0.3–30s; explicit times describe a 60 dB approach rather than a linear ramp. Sustain 0–100 is the held level. Very slow attacks can hide short arp notes; hold a key to hear a slow bloom. The envelope picture and live level meter show the settings and sounding level.

LFO has five shapes: Sine, Triangle, Rise, Steps and Wander. Rate 0–100 spans 0.003–5Hz; at 25 a cycle takes roughly 52 seconds, at 70 roughly 1.9 seconds. Depth 0 disables modulation while phase continues. Tone moves the output's dark low-pass; Texture moves the partial/inharmonic/FM/phase character of the current engine; Tremolo breathes the whole mix; Pan moves it left/right. Shape, depth and destination changes slew; the plotted wave is a shape preview and the right-side marker is the actual modulation value. Steps and Wander use a private random stream independent of the musical scheduler.

ARP starts Off. Select Rise, Fall, Pendulum or Random, press Play and hold a key: the original invitation becomes a repeating in-scale figure. Division chooses quarter/eighth/sixteenth notes at the scene tempo; Octaves chooses 1 or 2, Gate 10–100 controls the held fraction. Release the key to hand the original gesture back to phrase memory for its reply. Turning the arp Off while a key is held returns to a single held note. Stop clears the arp gate; it does not promise instant silence from long envelope/effects tails.

SEQ edits the actual generative pulse lane. Press SEQ again to switch lanes 1/2. Length and Chance affect that lane; Tempo and Evolve affect the instrument. Chance is a ceiling that Activity cannot override, so 0 reliably silences that sequence. Evolve changes later musical decisions at phrase/bar boundaries, not every audio sample. The step picture reads the engine's real lane state. A lane at level 0 stays silent: use EDIT to bring it forward.

Tap EDIT for the four-layer mixer. **Hold EDIT for 700 ms** to restart the current arrangement and motif memory once; it does not repeatedly restart while held. FX controls the existing AISLING tape/cloud/room character; press FX again for the guide. GLO retains Blend/Restart selection for future preset/algorithm changes; Blend is still the default. REC holds/releases the sound; SAVE stores edits when at rest.

All 12 expressive settings are saved separately for each parent. ALGORITHM preserves them, the keyboard octave and all four main macro values while generating its new patch/motif/texture. This is 48 editable parent memories, each with a selected variation, rather than 1,536 full editable copies. Reset returns the new controls to their defaults. Existing 0.6 saves migrate with their original 137 settings, motifs and selected variations preserved; new defaults are ADSR 0/50/100/0, LFO 25/0/Sine/Tone and ARP Off/eighth/1 octave/65 gate.

For a slow haunted layer, choose a parent and variation, open ENV and try Attack 80/Sustain 65/Release 80 while holding a key for several seconds. Open LFO and try Rate 25/Depth 50/Wander/Texture. For an obvious movement test, try Rate 70/Depth 60/Pan or Tremolo. Return HOME to change Grit/Distance/Drift without leaving the selected variation. Start gently with Grit and adjust the volume to taste; its synthesis coupling can change the overall level as well as timbre.

Source learning and exact original-versus-adapted claims are in [PERFORMANCE-SOURCES.md](PERFORMANCE-SOURCES.md). Actual emulator/host verification, timing and limits are in [VERIFICATION-0.9-dev.md](VERIFICATION-0.9-dev.md). Musical appeal and long-listening preference require audition.
