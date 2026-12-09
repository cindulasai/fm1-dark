# FM1 Dark 0.14.0 verification

Package `fm1-dark-0.14.0.fwsc`, **611,828 bytes**, M-VAVE FM-1 identity `FM-1_108001400`.

```
SHA-256 d4e84a5ec05a2969a6d49b9150ddfff04e69b9f60e95c01de784889ed1222568
```

## At 160 MHz

Joakim Eriksson’s native FM-1 emulator ran each stress test for 60 seconds with timed LCD enabled. The script raised all eight drone levels, adjusted Tone, Motion, Beat and Room, enabled both pulse lanes, and played notes. The two new pages and the final layer settings were verified in emulator RAM. Every drone reached maximum level. Scripted Tone, Motion, Beat and Room values varied by run.

| Scene and emulator profile | Longest render | Late halves | Boots |
| --- | ---: | ---: | ---: |
| 57. Abyssal Lung, standard P25Q80 | 2,851 µs | 0 | 1 |
| 57. Abyssal Lung, standard UC25HQ80 | 2,851 µs | 0 | 1 |
| 57. Abyssal Lung, strict P25Q80 | 6,824 µs | 0 | 1 |
| 63. Throat of Stone, strict P25Q80 | 7,159 µs | 1 | 1 |
| 69. Null Beacon, strict UC25HQ80 | 6,954 µs | 0 | 1 |

The longest strict render took 7,159 µs. A nominal audio half is 5,804 µs. The engine renders ahead. The strict Reed stress run reported one late half. No tested run reset or crashed. Regular scene parameters also survived save and reboot on both flash-chip profiles.

## Other checks

- The host suite passed scene, storage, control, and legacy MIDI regressions. Individual drone dry signals and Room sends were isolated in the test. Tone, Motion, Beat, Live Mix, layer selection, undo, redo and A/B also passed.
- A clean Chromium session fetched the exact package, played notes, exercised the Drone Layers and Live Tools pages, and verified browser save and reload. The small panel was also checked at phone width.
- The package passed the local and M-VAVE SDK validators and the update-loader simulation, including interrupted-transfer checks.

Physical installation and rollback of this package are pending. The emulated flash checks cover the two supported chip profiles.
