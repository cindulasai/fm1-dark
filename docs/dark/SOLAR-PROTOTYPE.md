# Palimpsest Hall

**33. Palimpsest Hall** is the first parent in FM1 Dark's Solar / Haunted family, in C hexatonic minor at 60 BPM. The family now has sixteen original drone scenes. Turn PRESETS to its name on HOME, Listen or an editor. The number beside the name identifies the parent. The second line shows its selected variation, V1 to V32. SEL opens the list. Palimpsest Hall occupies the first row on page five.

## Playing the room

Press PLAY and let the low C and G enter over three and six seconds. At 18 seconds a pair on E-flat begins a nine-second rise. Its oscillators beat about once every eight seconds. As the third fades, B-flat enters at 41 seconds. D replaces the third at 53 seconds and the drone's echo and plate sends recede through this passage. A faint upper G follows at 72 seconds. Two brief high Ds mark the space after the lower parts have thinned.

The low dyad continues beyond three minutes. The instrument then chooses among three upper voices, giving each a finite swell and an irregular rest. The six doorways on Listen open with the actual bank envelopes. The line below them follows the mixed audio.

Tap a key to invite the Lead. At zero Activity, the drone continues and the instrument still answers a played figure. ENV shapes the played voice and its replies. ARP develops a held key on the grid. The internal drone uses six pairs with independent phases. MIDI carries the shared clock, Lead and pulse lanes. Solar bank notes are internal.

- **Activity** changes the prominence of the upper entries, the gaps between their later returns and the density of the conversation.
- **Grit** strengthens the saw component and changes pulse width, then applies the shared output drive.
- **Distance** changes the source cutoff, foreground level and room balance.
- **Drift** changes the separation of the beating pair, slow amplitude and tone motion, and the position of upper voices. The low C stays centered.
- **SELECT** changes Tension. It brings out upper intervals and changes filter edge and pulse color. **ALGORITHM** chooses a repeatable voicing, color and entrance pattern while retaining the scene's motif.
- **LFO** can move Tone, Texture, Tremolo or Pan. **OCT−/+** shifts the played invitation and reply.

The five palette names correspond to the opening dyad's oscillator mix. Vellum adds a little saw to a sine foundation. Reed mixes in a narrower pulse. Ash gives the bass and fifth a larger rounded-saw component. Glass uses two sine pairs for the opening. Hollow uses a near-square companion for its odd harmonics. The levels are trimmed so a change of spectrum carries the difference. Each variation also places the later notes in its own voicing and entrance pattern.

Blend retains oscillator phase and score position between Solar variations. A change between Solar and a legacy parent takes the outgoing drone to silence over 1,024 samples, then raises the incoming source over 1,024 samples. Echo and plate tails continue. The incoming scene can also have its own slower entrance. Hold EDIT to restart the score. Stop releases the Solar source over 0.8 seconds.

## Prototype evidence

The dry and full-mix host performances are each 250 seconds. The dry recording captures the isolated oscillator pairs, their tonal shaping and the two shared source filters. The full mix includes a keyboard invitation near 45 seconds. The two rendering programs start independent seeded performances. Time stamps in the exported MIDI log resolve to a 256-frame block. Per-window levels, DC, peak, source-to-mono measurements and control comparisons are recorded with the measurements. [Audio measurements](../../evidence/dark/solar/source-audio.json) · [Full-mix MIDI events](../../evidence/dark/solar/hall-midi.csv)

The native timing runs use the provisional package in Joakim's emulator with timed LCD at 160 MHz. They cover the opening dyad and beating third, high macro settings with held ARP and effects, and rapid changes between source families. Actual bank levels and audio timing counters were read from emulator RAM. [Target measurements](../../evidence/dark/solar/source-native.json)

The oscillator study covers coherent stationary tones, pulse widths, filtered residue, glides and beat rates using the existing BLEP and TPT helpers. To reproduce it, compile the test with `cc -std=c11 -O2 -ffp-contract=off -DEN_HOST -Ifirmware/src/dsp tests/host/solar_oscillator_study.c -lm -o build/host/study`, then run `.venv/bin/python tools/measure_solar_oscillators.py build/host/study`. [C harness](../../tests/host/solar_oscillator_study.c) · [Analysis](../../tools/measure_solar_oscillators.py) · [Results](../../evidence/dark/solar/oscillator-study/results.json)

These are host and emulator measurements. Listening, comparison with the SOLAR hardware and testing on a physical FM-1 remain open.
