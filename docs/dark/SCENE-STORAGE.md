# Scene storage

SAVE stores the edits, scale, captured pattern, display view and chosen Algorithm variation of all 74 scenes. Changing scenes keeps their working state in memory. Each scene has one editable slot. Its 32 Algorithm positions generate different voicings of that scene.

| Scene numbers | Flash object | A/B sector addresses |
| --- | --- | --- |
| 1–18 | `OBJ_SCENE0` | `0xFC000`, `0xFD000` |
| 19–37 | `OBJ_SCENE1` | `0x9B000`, `0x9C000` |
| 38–56 | `OBJ_SCENE2` | `0x9D000`, `0x9E000` |
| 57–74 | `OBJ_SCENE3` | `0xDE000`, `0xDF000` |

The release uses the established sectors. Pack storage, sample slots, panel calibration and the OTA area keep their existing addresses. Formats 3 and 4 and the original 8- and 32-scene saves are read through their original layouts. Older saved articulations import into Scene glide mode. The six unused capture bytes are cleared when saving to format 5. The 76 bytes used by the scheduler are preserved byte for byte.

Format 5 stores the live project settings in the first record and uses a 200-byte slot across all four records. The largest record is 3,832 bytes, within the 3,840-byte object limit. Flash transfers use one page of scratch memory for CRC verification and programming. The project staging buffer is shared with pack transfers.

The firmware writes the other banks before bank 0, the commit record. It writes the copy opposite the last complete snapshot. Boot checks both copies and restores the newest complete generation across all banks. An interrupted SAVE can fall back to the previous complete generation.

The USB editor can select, copy, swap and reset all scenes. The original eight slot transfer addresses also support import and export. Whole-project export through the legacy editor is unavailable. Keep a separate backup before changing firmware.
