# FM1 Dark 0.13.0 verification

This report covers the 74-scene emulator release candidate for M-VAVE FM-1.

- Package `fm1-dark-0.13.0.fwsc`, 611,828 bytes, identity `FM-1_108001300`.
- SHA-256 `50d5c8adb79c1ad4037476a4d03f2037a78a1aa800a47a3a7abcb272c3f3f6d8`.
- Application 385,864 bytes. Main data/BSS 95,236 of 98,304 bytes. DSP pool 334,124 of 344,064 bytes.
- Firmware parser, the pinned M-VAVE package validator and the OTA staging simulation exercise the matching package.

The host suite exercises all 74 scenes, including in-scale replies and audible changes at both ends of the four macro knobs. It checks 2,368 distinct scene-and-variation payloads against the supported parameter bounds and preserves the 32 historical MIDI reference renders. Scene storage tests cover legacy 8-, 32-, 48- and 56-scene projects and 68 erase/program interruption points on each of four snapshot fixtures.

The exact package is exercised in Joakim Eriksson’s FM-1 CPU emulator with the display timed at 160 MHz. The release checks include a 104-second run for each new scene, held-key and macro changes under the calibrated interpreter for one scene per engine, and a fresh-process reload after editing and saving on both supported flash chips. A separate browser session verifies the package response by SHA-256 and tests Play, key input, the new bank, glide mode, macro changes, FX, SAVE and reload.

## Native emulator details

| Run | Duration | Maximum render | Late halves |
| --- | --- | --- | --- |
| All 18 new scenes with keys and Algorithm changes | 104 seconds each | 2,989 µs | 0 |
| Pressure, Reed and Interference stress tests with strict timing | 48 seconds each | 6,670 µs | 0 |
| Save and reload on Puya P25Q80 and UCUN UC25HQ80 | 18.2 seconds plus 5.5 seconds per chip | 2,711 µs | 0 |

The longest strict callback exceeded the nominal 5,804 µs half-buffer period. The emulator reported no late halves or reboots in those three runs. Save and reload retained all 158 active parameters on both emulated flash chips. The emulator also loaded a version 0.12 project and committed it in the new format.

The 18 default-timing renders peaked at 0.168 full scale. The lowest mono-to-stereo RMS ratio over those runs was 0.851.

Four 240-second host renders of presets 57, 63, 69 and 74 each retained 11 distinct lead pitches with continued melodic activity after two minutes.

Physical installation, audio output and rollback on an FM-1 remain unverified for this exact package.
