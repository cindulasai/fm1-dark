# Scene storage

The project holds 32 independent scene slots in RAM. Each slot keeps its edited parameters, scale pool, display view, captured sequence and variation number (0–31). Variation 0 is the curated parent. Selecting scenes does not read or write flash. SAVE captures the current sequence and persists all 32 slots. Selecting a variation replaces that parent’s current edited slot; it does not allocate 32 additional editable memories per parent.

`project_generate(variant)` preserves Tune, MIDI output, Activity, Grit, Distance, Drift and the current display view. It calls the deterministic engine recipe generator, stores the variation number and clears sequence capture so the new motif can grow. `project_apply()` restores the matching seeded voice patches. Reset clears the variation to 0.

Only one full project is allocated. A fixed eight-slot record in `.pool` stages storage operations, avoiding two additional full project copies. The record is 3216 bytes with the current 137-parameter engine, within the 3840-byte object payload limit. The full project is 11952 bytes. A compile-time assertion checks the record size and the four-by-eight scene count.

| Record | Object | A/B sector addresses |
| --- | --- | --- |
| Scenes 0–7 | `OBJ_PROJ` / `OBJ_SCENE0` | `0xFC000`, `0xFD000` |
| Scenes 8–15 | `OBJ_SCENE1` | `0x9B000`, `0x9C000` |
| Scenes 16–23 | `OBJ_SCENE2` | `0x9D000`, `0x9E000` |
| Scenes 24–31 | `OBJ_SCENE3` | `0xDE000`, `0xDF000` |

These addresses avoid the pack object (`0x97000`–`0x98FFF`), old pack project (`0x99000`–`0x9AFFF`), sample slots (`0xA0000`–`0xDBFFF`), panel calibration (`0xDC000`–`0xDDFFF`) and OTA staging (`0xE0000` onward). Unknown object IDs are rejected before reading or writing flash.

Each new record has DRK2 magic, format 1, an explicit record index, bank count 4, total scene count 32, local slot count 8, and a shared nonzero save generation. Every slot’s pool, parameters, view, capture flag and variation index are checked. Parameter values retain the existing range-clamping migration behavior. Both CRC-valid A/B copies are examined. The newest record-0 generation with a matching valid copy of every bank is restored. All records are validated before exposing saved scenes. Missing or malformed records with no complete generation available restore factory defaults and report load failure.

Records 1–3 are saved before record 0, which acts as the transaction commit. The project records which physical A/B copy belongs to the committed snapshot and writes only the opposite copy of every bank. After a failed SAVE, retries continue to overwrite uncommitted copies. The committed copies remain intact across repeated failures and reboots. Storage exposes bounded explicit-copy load/save APIs for this coordination while keeping its existing CRC, header-last commit and verified writes. A newer damaged generation can fall back to the previous complete snapshot; subsequent saves skip its abandoned generation number to prevent a stale commit matching mixed retries. If power is lost during SAVE, boot recovers the previous complete snapshot or the fully committed new snapshot. No additional full-project buffer is allocated.

An original DRK1 format-3, eight-scene project is imported when no complete DRK2 generation is available. The newest CRC-valid legacy A/B copy is selected by storage sequence, with fallback when the newer copy is corrupt. Its physical copy is preserved during migration, including retries after interrupted first saves. Its first eight edited slots, live controls and global settings are preserved; the remaining 24 scenes use factory defaults with variation 0. The first successful new SAVE commits a DRK2 record 0 in the opposite copy. Other upstream project identities and incompatible formats are rejected. Installed pack bytes remain accessible through the existing link APIs; the live scene bank is always the factory bank.

The legacy USB link keeps its wire area IDs: slots 1–8, saved-project area 9 and pack area 10. Whole-project and raw-flash OPEN/BEGIN requests return `LK_REFUSED`, and HELLO advertises project transfer size 0. The expanded RAM project cannot fit the legacy transfer buffer or single-object backup format. Slot transfers remain bounded and imports use variation 0 because their legacy bytes contain no variation identity. Live selection, COPY, SWAP and RESET commands accept all 32 scenes; COPY/SWAP carry the variation identity. Native SAVE/reboot preserves all 32 scenes. A versioned full-project export protocol would be needed to restore full backups through the legacy editor.

Focused verification:

```sh
cc -std=c11 -O2 -Wall -Wextra -Werror -DEN_HOST -Ifirmware/src/dsp tests/host/scene_storage_test.c firmware/src/dsp/amb.c -lm -o /tmp/scene_storage_test
/tmp/scene_storage_test
cc -std=c11 -O2 -Wall -Wextra -Werror tests/storage_test.c -o /tmp/storage_test
/tmp/storage_test
```

The focused link test includes the host app to check actual protocol handlers:

```sh
cc -D_GNU_SOURCE -O2 -ffp-contract=off -std=c99 -Wall -Wextra -Werror -Wno-unused-function -Wno-unused-parameter -DEN_HOST -Ifirmware/src -Ifirmware/src/dsp -Ibuild/gen tests/host/scene_link_test.c firmware/src/dsp/amb.c -lm -o /tmp/scene_link_test
/tmp/scene_link_test
```
