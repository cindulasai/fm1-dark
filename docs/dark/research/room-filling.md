# Room-filling drones on hi-fi speakers

Sources are in [sources.md](sources.md). **Engineering note** marks our own practice, to be verified by measurement and listening.

## Psychoacoustics we can use

- **Missing fundamental:** harmonics at 200, 300, 400, 500 Hz make a 100 Hz pitch audible even if 100 Hz is absent. Commercial bass enhancers (for example MaxxBass) synthesise harmonics above the band a small speaker can't reproduce. Some listeners hear the overtones rather than the implied pitch, so this is not universal.
- **Room modes:** f = (c/2)·√((l/Lx)² + (m/Ly)² + (n/Lz)²). Most rooms resonate between **20 and 200 Hz**; axial modes carry the most energy. Absorption barely works below 50–100 Hz. EQ fixes only one seat, and large bass boosts eat headroom.
- **Precedence (Haas):** two copies fuse within 1–5 ms (clicks) or up to about 40 ms (complex sounds). A single reflection at 5–30 ms can be up to 10 dB louder without being heard as an echo, and it adds spaciousness. Delaying ambience by 10–20 ms decorrelates it so it can't be localised.
- **Widening:** stereo taps of different lengths (for example 11 ms / 13 ms), ±5 cent pitch offsets, filtered between 400 Hz and 5 kHz; check in mono.

## Rules for 0.15 engines

1. **Mono, centred bass.** Below about 120 Hz every engine sums to mono (engineering note; the existing deep scenes already keep the dry bass out of the short widening delays and send less bass to the room — see [../LONG-LISTENING.md](../LONG-LISTENING.md)).
2. **Fundamental in the reproducible band, weight in the harmonics.** Keep the lowest strong fundamental at or above about 40 Hz (engineering note: many bookshelf speakers roll off around 45–60 Hz and floorstanders around 30–40 Hz; check the actual speaker specs). Give each engine 2nd–5th harmonic content, so small speakers imply the root and large ones add real sub.
3. **Don't park energy on one frequency for long.** Slow pitch drift (a few cents) and beating spread sustained bass across nearby frequencies, so no single room mode is excited constantly.
4. **Envelop with decorrelated upper partials.** Upper voices get independent drift, pan and two slightly different processing chains. Reverb sends cut the lows (already done in deep scenes).
5. **Breathing.** Slow amplitude beating (0.05–0.5 Hz) and swells make the bed feel alive rather than static (engineering note, consistent with SOLAR and LYRA practice).
6. **Headroom.** Engines are level-matched by loudness (A-weighted RMS in the host suite), not by peak, so switching ALGORITHM keeps a steady perceived volume, and the master soft-clip is never driven constantly.
