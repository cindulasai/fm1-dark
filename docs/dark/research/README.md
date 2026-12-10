# FM1 Dark research library

Research gathered for the 0.15 engine expansion (ALGORITHM positions 33–64), kept so that future scenes, presets and engines can be designed from it rather than re-researched.

Scope rule set by the project owner (2026-12-10): **dark synths and dark-sounding instruments only**, and every engine must **sound analog** — like a high-end analog instrument, never sterile or "digital".

| File | What it holds | Use it when |
| --- | --- | --- |
| [solar-42f.md](solar-42f.md) | ELTA SOLAR 42F manual study: negistor drone voices, Papa Srapa voices, Polivoks filters, effect cartridges | Designing Solar-family drones, cluster voices, noise voices, effect pairings |
| [lyra-8.md](lyra-8.md) | SOMA LYRA-8 manual study, plus Pulsar-23, Terra, Enner | Designing organismic FM loops, hold drones, self-oscillating delays |
| [dark-instruments.md](dark-instruments.md) | VCS3, Polivoks, MS-20, ARP 2600, CS-80, PPG, Buchla/West Coast, Benjolin, Trautonium and subharmonics, Mutable resonators, Erica, Bastl | Choosing an instrument lineage for a new voice |
| [dark-artists.md](dark-artists.md) | Lustmord, Cryo Chamber, Deathprod, Hecker, Radigue, Basinski, Kammarheit, Cortini; forum threads | Writing scene character, arrangement and texture |
| [acoustic-drones.md](acoustic-drones.md) | Tanpura jawari, singing bowls, gongs, overtone singing, didgeridoo, organ mixtures, Shepard–Risset | Building resonant-body voices through analog means |
| [analog-modeling.md](analog-modeling.md) | Why analog sounds analog; LPG, Buchla 259 constants, Rungler, wavefolders, ADAA, nonlinear filters | Implementing any engine |
| [room-filling.md](room-filling.md) | Missing fundamental, room modes, precedence effect, stereo decorrelation | Mixing low end and width for hi-fi playback |
| [engines-0.15.md](engines-0.15.md) | The 32 engines as built: lineage, method, controls, distinctness evidence | Adding scenes that feature a particular engine |
| [sources.md](sources.md) | Every URL consulted, its status, and what could not be verified | Checking provenance |

## How to use this for future presets

1. Pick the emotional target (for example *ritual*, *industrial*, *abyssal*, *cosmic*).
2. Use `dark-artists.md` for the arrangement idea and `engines-0.15.md` for an engine whose character matches it.
3. Check `room-filling.md` before choosing a register: keep the fundamental where hi-fi speakers reproduce it and let the harmonics carry the weight.
4. Any claim marked **engineering note** is our own synthesis knowledge rather than a fetched source; verify it by rendering and listening.

## Evidence standard

Statements that come from a fetched manual or page are attributed in `sources.md`. Where a source could not be read (Reddit blocks automated access; several manufacturer PDFs have moved), the file says so instead of filling gaps from memory. The FM1 Dark DSP is original code; these documents describe instrument behaviour and do not claim that any engine reproduces a hardware product.
