# Solar expansion: 48-scene storage feasibility

Research only. This document proposes a storage design; no firmware implementation, migration, erase or deployment is authorized by it. The sixteen new parent scenes would be appended as IDs 32–47. IDs 0–31 and their existing 32 variation identities remain unchanged. Eight-channel enhancement belongs to a later phase after Solar is complete and verified; the budget example below reserves room for possible metadata without defining that feature.

## Finding and recommendation

Forty-eight fully editable parents fit without new flash sectors if scene memories use a fixed, lossless packed representation instead of resident `int16_t[149]` arrays. Keep the currently playing parameter vector decoded, retain all 48 memories in RAM, and continue using the existing four A/B object pairs with twelve scenes per record. Scene selection then remains free of flash writes and retains unsaved edits across every parent.

Prefer fixed-width bit packing of absolute parameter values. This is not a sparse cache or a factory-relative delta: every legal value and every captured sequence byte has a guaranteed place, even after all controls on all 48 scenes have been edited. The simpler byte-coded variant also fits today, but leaves less room for the separately planned future metadata.

## Evidence from the current source

The baseline build supplied for this review uses main RAM 93,776/98,304 bytes (4,528 free), pool RAM 334,108/344,064 bytes (9,956 free), and code 340,860 bytes. The build explicitly requires at least 8,192 pool bytes free: [tools/build.py](../../tools/build.py#L298).

The current project stores 32 full slots and 32 `uint32_t` variation IDs: [app.h](../../firmware/src/app/app.h#L19). The actual capture size is **82 bytes**, not 96: [amb.h](../../firmware/src/dsp/amb.h#L146). A read-only host probe compiled against the actual parameter definitions and DSP reported:

```text
params=149 narrow=142 wide=7 compact_bytes=156
bitpacked_bits=908 bitpacked_bytes=114
seq=82 slot=384 proj=12744 metadata=328
```

The seven full-width parameters are IDs 89–95: Steps, Steps 2, Octaves, Octaves 2, Skips, Accents and Accents 2. Each permits the entire signed 16-bit range. All other 142 ranges have a maximum-minus-minimum no larger than 255, including signed controls and Tempo: [PARAMS](../../firmware/src/dsp/amb.c#L48). The probe summed `ceil(log2(hi-lo+1))` over all 149 ranges to obtain 908 bits; the seven mask values each consume sixteen bits. No assumptions about typical edits, zero masks or unused captures enter these numbers.

The existing storage staging union already shares a single 3,840-byte allocation between scene records and cold pack transfers: [project.c](../../firmware/src/app/project.c#L81). Existing load/save code finds a complete common generation across A/B copies and writes only opposite committed copies, with record zero last: [project_load/project_save](../../firmware/src/app/project.c#L276). Retain that transaction rule.

## Approach A: all memories resident, losslessly packed

Use a schema with immutable per-parameter minima and bit widths. Encode each narrow value as `value - minimum`; encode the seven mask values as their exact sixteen-bit patterns. Explicit byte/bit operations avoid alignment, signed-shift and packed-struct dependencies. Store the codec/schema identifier in the disk header; a later range change must add a decoder/schema rather than reinterpret old bits using a changed live parameter table.

Each scene has a fixed 201-byte logical record:

| Field | Bytes |
| --- | ---: |
| All 149 absolute parameter values | 114 |
| Custom scale pool, explicit little endian | 2 |
| Complete captured sequence | 82 |
| Capture-present flag | 1 |
| Screen view | 1 |
| Variation number, validated 0–31 | 1 |
| **Total** | **201** |

Use an explicit byte-array layout, so 201 is the actual stride rather than a struct size rounded by alignment. Captures always receive their full 82-byte allocation, including when the capture flag is zero. Keeping the variation in one byte loses nothing because current validation accepts only 0–31. Keep the global/live project metadata and its decoded parameter vector (currently 328 bytes); do not add a second decoded full-project copy. Encoding and decoding happen only on the UI/main thread, outside the render callback. Generated patches and textures continue to cross the existing command queue by scene and variation IDs: [dark_variant](../../firmware/src/dsp/amb.c#L135).

The alternative byte codec stores 142 one-byte offsets and seven two-byte masks, giving 156 parameter bytes and a 243-byte scene. It saves implementation complexity but is less attractive for the later metadata budget.

| Layout | Resident project estimate | Main RAM estimate | Main RAM free |
| --- | ---: | ---: | ---: |
| Current 32 full slots | 12,744 | 93,776 | 4,528 |
| Naive 48 full slots | 18,952 | 99,984 | **1,680 over capacity** |
| 48 byte-coded slots | 11,992 | 93,024 | 5,280 |
| **48 bit-coded slots** | **9,976** | **91,008** | **7,296** |

The estimates retain the current 328-byte live/global allocation and replace only slot/variation storage. Final C layout, linker output and stack measurements must confirm them. The bit codec needs no new persistent RAM tables: offsets/widths can be generated into immutable code data, or computed from a frozen schema. A 149-entry table of 16-bit offsets and 8-bit widths costs 447 bytes of code data, not main or pool RAM. Pool use remains 334,108, leaving 9,956 bytes and preserving the 8,192-byte reserve before any new Solar DSP allocations. New Solar DSP working state is a separate budget and cannot spend this reserve without passing the build gate.

### Proposed format 3 and unchanged physical map

Use four records of twelve scenes. A concrete bounded layout is a 192-byte header plus twelve 201-byte scene records: **2,604 bytes per payload**, leaving 1,236 of the existing 3,840-byte object capacity. The header includes magic/version, schema/count, generation, record index/count, first scene/count, total scene count, active parent, global display settings, active pool/view and the 114-byte live parameter vector; unused header bytes are explicit reserved zeros. Validate every count and index, codec identity, payload length, value range, pool, capture flag, view and variation number.

| Object | New scene IDs | Existing A/B sectors |
| --- | --- | --- |
| `OBJ_PROJ` / `OBJ_SCENE0` | 0–11 | `0xFC000`, `0xFD000` |
| `OBJ_SCENE1` | 12–23 | `0x9B000`, `0x9C000` |
| `OBJ_SCENE2` | 24–35 | `0x9D000`, `0x9E000` |
| `OBJ_SCENE3` | 36–47 | `0xDE000`, `0xDF000` |

These are the current addresses, not newly claimed storage: [st_sector](../../firmware/src/storage.c#L48), [plat.h](../../firmware/src/app/plat.h#L43). Leave the installed pack pair `0x97000`/`0x98000`, old external-pack project pair `0x99000`/`0x9A000`, panel pair `0xDC000`/`0xDD000`, sample slots `0xA0000`–`0xDBFFF`, OTA area and loader intact. The storage-map test explicitly forbids sample-slot overlaps: [storage_test.c](../../tests/storage_test.c#L95). Broad writable data-region bounds do not establish that sample sectors are free.

Continue reusing the 3,840-byte pack/record staging union. No additional bank buffer is needed. A format-3 transaction writes records 1–3 then 0 into opposite committed copies. Recovery must match generation **and format/schema**, including when old eight-scene and new twelve-scene records coexist during migration. Never mix formats merely because their generation numbers happen to match.

### Migration and preservation

First boot reads without writing flash. Decode the complete newest valid old snapshot using its own mapping: DRK2 format 2 means four groups of eight 149-parameter slots; DRK2 format 1 means four groups of eight 137-parameter slots; DRK1 means the newest CRC-valid eight-scene legacy copy. Preserve every existing absolute control value, custom pool, sequence, view, active scene, global setting and variation. New expressive controls receive the established defaults only when absent in the older schema. Initialize IDs 32–47 from their new original recipes with variation 0. Keep the first 32 recipes, IDs and deterministic generator inputs stable; do not regenerate a user's edited slots from a factory recipe.

An explicit SAVE writes the new layout opposite the old committed copies, then commits record zero last. Failed writes and retries must retain the prior complete snapshot, just as the current implementation does. The first successful conversion still leaves the previous old-format snapshot in the other copies. Later saves will eventually reuse those copies, so permanent downgrade preservation requires an external verified archive; two physical copies cannot retain two atomic Solar snapshots plus an immutable full old snapshot indefinitely.

Preserve the existing 0.7 binary/package and capture a verified raw backup before migration is enabled. Four scene pairs occupy 32,768 bytes; archiving those plus pack, old pack-project and panel pairs occupies 57,344 bytes. Keep raw headers/CRCs and opaque unrelated bytes. Current legacy USB whole-project/flash transfers are intentionally refused, so a working versioned backup/restore or read-only raw extraction path is a prerequisite for claiming user-verifiable rollback: [link.c](../../firmware/src/app/link.c#L339). Do not claim that the existing editor already exports these backups. Preserve the archive outside the firmware update output directory and verify restoration with the old firmware in a controlled test. No pack bytes or old pack-project sectors may be reused to avoid this work.

The packed representation requires explicit accessors for slot reads/writes. Replace direct accesses in project keep/take/reset/generate, link slot import/copy/swap/export, and Journey's target-tempo lookup: [project.c](../../firmware/src/app/project.c#L107), [link.c](../../firmware/src/app/link.c#L212), [ui.c](../../firmware/src/app/ui.c#L1981). Avoid retaining a decoded pointer across a staging-buffer operation. Keep the old first-eight slot wire format and area IDs unless a separately versioned protocol is provided.

## Approach B: resident bank with flash-backed cold scenes

A decoded twelve-scene bank plus the current metadata would use approximately `12 × (384 + 4) + 328 = 4,984` bytes, giving main RAM about 86,016 and 12,288 free. It has an appealing headline budget. It still needs compressed flash records: twelve full slots exceed one object payload, while six eight-scene object pairs have no safe unallocated sector pairs available in the current map.

The problem is unsaved edits. With only the current bank in RAM, leaving a dirty bank must either write flash, discard its edits, refuse the transition pending SAVE, or store those edits elsewhere. A sparse delta cache has no bounded small worst case: all 149 parameters and captures may be edited on all 48 parents. Three-byte parameter/value delta pairs alone can exceed a fixed absolute codec. Silent eviction is unacceptable.

Automatic writes on live selection would also change current behavior and introduce erase latency with interrupts disabled: [fl_erase4k](../../firmware/hal/fm1_flash.h#L236). Current pack/flash writes are restricted to rest in the link. A cold-scene read is not a substitute for retaining dirty state; a generic flash read also uses the storage staging buffer and must not invalidate live transfer pointers.

A bounded hybrid can retain all 48 packed memories plus one decoded twelve-scene bank, but uses about `9,648 + 4,656 + 328 = 14,632` project bytes, leaving only 2,640 main bytes. A more elaborate cache storing only 36 packed cold scenes can save that duplication, but adds index maps, swaps and cross-bank editing logic. Neither improves on keeping all memories packed and decoding only the playing parameter vector. Do not choose pure flash paging unless the user explicitly accepts SAVE-before-bank-change behavior and its performance implications.

## Space for later eight-part metadata

No eight-channel code or metadata is proposed for implementation in this phase. As a budget illustration only, adding at most 64 metadata bytes per scene later would bring the recommended scene stride to 265 bytes and the payload to `192 + 12 × 265 = 3,372`, still within one object. The project estimate becomes 13,048 bytes, with 4,224 main bytes free before that phase's DSP state. This is not a specification or feasibility claim for eight simultaneous voices. Larger metadata, mixer state or audio buffers need a separate plan and measured build. The bit codec leaves useful room; the byte codec's equivalent 3,876-byte record would already exceed the payload limit.

## Approval and verification gates before implementation

1. Approve the resident packed design and backup/rollback behavior. Implement no source changes from this research alone.
2. Establish binary-stable 149-parameter codec tests: every legal narrow value, all 65,536 patterns for each wide mask field, negative boundaries, cross-byte fields and malformed payloads. Compare encoded/decoded absolute values exactly.
3. Import real DRK1, 0.6 DRK2 and 0.7 DRK2 fixtures; edit all 48 parents, save/reboot and compare controls, pools, complete captures and variations. Confirm all original 32 rendered behaviors and hashes required by the regression suite remain stable.
4. Inject repeated power failures at every erase/program boundary during native saves and each migration path; recover one complete snapshot, never mixed banks. Preserve unknown pack/project/panel bytes and test the archived old-firmware restore path.
5. Exercise Journey tempo lookup and link COPY/SWAP/RESET/slot transfers across IDs 31/32 and 47/0, with no flash writes on live selection.
6. Compile and measure the actual device layout, pool reserve, peak stack, scene-change latency, audio bounds and render timing. Treat the figures above as a concrete design budget until that measurement exists.
