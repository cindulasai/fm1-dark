# Original SOLAR 42: primary manual study

Research snapshot: 2026-11-29. This is a reference study, not a circuit model or a listening comparison.

Source: ELTA's [original SOLAR 42 page](https://www.eltamusic.com/solar-42) and its [28-page manufacturer manual](https://www.eltamusic.com/_files/ugd/12d408_d4c9881033524945ae276dc3559589ff.pdf). Downloaded PDF: 51,463,366 bytes, SHA-256 `bef6c5d4b107dbafd1e0cfacbbb1306299072808329724b522c2b982657805f5`. Local reference is outside the firmware checkout at `/Users/bot/fm1_dark/references/solar42/original-manual.pdf`; it is not a firmware asset or redistributable source addition. Text was extracted and the routing and classic-voice diagrams on pages 6–7 were rendered and visually inspected.

## What the original actually contains

- **Pages 6–7:** classic drone voices 1, 2, 6 and 7 each contain five individually tunable sawtooth generators. They are explicitly not volt/octave oscillators. Individual mutes, modulation switches, a shared downward VOLT action and an attack/release VCA allow a voice to act as a chord, dyad or single source. The manual says they remain stable when modulation is disabled. Their tuning ranges span different registers, rather than five compulsory unison oscillators.
- **Page 8:** drone voices 3 and 8 are a different design, inspired by Papa Srapa devices: an audio oscillator and a square low-frequency modulator, with AM, FM and combined modes, noise and sample-and-hold. They should not be described as additional five-saw banks.
- **Page 9:** played voices 4 and 5 use triangle-core AS3340 VCOs and six waveforms, including variable saw polarity and sine/triangle morphing. The touch keyboard normally controls both. Voice 4 has a direct VCO output; voice 5 has sync and a normalled FM connection from voice 4.
- **Pages 10–11:** two dedicated LFOs have different speed ranges and square/triangle mixtures. A separate voltage sequencer provides three, four or five stages; a skipped gate does not remove the corresponding control voltage. This voltage sequencer is distinct from the touch keyboard's sixteen-step sequencer. The product page's shorthand “five LFOs” should not be interpreted as five identical continuously variable panel LFOs.
- **Pages 12–20:** contact-microphone/preamp and envelope follower, joystick, touch keyboard, pressure/gate/clock outputs and keyboard sequencing provide performance interaction. FM1 does not gain a physical light sensor, pressure surface, analogue CV I/O or contact microphone by implementing related software motion.
- **Pages 6 and 21–22:** voices are independently mixed and panned, then enter a left/right filter pair and a left/right effector pair. The original filters use UD12 chips and are described as dirty, with small channel differences. This is not the later F model's filter specification. The two VCO dry outputs branch before this stereo bus.
- **Page 26:** the source section, mixer, preamp and filter are analogue; keyboard and effectors are partly digital. Slight left/right differences are intentional, but the manual also distinguishes unwanted preamp/effector noise. Adding hiss is not evidence of an authentic analogue model.

## Translation into FM1 Dark design

The strongest transferable ideas are independently held pitches across registers, stable fundamentals with deliberate beating, separate sustained and played roles, slow attack/release entrances, purposeful modulation, and stereo filtering after panning. These principles support clear, eerie long-form music without requiring continuous distortion or random noise.

The proposed six software oscillator pairs are **our resource-bounded topology**, not the original instrument's oscillator count or six identical hardware drone voices. Our existing TPT filter can supply controlled two-pole coloring, but cannot honestly be called a UD12/Polivoks circuit emulation. Existing FM1 delay/cloud/room effects remain their own implementations; no ELTA cartridge algorithm or recording is copied.

For this bank, “cleaner” means preserving intelligible fundamentals and intervals, controlling aliasing/DC/peaks, using quiet defaults and avoiding unnecessary layered noise. It is a deliberate interpretation of the requested sound, rather than a claim that the original SOLAR 42 is uniformly clean. Retain an explicit route into stronger edge and modulation through the performance controls.

## Model and evidence limits

The initial reference is the **original SOLAR 42**, as stated in the optional model question; no preference for F was supplied during this study. ELTA's `/solar-42f` page now advertises the newer N and contains historical comparisons. Do not silently mix those revisions into an “exact original” claim.

No manufacturer demo recording was decoded, measured or auditioned in this study. Manual/source facts establish mechanisms; they do not establish a perceptual match. No recording, manual image, preset or proprietary cartridge data is embedded in the proposed firmware. The finished bank requires its own actual renders, target timing measurements and listening review; “exactly like Solar 42” remains an unverified aspiration, not a release claim.
