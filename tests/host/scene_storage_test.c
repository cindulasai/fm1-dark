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
/* Original 0.6 layouts are deliberately independent of current parameter count. */
typedef struct {
    int16_t par[137]; uint16_t pool;
    uint8_t pings[EN_SEQ_N], pings_ok, screen;
} fixture_slot_t;
typedef struct {
    uint32_t magic, format; int16_t par[137]; uint16_t pool;
    uint8_t leds, piece, screen, evbars;
    fixture_slot_t slot[8]; uint8_t light, bank, rsv[14]; uint32_t seed[8];
} fixture_disk_t;
static fixture_disk_t fixture;
_Static_assert(sizeof(fixture_disk_t) == 3216, "0.6 fixture size is fixed");
static void old_from_project(unsigned index, uint32_t gen)
{
    memset(&fixture, 0, sizeof fixture);
    fixture.magic = SCENE_DISK_MAGIC; fixture.format = 1;
    memcpy(fixture.par, proj.par, sizeof fixture.par);
    fixture.pool = proj.pool; fixture.piece = proj.piece;
    fixture.leds = proj.leds; fixture.screen = proj.screen;
    fixture.evbars = proj.evbars; fixture.light = proj.light;
    for (unsigned i=0; i<8; i++) {
        const slot_t *slot = &proj.slot[index*8+i];
        memcpy(fixture.slot[i].par, slot->par, sizeof fixture.slot[i].par);
        fixture.slot[i].pool = slot->pool;
        memcpy(fixture.slot[i].pings, slot->pings, EN_SEQ_N);
        fixture.slot[i].pings_ok = slot->pings_ok; fixture.slot[i].screen = slot->screen;
        fixture.seed[i] = proj.seed[index*8+i];
    }
    fixture.rsv[0] = (uint8_t)index; fixture.rsv[1] = 4;
    fixture.rsv[2] = 32; fixture.rsv[3] = 8;
    memcpy(fixture.rsv+4, &gen, sizeof gen);
}
static void drain(void) { int32_t samples[128]; en_regrow(); en_render(samples, 64, 0); }
static int expressive_defaults;
static int expressive_value(int scene, int p) {
    const en_param_t *info = en_param_info(p);
    return info->lo + (scene + p) % (info->hi - info->lo + 1);
}
static void check_snapshot(int newer) {
    for (int i=0; i<NPIECES; i++) {
        assert(proj.slot[i].par[P_ROOT] == (i + newer)%12);
        assert(proj.seed[i] == (uint32_t)(newer ? 31-i : i));
        assert(proj.slot[i].screen == i%3);
        assert(proj.slot[i].pings[0] == i);
        for (int p=137; p<P_NPARAMS; p++)
            assert(proj.slot[i].par[p] == (expressive_defaults ? en_param_info(p)->def : expressive_value(i, p)));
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
        for (int p=137; p<P_NPARAMS; p++) proj.par[p] = (int16_t)expressive_value(i, p);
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
    unsigned boundaries = SCENE_BANKS * (2u + (sizeof stage.disk + 255u)/256u);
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
    /* Import all 32 original 0.6 slots and seed identities. */
    memset(nor, 0xff, sizeof nor);
    for (unsigned i=0; i<4; i++) {
        old_from_project(i, 41);
        assert(!plat_store_save_copy(scene_object[i], 0, &fixture, sizeof fixture));
    }
    expressive_defaults = 1;
    assert(project_load() == 0); check_snapshot(0);
    static const int16_t appended_defaults[12] = {0,50,100,0,25,0,0,0,0,1,1,65};
    assert(P_NPARAMS == 149);
    for (unsigned bank_index=0; bank_index<4; bank_index++) {
        assert(plat_store_load_copy(scene_object[bank_index], 0, &fixture, sizeof fixture) == sizeof fixture);
        assert(!memcmp(proj.par, fixture.par, sizeof fixture.par));
        for (unsigned i=0; i<8; i++) {
            const slot_t *slot = &proj.slot[bank_index*8+i];
            assert(!memcmp(slot->par, fixture.slot[i].par, sizeof fixture.slot[i].par));
            assert(slot->pool == fixture.slot[i].pool);
            assert(!memcmp(slot->pings, fixture.slot[i].pings, EN_SEQ_N));
        }
    }
    for (int p=137; p<P_NPARAMS; p++) {
        assert(en_param_info(p)->def == appended_defaults[p-137]);
        assert(proj.par[p] == en_param_info(p)->def);
        for (int i=0; i<32; i++) assert(proj.slot[i].par[p] == en_param_info(p)->def);
    }
    memcpy(checkpoint, nor, sizeof nor);
    for (unsigned cut=0; cut<boundaries; cut++) {
        memcpy(nor, checkpoint, sizeof nor);
        assert(project_load() == 0); project_apply(); drain();
        fail_after = (int)cut; assert(project_save() != 0); fail_after = -1;
        assert(project_load() == 0); check_snapshot(0);
        assert(project_save() == 0 && project_load() == 0); check_snapshot(0);
    }
    project_piece(4); project_apply(); drain();
    proj.par[P_TUNE] = 17; proj.par[P_MIDI] = 1;
    for (int p=P_DACT; p<=P_DDRIFT; p++) proj.par[p] = 73;
    proj.par[P_LOCT] = en_param_info(P_LOCT)->hi;
    for (int p=137; p<P_NPARAMS; p++) proj.par[p] = (int16_t)expressive_value(5, p);
    project_generate(19);
    assert(proj.par[P_LOCT] == en_param_info(P_LOCT)->hi);
    for (int p=137; p<P_NPARAMS; p++) assert(proj.par[p] == expressive_value(5, p));
    assert(proj.seed[4] == 19 && !proj.slot[4].pings_ok);
    assert(proj.par[P_TUNE] == 17 && proj.par[P_MIDI] == 1);
    for (int p=P_DACT; p<=P_DDRIFT; p++) assert(proj.par[p] == 73);
    project_piece_reset(); assert(proj.seed[4] == 0);
    for (int p=137; p<P_NPARAMS; p++) assert(proj.par[p] == en_param_info(p)->def);
    /* With no complete generation available, malformed metadata is refused. */
    memset(nor, 0xff, sizeof nor); assert(project_load() == -1);
    assert(project_save() == 0);
    assert(plat_store_load_copy(OBJ_SCENE1, 0, &stage.disk, sizeof stage.disk) == sizeof stage.disk);
    stage.disk.rsv[0] = 3;
    assert(!plat_store_save_copy(OBJ_SCENE1, 0, &stage.disk, sizeof stage.disk));
    assert(project_load() == -1);
    memset(nor, 0xff, sizeof nor); assert(project_load() == -1);
    old_from_project(0, 0);
    fixture.magic = PROJ_MAGIC; fixture.format = PROJ_FORMAT;
    fixture.piece = 3; fixture.par[P_ROOT] = 4; fixture.slot[3].par[P_ROOT] = 4;
    assert(!plat_store_save(OBJ_PROJ, &fixture, sizeof fixture - sizeof fixture.seed));
    fixture.piece = 7; fixture.par[P_ROOT] = 9; fixture.slot[7].par[P_ROOT] = 9;
    assert(!plat_store_save(OBJ_PROJ, &fixture, sizeof fixture - sizeof fixture.seed));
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
    uint8_t pack[PK_HEAD + PK_NPIECES * (PK_PNAME + 4)] = {0};
    memcpy(pack, "APK1", 4); pack[4] = PK_FORMAT; pack[5] = EN_LEVEL; pack[6] = PK_NPIECES;
    pack[8] = (uint8_t)sizeof pack; pack[9] = (uint8_t)(sizeof pack >> 8);
    pack[10] = 7; memcpy(pack+12, "Scratch Pack", 13);
    for (int i=0; i<PK_NPIECES; i++) pack[PK_HEAD+i*(PK_PNAME+4)] = (uint8_t)('A'+i);
    assert(!pk_check(pack, sizeof pack));
    memcpy(stage.pack, pack, sizeof pack);
    assert(!pack_install(stage.pack, sizeof pack));
    assert(!strcmp(pack_title(), "Scratch Pack"));
    assert(project_save() == 0); /* overwrites the same staging bytes */
    assert(!strcmp(pack_title(), "Scratch Pack"));
    int pack_len;
    const uint8_t *roundtrip = pack_bytes(&pack_len);
    assert(pack_len == sizeof pack && !memcmp(roundtrip, pack, sizeof pack));
    assert(project_load() == 0 && !strcmp(pack_title(), "Scratch Pack"));
    roundtrip = pack_bytes(&pack_len);
    assert(pack_len == sizeof pack && !memcmp(roundtrip, pack, sizeof pack));
    assert(!pack_install(0, 0) && !pack_have() && !pack_title()[0]);
    printf("32 scene retention, save/reload, %u repeated NOR power-cut boundaries, metadata validation, 137-parameter DRK2 migration power cuts and DRK1 migration passed (%zu RAM, %zu staging bytes)\n", boundaries, sizeof proj, sizeof stage.disk);
    return 0;
}
