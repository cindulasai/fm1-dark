# Solar expansion implementation plan

> For agentic workers: use subagent-driven-development for sequential implementation and independent review. User approved `SOLAR-EXPANSION-DESIGN.md` on 2026-11-29. Continue through the tasks without another design approval request.

**Goal:** Deliver sixteen original, playable Solar-inspired dark scenes with safe 48-scene storage, a matching `.fwsc`/source package and actual 160 MHz emulator evidence; subsequently execute the separately researched eight-channel phase.

**Architecture:** Losslessly pack inactive scene memories while leaving the live parameter vector unchanged. Add an exclusive six-pair Solar source path using existing oscillator/filter helpers and shared effects. Preserve the old 32 source paths and deterministic variants.

**Stack:** AISLING C unity firmware, JieLi pi32v2 compiler, existing native C host tests, Python evidence scripts and Joakim's `fm1-live` emulator.

## Global constraints

- Work only in `/Users/bot/fm1_dark/fm1-dark` on `fm1-dark`; this is the already isolated project checkout requested by the user.
- Preserve `dist/fm1-dark-0.7.fwsc` and the older source archive. Baseline generic package SHA-256 is `08a4f6dd54004884b846291f12aff0497be56fa82b0116943a0aad47fd3468f1`.
- Keep parameter IDs 0–148, existing 32 scene IDs and their variant payloads stable. Append new scene IDs 32–47.
- No Penumbra implementation/presets/assets, proprietary recording or cartridge data is imported. Retain upstream license notices.
- No new effects buffers or heap allocations; pool free reserve must remain at least 8,192 bytes. Linker output establishes actual fit.
- Every shell command uses `rtk`. Verify author/committer identity before commits. Do not push or flash physical hardware.
- Eight-channel implementation starts only after the Solar package is built and verified. Research/plan its actual resource budget at that point.

## Task 1: frozen parameter codec and packed scene persistence

**Files:** create `firmware/src/app/scene_codec.h`, `tests/host/scene_codec_test.c`; modify `firmware/src/app/app.h`, `project.c`, `link.c`, `ui.c`, `tests/host/scene_storage_test.c`, `scene_link_test.c` and `tools/check_dark.sh`.

**Interfaces:** retain decoded `slot_t` as a transient/wire type. Resident scene memories use an explicit 201-byte array, with 114 parameter bytes, two pool bytes, 82 capture bytes, flag, view and variation. Provide `project_slot_get(int i, slot_t *out)`, `project_slot_put(int i,const slot_t *in)`, `project_variant_get(int i)` and `project_variant_set(int i,uint32_t variant)`. Keep live `proj.par`, `pool` and display globals available. Codec functions return failure for illegal values and invalid indices; no persistent decoded cache per scene.

- [ ] Write a test against a missing codec first. Example exhaustive property:

```c
for (int p=0;p<P_NPARAMS;p++) {
    const en_param_t *m=en_param_info(p);
    for (int value=m->lo;value<=m->hi;value++) {
        original[p]=(int16_t)value;
        assert(!scene_params_encode(bits,original));
        assert(!scene_params_decode(decoded,bits));
        assert(!memcmp(original,decoded,sizeof original));
    }
    original[p]=m->def;
}
```

- [ ] Freeze all minima/bit widths as schema 1, including seven full sixteen-bit masks. Validate encoded ranges and unused bits; use unsigned explicit bit operations. Run the codec test with `cc -std=c11 -O2 -Wall -Wextra -Werror -DEN_HOST -Ifirmware/src/dsp tests/host/scene_codec_test.c firmware/src/dsp/amb.c -lm -o build/host/scene_codec_test` and `build/host/scene_codec_test`; require exhaustive equality, malformed-input rejection and unchanged adjacent bytes.
- [ ] Expand existing persistence fixtures independently of current C layouts: DRK1, DRK2 v1/137 parameters, DRK2 v2/149 parameters. Test all old fields and captures, not only expressive defaults. First observe that new-format expectations fail on the old implementation.
- [ ] Implement packed resident slots and adapt every direct slot/seed caller. Use four records, capacity twelve scenes each, format 3/schema 1 and explicit little-endian fields. During this task support the current 32-scene count; Task 3 enables 48. Header stores actual count so short final records are bounded.
- [ ] Retain old four-by-eight decoders and A/B generation recovery. Match schema/format, write opposite committed copies, commit record zero last and skip abandoned generations. Loading must not write flash. Keep unknown pack/sample/panel bytes unchanged.
- [ ] Run storage and link tests, including every erase/program interruption, repeated failed retries, mixed-format generations, all-scene unsaved edits and save/reboot. Run the host gate. Record exact results in `.superpowers/sdd/solar-storage-report.md`; commit only task files and request independent spec/quality review before Task 2.

## Task 2: source module with one prototype identity

**Files:** create `firmware/src/dsp/dark_solar.h`, `dark_solar_scenes.h`, `tests/host/dark_solar_test.c`; modify `firmware/src/dsp/amb.c`, `amb.h`, `dark_scenes.h`, `firmware/src/app/ui.c`, affected count/bounds tests and `tools/check_dark.sh`.

**Interfaces:** source state owns twelve phases, six independent target/gain ramps, stereo filter state, motion clock and private RNG. Provide internal initialization/configuration/process functions; input configuration contains scene identity, variation, six note roles, waveform choices, motion score and gain/filter bounds. Process writes existing `drl/drr`, does not allocate buffers, and accepts actual Activity/Grit/Distance/Drift and performance modulation. Implement the first fully authored scene, Palimpsest Hall, at ID 32 with count 33, so the prototype can be measured through the actual firmware/UI without a mock identity. Task 3 adds the remaining fifteen. Keep `EN_NAIRS=32` and its custom-air sentinel stable; select new authored motifs through audio-owned scene identity rather than renumbering the legacy parameter.

- [ ] Write module behavior tests first: sustained finite output, silent stopped state, release tail, distinct pair beat frequencies, bounded DC and phase-continuous parameter changes. Use the actual project helpers by including `amb.c`, following `dark_variants_test.c`.
- [ ] Implement one original low-register prototype. Compute pitch/filter targets outside the sample loop; use existing full-rate BLEP saw/pulse and sine helpers. Sum stereo banks into shared filters. Avoid compulsory noise/FM/drive.
- [ ] Add an exclusive source branch that retires both old drone loops and texture work for Solar identities. New envelope state must work when legacy drone flags are off. Commit its dry signal and effect sends through the common end of `render_drone` before returning; an early return after filling `drl/drr` alone would discard audio. Intra-family Blend ramps existing state; cross-family handoff fades down, switches renderer at silence and fades up while shared effects continue. Restart resets entrance/motion score explicitly.
- [ ] Route texture/tone/pan LFO and Tension into the new path. Keep pulse lanes, manual invitation, reply, ENV/ARP and mixer connected. Add tests that control changes alter real output, zero LFO depth settles, root/scale stay valid and no old renderer runs in the new branch.
- [ ] Run focused DSP tests and build a provisional target image. Measure the real exclusive branch at 160 MHz before allowing more oscillator count or effect work. Commit after independent spec/quality review.

## Task 3: sixteen authored anchors, 32 meaningful sub-scenes each and UI integration

**Files:** extend `firmware/src/dsp/dark_solar_scenes.h`; modify `dark_scenes.h`, `amb.h`, `amb.c`, `firmware/src/app/ui.c`, `tests/host/dark_test.c`, `dark_variants_test.c`, storage/link tests and `tests/scenarios/dark_solar.amb`.

**Interfaces:** complete IDs 32–47 and family 3, displayed as `Solar / Haunted`, appending the remaining fifteen to Task 2's real first anchor. Curated configurations and motifs come from the approved scene document. Existing `en_piece`, `en_piece_variant`, `en_scene_patch_seed` APIs remain unchanged; scene and variant IDs still cross the audio queue. New immutable Solar configurations are selected from the audio-owned identity, never from an unsafe shared mutable payload.

- [ ] Snapshot old 32×32 parameter/voice payload hashes before modifying generation; add regression comparisons. Add new tests requiring 48 parents, 16 family-3 records, scale-valid motifs, distinct new configurations and 32 deterministic bounded variants per new anchor. Observe missing-family/count failures first.
- [ ] Implement every authored harmonic body, delayed entrance, withheld answer and long score as actual data/behavior. At least three-minute renders must expose each complete arc. Retain the old generator unmodified for IDs below 32. New variants change actual bank/register/waveform/motion choices within the parent identity.
- [ ] Enable 48 memory slots and retain migration of old 32 memories; initialize only new IDs. Repeat the all-slot persistence and power-cut tests with 48 parents.
- [ ] Add the fourth family label and informative source/variation display without changing global knob roles. Check HOME and every performance page, PRESET/ALGO distinction, Tension, OCT and Blend/Restart. Implement a fourth-family animation derived from actual motion/voice state, with bounded UI work.
- [ ] Run the full host gate, old payload regression, all 512 new generated configurations and meaningful render/control comparisons. Review implementation against each scene score, not merely its name. Commit after independent spec/quality review.

## Task 4: real target verification and versioned Solar deliverable

**Files:** update `tools/bench_dark.py` for count/family coverage, add `tools/verify_solar.py` if needed, update `docs/dark/VERIFICATION.md`, `PERFORMANCE-GUIDE.md`, `SCENE-STORAGE.md`; create `evidence/dark/solar/manifest.json`, metrics and listening guide; package `dist/fm1-dark-0.8.fwsc` with matching source archive.

- [ ] Build using `EN_JOBS=2 rtk proxy sh tools/build_dark.sh --release 0.8` with the existing toolchain wrapper. Inspect main RAM, pool reserve and app flash size. Treat build failure as a defect to fix, never an acceptance exception.
- [ ] Run the 48-parent actual-emulator sweep at 160 MHz, plus all new engine/variation shapes, macro extremes, expressive routes, maximum effects/ARP, intra/cross-family transitions and timed-LCD integration. Require one boot, no crash and zero late halves. Record maximum callback time and nominal-period overruns separately.
- [ ] Test real emulator migration from existing 0.7 scene sectors into the new program image; save/reload old and new edited scenes and compare all fields. Preserve the original fixture and verify old-image restoration. No physical-flash or hardware-pass claim.
- [ ] Export at least 180 seconds for each new parent with its intended space, dry comparisons and representative control A/B captures. Avoid large duplicate raw dumps; keep WAV local/ignored and retain metrics/configuration provenance. Perform signal/DC/peak/mono/alias checks and clearly distinguish measured findings from actual listening evidence.
- [ ] Preserve versioned 0.7 artifacts, update generic `.fwsc`, verify OTA structure/hash and exact byte count, make a matching source archive from the committed release, and byte-check critical source/license/package files. Update self-load instructions and exact binary path.
- [ ] Independent final review covers storage, DSP lifecycle, controls, source originality and evidence. Fix important findings and rerun affected checks. Commit verified Solar release and report its actual pass boundaries.

## Task 5: eight-channel feature, after Task 4

- [ ] Use the completed Solar link/timing profile and pinned composer revision `610bb9067a08beed32439830b81fb72ec446e4e1` to research the shared voice budget, stealing fades, event scheduling and mixer/persistence costs. Read actual source rather than assuming its 16-voice budget transfers to Dark.
- [ ] Write the eight-role design and implementation plan with concrete state sizes, allocation rules, per-role controls, saved data schema and stress scenarios. The user has authorized this phase; continue autonomously within that scope and bring back only a material unresolved product choice.
- [ ] Implement and review the bounded eight-channel enhancement through test-first tasks using the measured resource budget. Preserve the verified Solar image as rollback baseline. Require all-eight-active rendering, note lifecycle/stealing tests, save migration and zero-late 160 MHz evidence before describing the capacity as delivered.

## Progress ledger

Task status and exact commits/reviews live in `.superpowers/sdd/progress.md`; reports live beside it. Research commit: `9ce9afb`. Do not repeat completed tasks after context compaction.
