# FM1 Dark 0.7 verification — 2026-11-29

## Exact artifact and resources

`dist/fm1-dark.fwsc` and `dist/fm1-dark-0.7.fwsc`: **611800 bytes**; SHA-256 `08a4f6dd54004884b846291f12aff0497be56fa82b0116943a0aad47fd3468f1`. App 340860 bytes of 581564, leaving 240704. Main RAM 93776/98304 (4528 free); pool 334108/344064 (9956 free). Build, minimum pool-reserve, RAM-text, no-soft-double and hardware-register-scope checks pass. `tools/build_dark.sh --release 0.7` rebuilds byte-identically (`cmp` exit 0). Evidence: `evidence/dark/performance/build.log`, `reproducible-build.log`, `manifest.json`.

The local Apple Silicon Mac checkout remains `/Users/bot/fm1_dark/fm1-dark`, independent of the existing composer project and based on AISLING `a29b1bea25ddc236d7e3798ceee35452e11a5c54`. Nothing was pushed, published or flashed to hardware. Previous 0.6/0.5 packages and [0.6 report](VERIFICATION-0.6.md) remain.

## Actual firmware emulator

Joakim's existing native arm64 `fm1-live 0.5.1(c7e47c4fc)` at `/Users/bot/Claude/Projects/fm1-composer/vendor/fm1-emu/fm1-live`, `--mhz 160 --midi none`. Tests load the package hash above. Firmware `en_dbg` is decoded from this exact build's RAM symbol address. Input scripts, CLI commands, RAM, raw audio, rendered panels, logs and JSON summaries are retained under `evidence/dark/performance/`.

| Actual package run | Coverage | Max render us | Late audio halves | Boots/run | Recorded crash |
| --- | --- | ---: | ---: | ---: | ---: |
|32 parents ×45s | Play, key/reply gesture, Tension, four macro extremes |4956|0|1|0|
|12 expressive cases ×90s, timed LCD | Three families; all four LFO destinations and all five shapes across cases; ENV, arp-held keys/release, SEQ, mixer, max macros, generation, restart, modulation enable/disable/route changes, Stop |5908|0|1|0|
|120s integration, timed LCD | Keys/octave, views, parent/variation changes, Blend/Restart, Hold and Stop |5362|0|1|0|

The nominal 256-frame period is 5804 us. **4 expressive cases had a maximum above that period**; peak 5908 us is 104 us above nominal. This is not described as every render fitting within one period. The inherited platform renders one half ahead, explicitly allowing an isolated longer render when following work is lighter (`main_fm1.c:11`). The actual deadline oracle is the late-half counter, which remained 0 in every run. No unlimited CPU headroom is implied. `tools/bench_dark.py` records `within_nominal` for every case, asserts zero late halves/crashes and a maximum below two periods. This gate follows the platform's existing ahead-buffer design; it was corrected after reading that design rather than hiding the above-period measurements.

Exploration localized the highest spike to sustained playback/lead re-entry after restart, not the immediate button command. Disabling restart avoided it; moving the UI to Listen did not. Existing clock-pulse boundaries split a half into fragments and repeat render setup; max timing includes nested input interrupts. These observations do not establish a complete cycle profile. Intermediate probes and superseded binaries are explicitly separate from final summaries.

The 52 s actual-package preview `dist/fm1-dark-0.7-preview.mp4` shows ENV, LFO, ARP, SEQ, mixer, effects and Listen with real audio. H.264 480×480/10fps +AAC,52s, FFmpeg encode/decode verified. The film stream includes boot silence and uses 44100 Hz; no extra delay was added. Captured frames, audio, selected PNGs and encode/ffprobe evidence are in `film/`. They are not generated mock screens.

## Actual persistence and migration

Native emulator tests load old 0.6 scene records into a fresh 0.7 code image, migrate, save edited new controls and restart a fresh process. Only the four old A/B scene sector pairs were overlaid; the entire old flash file must not replace the new program image. `persistence/fixture.json` records exact fixture hashes/addresses. An earlier fixture with the old full program and a too-early startup button press were rejected during verification and repeated correctly; neither is claimed evidence for migration.

The final new-code RAM checks preserve parent 31, internal variation 7 (display 8), octave +1 and macro values 54/92/82/78. New-control defaults on import are ADSR 0/50/100/0, LFO 25/0/Sine/Tone and ARP Off/eighth/1 octave/65 gate. Saving and reopening returns exact edits **23/64/75/60,75/80/Wander/Pan,Random/sixteenth/2 octaves/90 gate**, with the original macro/scene/variation values unchanged. Raw RAM and actual panels before/after accompany `persistence/summary.json`.

## Host acceptance

`sh tools/check_dark.sh` exits0 (`checks.log`). Additional integrated expression tests pass UBSan/array-bounds sanitization (`expression-ubsan.log`).

- All 32 scene audio bounds, key invitations/in-scale answer-role events, quiet-Activity replies, control clamping, 128 endpoint-pair audio comparisons, Blend clock/target and Restart motif/arrangement checks pass.
- All 32 texture programs and five engines remain deterministic/distinct/bounded; 1,024 generated payloads remain repeatable, unique, in-scale, parameter-valid, with 32 distinct lead-patch variations per parent. This does not mean all 1,024 were run in the CPU emulator.
- ENV defaults compare exact original one-pole float samples. Explicit ADSR timing, sustain edits, release/retrigger, legato and bounded state pass. Randomized envelope/LFO property checks include 12,000 blocks and adversarial long-block interpolation; private LFO seeds, all five shapes, rate endpoints, zero-depth exact settling and slew bounds pass. State is 64 B envelope +32 B LFO, with no delay buffers or heap.
- Real mixed-audio tests show all four LFO targets change output. The slow-attack fixture has early power 0.0769 of baseline; sustain 20 has held power 0.0404 of sustain 100; long-release tail energy exceeds the default. The phrase clock is stopped for the isolated tail measurement so an automatic answer cannot mask it.
- Four arp styles pass order/direction, in-scale multi-octave, release-to-answer, disable/re-enable, held-key Stop and MIDI all-notes-off checks. Original gesture capture remains the reply seed; generated repeats do not overwrite it.
- The actual-audio tremolo-depth regression changed first 32-frame relative difference from 0.488778 with an abrupt gain offset to 0.004010 with the safe ramp. Pan and destination routing also slew. Drive THD/RMS/DC/silence and moved-gain transitions remain valid after caching the stationary limit; a sub-ulp settling regression ensures the cache is actually reached.
- The explicit SEQ Chance ceiling remains effective at Activity 100; Chance 0 produces no notes in that lane. All page knob bounds, global encoder roles, lane selection, active LEDs, HOME return, EDIT tap/one-shot 700 ms hold, and persistence of all 12 controls through generation pass real-app scenarios. Rendered host and actual CPU-panel screenshots were inspected.
- Format 2 stores 149 parameters in 3432-byte records. In-place migration preserves all 137 original values/capture bytes across 32 old-format slots, seeds/views/pools/globals, with exact defaults for the new controls. Atomic A/B snapshot recovery passes 64 interruption boundaries, repeated failures/reboots, corruption fallback and legacy conversion. Cold pack I/O and disk staging share one 3840-byte main-thread buffer; validated pack reload/title/roundtrip/removal and bounded legacy link tests pass.
- OTA tests against the delivered 0.7 package pass CRC/identity, staging/commit, cleanup and aborted transfer behavior (`ota-final-package.log`). No physical firmware update was attempted.

## Scope and limitations

[Performance guide](PERFORMANCE-GUIDE.md) describes each button and meaningful ranges. [Source study](PERFORMANCE-SOURCES.md) pins actual GR!MM, FRASIL and Prysm source learning and original-code boundaries; AISLING remains scheduler/phrase-memory/platform/voice/effects base. Niagara and LIRA notices, licenses and earlier source provenance are retained.

This uses the emulator's default JIT timing model plus timed LCD. Calibrated strict interpreter and physical hardware remain untested. No hours-long device soak, analog-output check, listening panel or usability study was performed; no claim of subjective haunted/psychedelic impact follows from numerical tests. The inherited broad AISLING suite has changed golden sound/UI/pack expectations and is not described as green. ASan initialization on this Mac previously hung before main; it is not claimed passed. The focused Dark gate and UBSan checks above are green.

No additional simultaneous voices, samples or long delays were added. The original 32-parent/32-variation design remains. Legacy whole-project USB export is still refused safely; native SAVE preserves the expanded 32-parent bank. Corresponding source and retained licenses are supplied in `dist/fm1-dark-source.tar.gz`.
