# The Journey: music in movements (1.1)

Press PLAY and leave FM1 Dark alone for an evening. Since 1.1 it no longer only varies: it **travels**. The music
unfolds in **movements** of about 20 to 40 minutes. Each one emerges from the dark, opens up step by step, builds to a
summit, dissolves, rests on the scene's home chord, and then the next movement begins. No two movements have the same
shape, and every PLAY starts a new journey.

The home screen shows the stage at the right of the voice line (**Emerge, Unfold, Develop, Summit, Dissolve, Rest**).
The screen reader names the movement and its stage.

## What you hear

| Stage | Share | What happens |
|---|---|---|
| **Emergence** | ~10% | Dark, sparse and far. Mostly the drone and the air. The harmony stays on the scene's own loop. |
| **Unfolding** | ~38% | The sound opens in **four terraces**: a step brighter and busier, held for a while, then the next. The drone voice explores near-sounding ALGORITHM positions here. |
| **Development** | ~22% | The Lead states its theme. The motifs develop faster. The harmony wanders further. The drone voice heads home. |
| **Summit** | ~13% | The brightest, fullest and nearest point, about 2 dB over the scene's normal level. The theme returns, in the scene's own drone voice. |
| **Dissolution** | ~12% | Thins and darkens and recedes. The harmony walks home. |
| **Rest** | ≥160 s | The home chord and the home sound, held dark: the breath before the next movement. |

Each layer follows the movement with its own delay (drone 0 s, atmosphere 13 s, sequence 29 s, lead 47 s,
sequence 2 71 s), so the layers never move together. This is the principle of Brian Eno's tape loops of unequal
length.

## Where it comes from

The form takes its cue from how a Carnatic concert holds a listener for hours (FM1 Carnatic's composer). The
alapana opens the raga one note at a time. A theme is stated and developed. Intensity builds to a climax, and the
piece comes home to Sa before the next begins. Here that form is expressed in dark ambient's own means:
- **the dhrupad alap:** a drone, then a slow climb in density, then a pulse;
- **Éliane Radigue:** slow crossfades and emerging partials;
- **Gérard Grisey's spectral process:** a spectrum opening and closing like breath;
- **Lustmord:** slow, vast, and always taking you somewhere.

## Your hands

Everything the Journey moves is an offset on what the knobs set (brightness, Activity's density and chances,
Distance, the master level). Turning a knob still works as before.
- **Evolve at 0** turns the Journey off: the sound is exactly 1.0's.
- **Evolve above 40** makes the movements shorter: 13 to 23 minutes at 100.
- **Lock** holds the Journey where it is.
- **Stopping** pauses the Journey.
- **PLAY from the top** starts a new Journey.
- **Changing scene** continues the Journey where it was.

## Levels

Each scene's layers grow louder or quieter by themselves as they open, from about +4 dB in one scene to −4 dB in
another. `tools/journey_levels.py` measures every scene at the curve's −1, 0 and +1, with ALGORITHM at the scene's
own kind of positions and at the drone engines. It then sets `dark_journey_levels.h` (open loop, then one
closed-loop pass through the master's limiter) so that every scene follows one arc: −1.5 dB in Emergence and
+2.0 dB at the Summit, from the scene's own level. The make-up gain is held within ±6 dB and glides over about 8 s.

The arc is measured as K-weighted energy over minutes (Leq, ungated), not as gated LUFS. The Solar scenes move in
waves, with loud crests about 17 dB over their troughs. LUFS's relative gate drops the troughs, so a cut there reads
louder, and no calibration converges on that. The Solar scenes are measured over seconds 200 to 500; the others over
110 to 200.

## For developers

- **Code:** `firmware/src/dsp/dark_journey.h` holds the curve (pure and deterministic). In `amb.c`, `jn_step()`
  reads the curve once per chunk and applies the offsets.
- **Host renders:** `DARK_JOURNEY=0` holds the Journey neutral, bit for bit 1.0's sound. The calibration tools and
  the tests that pin earlier behaviour set it. `tools/repetition.py` and the soaks run with it live.
- **Tests:** `tests/host/dark_journey_test.c` covers the curve. `tests/host/dark_journey_engine_test.c` covers its
  effect through the engine.
- **Design:** [docs/superpowers/specs/2026-12-16-dark-journey-design.md](../superpowers/specs/2026-12-16-dark-journey-design.md).
