# Drone Layers

FM1 Dark keeps a low center while other tones beat against it, open out or recede. The Drone Layers editor lets you shape those voices individually during playback.

Tap **EDIT** to open the mixer. Its four knobs still control Drone, Lead, Pulse 1 and Pulse 2. Tap EDIT through Lead sound and Drone sound to reach **Drone layers**. This page lists the layers available in the current scene and shows their levels. The highlighted row follows K1.

| Page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| Drone layers | Choose a layer | Level | Tone | Motion |
| Drone space and beat | Choose a layer | Beat | Room | Motion |

Tap **EDIT** once from Drone layers for the space and beat page, and again for the mixer. **HOME** returns to the main screen. **PRESETS** still chooses a scene, **ALGORITHM** changes its voicing, and **SELECT** adds tension.

- **Level** fades a layer. Zero is off. On a scored Solar layer, 50 is the original level. Raising it above 50 also gives a voice that enters later a quiet preview.
- **Tone** moves the layer from round and dark to more open and harmonic.
- **Motion** changes how far the layer moves around its center.
- **Beat** increases the slow pulse between nearby oscillators. The upper layers allow a wider beat than the bass.
- **Room** sends more of this layer into the shared reverb. The extra send rolls off bass to leave space for the dry foundation. The main FX page still controls the scene’s room.

Try **57. Abyssal Lung**. Let its pedal settle, raise **Halo**, make it brighter with Tone, then give it room and a gentle beat. Try a phrase on the keys and listen for the melody against the moving background. The newer Solar-inspired scenes expose all eight layers. Other scenes offer three, four, five, or seven, depending on their engine.

Drone Layer edits follow each scene during the session, survive Algorithm changes, and take part in A/B and grouped undo and redo. A power cycle restores their scene defaults. The existing SAVE format continues to store the regular scene parameters and patterns.

## Design references

- ELTA’s independently mixed drone voices and slight stereo differences informed the division into dry low layers and moving layers above them. [Solar 42F manual](https://www.eltamusic.com/_files/ugd/12d408_d4c9881033524945ae276dc3559589ff.pdf)
- LYRA-8’s independently tuned pairs suggested giving each layer a controlled beat. TERRA’s playable timbre controls informed the use of a few fixed controls for each layer. [LYRA-8 manual](https://somasynths.com/wp-content/uploads/2020/11/LYRA-8_manual_Eng_V2_1.pdf) · [SOMA TERRA](https://somasynths.com/terra/)
- Niagara Drift demonstrates how different oscillator relationships can be heard clearly on the FM-1. The additional Dark voices use the project’s existing sine table and original pitches, mixes and modulation, with a small harmonic set and no discontinuous waveform edges. [Niagara Drift source](https://github.com/evanyerburgh/niagara-drift) · [Välimäki and Huovilainen on virtual analog synthesis](https://research.aalto.fi/en/publications/oscillator-and-filter-algorithms-for-virtual-analog-synthesis/)
- Lustmord’s approach to spatial sound and bass contrast informed leaving the low pedal focused while letting upper tones move into a shared room. The added send is high-passed so the reverb need not carry the full weight of the low drone. [Interview with Brian Williams](https://www.carlabrahamsson.com/music/an-interview-with-brian-williams-of-lustmord-2011/) · [Sound On Sound on reverb treatments](https://www.soundonsound.com/techniques/how-optimise-your-reverb-treatments)
