# Drone voicings

FM1 Dark 0.10 changes the sound of all 48 scenes. Their starting drone voices are chosen per scene. The scene still supplies the scale, musical material and timing. ALGORITHM moves through eight named voicings, then repeats them in three treatments. Stop on a voice and give the independent oscillators time to beat against each other.

| Voice | What to listen for |
| --- | --- |
| Ember | A steady foundation with a soft saw above it |
| Reed | A narrow pulse and a pronounced middle register |
| Brass | Brighter saw harmonics and wider beating |
| Sub | A sine-weighted drone with a dark filter |
| Wire | A narrow pulse with a more exposed resonant band |
| Moor | A darker saw with a stronger echo send |
| Swarm | A wider, faster beating pulse |
| Halo | A sine-weighted voice with a more prominent band and room tail |

The first eight positions are the open treatments. **Low** lowers the cutoff and reduces the effect sends. **Edge** opens the cutoff and widens the tuning spread. **Veil** adds the most detune and widens the space through echo and room sends. Grit is gentler through the middle of its range and still reaches the original maximum.

## Design references

- [Niagara Drift](https://github.com/evanyerburgh/niagara-drift/tree/887c3d7aa5dcb78eca2778dd910a637096438e4f) shaped the approach to partner oscillators, a stable low register, drift and voiced filter movement. Its existing drive adaptation retains its license notices.
- [Penumbra](https://github.com/MadMooneyham/Penumbra) was studied for the relationship between band-limited waves, slowly changing voice levels and ensemble movement. The code studied was revision `7c23a8a`.
- [ELTA Solar 42](https://www.eltamusic.com/solar-42f) informed the long, independently entering drone voices and the contrast between a steady foundation and a moving resonant band.
- [SOMA LYRA-8](https://somasynths.com/lyra8_specs/) and the [open LIRA-8 implementation](https://github.com/MikeMorenoDSP/LIRA-8) informed the existing interacting pitch and texture paths. The source study used revision `6a6b6cb` of LIRA-8.
- [SOMA TERRA](https://somasynths.com/terra/) informed the idea that each algorithm should feel like a distinct playable voice. FM1 Dark expresses this through oscillator blend, filter response, detune and sends.

The synthesis is original digital DSP for the M-VAVE FM-1. These references describe instrument behavior. They do not establish that a rendered scene matches a hardware patch.
