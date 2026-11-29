/* SPDX-License-Identifier: GPL-3.0-only */
/* Tests actual scene transaction and NOR driver, including repeated power loss. */
#include <assert.h>
#include <stdio.h>
#include <stddef.h>
#include <string.h>
#include "../../firmware/src/app/app.h"
static uint8_t nor[0x100000], checkpoint[0x100000];
static int fail_after = -1;
static unsigned saves;
static int operation(void) {
    if (fail_after == 0) return -9;
    if (fail_after > 0) fail_after--;
    return 0;
}
static int st_read(uint32_t off, void *dst, uint32_t n) { memcpy(dst, nor + off, n); return 0; }
static int st_erase(uint32_t off) { if (operation()) return -9; memset(nor + off, 0xff, 4096); return 0; }
static int st_prog(uint32_t off, const void *src, uint32_t n) {
    if (operation()) return -9;
    assert((off & 255u) + n <= 256u);
    for (uint32_t i=0; i<n; i++) nor[off+i] &= ((const uint8_t *)src)[i];
    return 0;
}
#include "../../firmware/src/storage.c"
void en_midi_out(uint32_t a, uint32_t b, uint32_t c) { (void)a; (void)b; (void)c; }
int plat_store_load(uint32_t obj, void *dst, uint32_t max) { return st_load(obj, dst, max); }
int plat_store_save(uint32_t obj, const void *src, uint32_t len) { saves++; return st_save(obj, src, len); }
int plat_store_current_copy(uint32_t obj) { st_hdr_t h; return st_current(obj, &h); }
int plat_store_load_copy(uint32_t obj, uint32_t copy, void *dst, uint32_t max) { return st_load_copy(obj, copy, dst, max); }
int plat_store_save_copy(uint32_t obj, uint32_t copy, const void *src, uint32_t len) { saves++; return st_save_copy(obj, copy, src, len); }
#include "../../firmware/src/app/project.c"
static void drain(void) { int32_t samples[128]; en_regrow(); en_render(samples, 64, 0); }
static void check_snapshot(int newer) {
    for (int i=0; i<NPIECES; i++) {
        assert(proj.slot[i].par[P_ROOT] == (i + newer)%12);
        assert(proj.seed[i] == (uint32_t)(newer ? 31-i : i));
        assert(proj.slot[i].screen == i%3);
        assert(proj.slot[i].pings[0] == i);
    }
}
static void edit_snapshot(void) {
    project_apply(); drain();
    for (int i=0; i<NPIECES; i++) {
        proj.slot[i].par[P_ROOT] = (int16_t)((i+1)%12);
        proj.seed[i] = (uint32_t)(31-i);
    }
    proj.par[P_ROOT] = proj.slot[proj.piece].par[P_ROOT];
}
int main(void) {
    en_init();
    memset(nor, 0xff, sizeof nor);
    assert(!plat_store_save(OBJ_PANEL, "CAL!", 4));
    assert(!plat_store_save(OBJ_PACK, "PACK", 4));
    saves = 0;
    assert(NPIECES == 32);
    assert(project_load() == -1);
    project_apply(); drain();
    for (int i=0; i<NPIECES; i++) {
        project_piece(i); project_apply(); drain();
        project_generate((uint32_t)i);
        proj.par[P_ROOT] = (int16_t)(i % 12); proj.screen = (uint8_t)(i % 3);
        memset(proj.slot[i].pings, i, EN_SEQ_N); en_seq(proj.slot[i].pings); drain();
    }
    assert(!saves);
    for (int i=0; i<NPIECES; i++) {
        project_piece(i); project_apply(); drain();
        assert(proj.par[P_ROOT] == i%12 && proj.screen == i%3);
        assert(proj.slot[i].pings_ok && proj.slot[i].pings[0] == i);
    }
    assert(project_save() == 0 && saves == 4);
    memset(&proj, 0, sizeof proj);
    assert(project_load() == 0);
    for (int i=0; i<NPIECES; i++) {
        assert(proj.seed[i] == (uint32_t)i);
        assert(proj.slot[i].par[P_ROOT] == i%12);
        assert(proj.slot[i].pings[0] == i);
    }
    assert(project_save() == 0);
    assert(project_load() == 0);
    check_snapshot(0);
    memcpy(checkpoint, nor, sizeof nor);
    unsigned boundaries = SCENE_BANKS * (2u + (sizeof disk + 255u)/256u);
    for (unsigned cut=0; cut<boundaries; cut++) {
        memcpy(nor, checkpoint, sizeof nor);
        assert(project_load() == 0); edit_snapshot();
        fail_after = (int)cut;
        assert(project_save() != 0);
        fail_after = -1;
        assert(project_load() == 0); check_snapshot(0);
        /* A second interruption after reboot must not erase the recovered copy. */
        edit_snapshot(); fail_after = (int)((cut + 19u) % boundaries);
        assert(project_save() != 0);
        fail_after = -1;
        assert(project_load() == 0); check_snapshot(0);
        edit_snapshot();
        assert(project_save() == 0 && project_load() == 0); check_snapshot(1);
    }
    /* Recover an older complete root when a newer bank suffers bit rot. */
    memcpy(nor, checkpoint, sizeof nor); assert(project_load() == 0);
    edit_snapshot(); assert(project_save() == 0);
    nor[st_sector(OBJ_SCENE2, committed_copy[2]) + ST_PAYLOAD_OFF + 20] ^= 1;
    assert(project_load() == 0); check_snapshot(0);
    /* Retry must use a fresh generation, avoiding an abandoned root matching mixed data. */
    edit_snapshot(); fail_after = 35;
    assert(project_save() != 0); fail_after = -1;
    assert(project_load() == 0); check_snapshot(0);
    edit_snapshot(); assert(project_save() == 0 && project_load() == 0); check_snapshot(1);
    char marker[4];
    assert(plat_store_load(OBJ_PANEL, marker, sizeof marker) == 4 && !memcmp(marker, "CAL!", 4));
    assert(plat_store_load(OBJ_PACK, marker, sizeof marker) == 4 && !memcmp(marker, "PACK", 4));
    memcpy(nor, checkpoint, sizeof nor);
    assert(project_load() == 0);
    project_piece(4); project_apply(); drain();
    proj.par[P_TUNE] = 17; proj.par[P_MIDI] = 1;
    for (int p=P_DACT; p<=P_DDRIFT; p++) proj.par[p] = 73;
    project_generate(19);
    assert(proj.seed[4] == 19 && !proj.slot[4].pings_ok);
    assert(proj.par[P_TUNE] == 17 && proj.par[P_MIDI] == 1);
    for (int p=P_DACT; p<=P_DDRIFT; p++) assert(proj.par[p] == 73);
    project_piece_reset(); assert(proj.seed[4] == 0);
    /* With no complete generation available, malformed metadata is refused. */
    memset(nor, 0xff, sizeof nor); assert(project_load() == -1);
    assert(project_save() == 0);
    assert(plat_store_load_copy(OBJ_SCENE1, 0, &disk, sizeof disk) == sizeof disk);
    disk.rsv[0] = 3;
    assert(!plat_store_save_copy(OBJ_SCENE1, 0, &disk, sizeof disk));
    assert(project_load() == -1);
    memset(nor, 0xff, sizeof nor); assert(project_load() == -1);
    disk_from_project(0, 0);
    disk.magic = PROJ_MAGIC; disk.format = PROJ_FORMAT;
    disk.piece = 3; disk.par[P_ROOT] = 4; disk.slot[3].par[P_ROOT] = 4;
    assert(!plat_store_save(OBJ_PROJ, &disk, sizeof disk - sizeof disk.seed));
    disk.piece = 7; disk.par[P_ROOT] = 9; disk.slot[7].par[P_ROOT] = 9;
    assert(!plat_store_save(OBJ_PROJ, &disk, sizeof disk - sizeof disk.seed));
    assert(project_load() == 0 && proj.piece == 7 && proj.par[P_ROOT] == 9);
    assert(plat_store_current_copy(OBJ_PROJ) == 1);
    nor[st_sector(OBJ_PROJ, 1) + ST_PAYLOAD_OFF + 20] ^= 1;
    assert(project_load() == 0 && proj.piece == 3 && proj.par[P_ROOT] == 4);
    nor[st_sector(OBJ_PROJ, 1) + ST_PAYLOAD_OFF + 20] ^= 1;
    assert(project_load() == 0 && proj.piece == 7 && proj.par[P_ROOT] == 9);
    fail_after = 17;
    assert(project_save() != 0); fail_after = -1;
    assert(project_load() == 0 && proj.piece == 7 && proj.par[P_ROOT] == 9);
    assert(project_save() == 0 && project_load() == 0);
    printf("32 scene retention, save/reload, %u repeated NOR power-cut boundaries, metadata validation and legacy migration passed (%zu RAM, %zu staging bytes)\n", boundaries, sizeof proj, sizeof disk);
    return 0;
}
