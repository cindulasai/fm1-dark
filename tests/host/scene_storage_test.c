/* SPDX-License-Identifier: GPL-3.0-only */
/* Tests actual scene transaction and NOR driver, including repeated power loss. */
#include <assert.h>
#include <stdio.h>
#include <stddef.h>
#include <string.h>
#include "../../firmware/src/app/app.h"
static uint8_t nor[0x100000], checkpoint[0x100000];
static int fail_after = -1;
static unsigned saves, operations;
static uint32_t read_fault_offset;
static unsigned read_fault_skip, read_fault_count;
static int operation(void) {
    operations++;
    if (fail_after == 0) return -9;
    if (fail_after > 0) fail_after--;
    return 0;
}
static int st_read(uint32_t off, void *dst, uint32_t n)
{
    if (off == read_fault_offset && read_fault_count) {
        if (read_fault_skip) read_fault_skip--;
        else { read_fault_count--; return -9; }
    }
    memcpy(dst, nor + off, n);
    return 0;
}
static int st_erase(uint32_t off) { if (operation()) return -9; memset(nor + off, 0xff, 4096); return 0; }
static int st_prog(uint32_t off, const void *src, uint32_t n) {
    if (operation()) return -9;
    assert((off & 255u) + n <= 256u);
    for (uint32_t i=0; i<n; i++) nor[off+i] &= ((const uint8_t *)src)[i];
    return 0;
}
#include "../../firmware/src/storage.c"
static uint32_t transport_events;
void en_midi_out(uint32_t a, uint32_t b, uint32_t c)
{
    (void)b;
    (void)c;
    if (a == 0xfau || a == 0xfcu) transport_events = (transport_events << 8) | a;
}
int plat_store_load(uint32_t obj, void *dst, uint32_t max) { return st_load(obj, dst, max); }
int plat_store_save(uint32_t obj, const void *src, uint32_t len) { saves++; return st_save(obj, src, len); }
int plat_store_load_copy(uint32_t obj, uint32_t copy, void *dst, uint32_t max, uint32_t *seq) { return st_load_copy(obj, copy, dst, max, seq); }
int plat_store_save_copy(uint32_t obj, uint32_t copy, const void *src, uint32_t len) { saves++; return st_save_copy(obj, copy, src, len); }
#include "../../firmware/src/app/project.c"
/* Fixture offsets and formats come from the released payloads. */
#define DRK1 0
#define V1 1
#define V2 2
#define NATIVE 3
#define NATIVE_V1 4
#define NATIVE_56 5
static const uint32_t objects[] = {OBJ_PROJ, OBJ_SCENE1, OBJ_SCENE2, OBJ_SCENE3};
static const int16_t appended_defaults[12] = {0,50,100,0,25,0,0,0,0,1,1,65};

static void fixture_word(uint8_t *p, uint32_t v, unsigned bytes)
{
    for (unsigned i = 0; i < bytes; i++) p[i] = (uint8_t)(v >> (8u * i));
}
static uint32_t fixture_generation(const uint8_t *p)
{
    return (uint32_t)p[8] | (uint32_t)p[9] << 8 | (uint32_t)p[10] << 16 | (uint32_t)p[11] << 24;
}
static int scene_total(int origin) { return origin == DRK1 ? 8 : origin >= NATIVE ? NPIECES : 32; }
static uint32_t variant_at(int origin, int scene, int revision)
{
    return origin == DRK1 ? 0u : (uint32_t)((scene * 7 + revision * 13) % 32);
}
static void expected_slot(slot_t *s, int origin, int scene, int revision)
{
    const int count = scene_total(origin);
    for (int p = 0; p < P_NPARAMS; p++) {
        const en_param_t *m = en_param_info(p);
        const unsigned span = (unsigned)(m->hi - m->lo + 1);
        const int i = p == P_TUNE || p == P_MIDI ? 0 : scene;
        const unsigned value = (unsigned)(i * 131 + p * 59 + revision * 29 + 137) * 1009u;
        s->par[p] = (int16_t)(m->lo + (int)(value % span));
        if (p >= P_DGLIDE_MODE && origin != NATIVE && origin != NATIVE_56)
            s->par[p] = p == P_DGLIDE_MODE ? EN_GLIDE_SCENE : m->def;
        else if (p >= 137 && origin < V2)
            s->par[p] = appended_defaults[p - 137];
    }
    s->pool = (uint16_t)(1u | 1u << (1 + scene % 5) | 1u << (6 + scene % 6));
    s->screen = (uint8_t)((scene + revision) % 3);
    s->pings_ok = (uint8_t)(origin >= NATIVE || (scene == count - 1 ? revision : (scene & 1)));
    for (int i = 0; i < 32; i++) s->pings[i] = (uint8_t)((i + scene + revision) % 7);
    for (int i = 32; i < 44; i++) s->pings[i] = (uint8_t)(scene * 13 + i * 17);
    for (int i = 44; i < 76; i++) s->pings[i] = (uint8_t)((i - 44 + scene) % 16);
    for (int i = 76; i < 82; i++) s->pings[i] = origin >= NATIVE ? 0 : (uint8_t)(i + scene);
}
static void check_slot(int i, int origin, int revision)
{
    slot_t got, want;
    expected_slot(&want, origin, i, revision);
    assert(!project_slot_get(i, &got));
    assert(!memcmp(got.par, want.par, sizeof got.par));
    assert(got.pool == want.pool && got.screen == want.screen && got.pings_ok == want.pings_ok);
    assert(!memcmp(got.pings, want.pings, SCENE_CAPTURE_USED));
    assert(project_variant_get(i) == variant_at(origin, i, revision));
}
static void check_snapshot(int origin, int revision)
{
    const int count = scene_total(origin);
    slot_t want;
    expected_slot(&want, origin, count - 1, revision);
    assert(proj.piece == count - 1 && proj.screen == want.screen && proj.pool == want.pool);
    assert(proj.leds == (revision ? 2 : 0) && proj.evbars == 4 && proj.light == 2 && proj.bank == 0);
    assert(!memcmp(proj.par, want.par, sizeof proj.par));
    for (int i = 0; i < count; i++) check_slot(i, origin, revision);
    for (int i = count; i < NPIECES; i++) {
        slot_t got;
        int16_t par[P_NPARAMS];
        uint16_t pool;
        en_piece(i, par, &pool);
        assert(!project_slot_get(i, &got));
        assert(!memcmp(got.par, par, sizeof got.par) && got.pool == pool && !got.pings_ok && !got.screen);
        assert(project_variant_get(i) == 0);
    }
}

static void fixture_insert(int origin, unsigned index, unsigned copy, uint32_t gen, int revision)
{
    uint8_t raw[3432] = {0};
    const unsigned params = origin == V2 ? 149u : 137u;
    const unsigned pool = origin == V2 ? 306u : 282u;
    const unsigned first_slot = origin == V2 ? 312u : 288u;
    const unsigned stride = origin == V2 ? 384u : 360u;
    const unsigned trailer = origin == V2 ? 3384u : 3168u;
    const unsigned bytes = origin == V2 ? 3432u : origin == V1 ? 3216u : 3184u;
    const int active = scene_total(origin) - 1;
    slot_t s;
    memcpy(raw, origin == DRK1 ? "DRK1" : "DRK2", 4);
    fixture_word(raw + 4, origin == DRK1 ? 3u : (unsigned)origin, 4);
    expected_slot(&s, origin, active, revision);
    for (unsigned p = 0; p < params; p++) fixture_word(raw + 8 + p * 2, (uint16_t)s.par[p], 2);
    fixture_word(raw + pool, s.pool, 2);
    raw[pool + 2] = revision ? 2 : 0;
    raw[pool + 3] = (uint8_t)active;
    raw[pool + 4] = s.screen;
    raw[pool + 5] = 4;
    raw[trailer] = 2;
    if (origin != DRK1) {
        raw[trailer + 2] = (uint8_t)index;
        raw[trailer + 3] = 4;
        raw[trailer + 4] = 32;
        raw[trailer + 5] = 8;
        fixture_word(raw + trailer + 6, gen, 4);
    }
    for (unsigned i = 0; i < 8; i++) {
        const int scene = (int)(index * 8 + i);
        uint8_t *slot = raw + first_slot + i * stride;
        expected_slot(&s, origin, scene, revision);
        for (unsigned p = 0; p < params; p++) fixture_word(slot + p * 2, (uint16_t)s.par[p], 2);
        slot += 2 * params;
        fixture_word(slot, s.pool, 2);
        memcpy(slot + 2, s.pings, 82);
        slot[84] = s.pings_ok;
        slot[85] = s.screen;
        if (origin != DRK1) fixture_word(raw + trailer + 16 + i * 4, variant_at(origin, scene, revision), 4);
    }
    assert(!plat_store_save_copy(objects[index], copy, raw, bytes));
}
static int load(void)
{
    const unsigned old_saves = saves, old_ops = operations;
    const int rc = project_load();
    assert(saves == old_saves && operations == old_ops);
    return rc;
}
static void drain(void)
{
    int32_t samples[128];
    en_regrow();
    en_render(samples, 64, 0);
}
static void apply(void)
{
    int32_t samples[128];
    project_activate(EN_SCENE_GROW, -1);
    en_render(samples, 64, 0);
}
static void seed_v2(int revision)
{
    memset(nor, 0xff, sizeof nor);
    for (unsigned i = 0; i < 4; i++) fixture_insert(V2, i, i & 1u, 41, revision);
}

static void check_stopped_capture(int flag)
{
    seed_v2(flag);
    assert(!load());
    check_snapshot(V2, flag);
    apply();
    assert(!en_playing);
    assert(!project_save() && !load());
    check_snapshot(V2, flag);
}

enum { CAPTURE_EDITED, CAPTURE_PLAYING, CAPTURE_PLAYED };
static void check_changed_capture(int action)
{
    seed_v2(0);
    assert(!load());
    apply();
    slot_t prior, got;
    assert(!project_slot_get(proj.piece, &prior) && !prior.pings_ok);
    int32_t samples[128];
    if (action == CAPTURE_EDITED) {
        const seq_t written = {.deg = {6, 5, 4, 3}, .gate = 0x1111, .acc = 0x101, .oct = 0x10, .len = 4, .base_len = 4};
        en_seq_set(0, &written);
    } else {
        en_play(1);
        en_render(samples, 64, 0);
        assert(en_playing);
        if (action == CAPTURE_PLAYED) en_play(0);
    }
    en_render(samples, 64, 0);
    assert(en_playing == (action == CAPTURE_PLAYING));
    uint8_t played[EN_SEQ_N];
    en_seq_get(played);
    assert(memcmp(played, prior.pings, 76));
    if (action == CAPTURE_EDITED) assert(played[0] == 6 && played[1] == 5 && played[32] == 0x11);
    assert(!project_save() && !load());
    assert(!project_slot_get(proj.piece, &got) && got.pings_ok);
    assert(!memcmp(got.pings, played, 76));
    assert(!memcmp(got.pings + SCENE_CAPTURE_USED, (uint8_t[6]){0}, 6));
    en_play(0);
    en_render(samples, 64, 0);
}

static void check_stopped_scene_selection(void)
{
    memset(nor, 0xff, sizeof nor);
    assert(load() == -1);
    apply();
    project_generate(3);
    apply();
    assert(!en_playing);
    uint8_t before[EN_SEQ_N], after[EN_SEQ_N];
    en_seq_get(before);
    project_piece(1);
    apply();
    project_piece(0);
    apply();
    en_seq_get(after);
    assert(!memcmp(before, after, sizeof before));
}

static void check_stopped_restart(void)
{
    seed_v2(0);
    assert(!load());
    apply();
    uint8_t before[EN_SEQ_N], restarted[EN_SEQ_N];
    en_seq_get(before);
    drain();
    en_seq_get(restarted);
    assert(!en_playing && memcmp(before, restarted, 76));
    assert(!project_save() && !load());
    slot_t got;
    assert(!project_slot_get(proj.piece, &got) && got.pings_ok);
    assert(!memcmp(got.pings, restarted, 76));
    assert(!memcmp(got.pings + SCENE_CAPTURE_USED, (uint8_t[6]){0}, 6));
}

static void check_batched_scene_selection(int count)
{
    seed_v2(0);
    assert(!load());
    apply();
    slot_t want;
    assert(!project_slot_get(count - 1, &want) && want.pings_ok);
    const seq_t early = {.deg = {5, 3}, .gate = 0x2222, .len = 4, .base_len = 4};
    const seq_t late = {.deg = {4, 6}, .gate = 0x3333, .len = 4, .base_len = 4};
    transport_events = 0;
    proj.par[P_MIDI] = 1;
    for (int i = 0; i < count; i++) {
        project_piece(i);
        project_apply();
        if (i == 5) {
            en_play(1);
            en_seq_set(1, &early);
        }
    }
    /* Leaving a queued scene cannot capture from the engine's previous scene. */
    slot_t pending, pending_want;
    expected_slot(&pending_want, V2, 1, 0);
    assert(!project_slot_get(1, &pending) && pending.pings_ok == pending_want.pings_ok);
    assert(!memcmp(pending.pings, pending_want.pings, sizeof pending.pings));
    if (count > 6) {
        en_play(0);
        en_seq_set(0, &late);
    }
    int32_t samples[128];
    en_render(samples, 64, 0);
    uint8_t restored[EN_SEQ_N], edited[EN_SEQ_N];
    en_seq_get(restored);
    if (count > 6) {
        assert(!en_playing && transport_events == 0xfafcu);
        assert(!memcmp(restored + 16, want.pings + 16, 16));
        assert(restored[0] == 4 && restored[1] == 6 && restored[32] == 0x33);
    } else {
        assert(!memcmp(restored, want.pings, 76));
    }
    en_play(1);
    en_render(samples, 64, 0);
    en_play(0);
    const seq_t written = {.deg = {6, 4, 5}, .gate = 0x1111, .len = 4, .base_len = 4};
    en_seq_set(0, &written);
    en_render(samples, 64, 0);
    assert(!en_playing);
    en_seq_get(edited);
    assert(edited[0] == 6 && edited[1] == 4);
    assert(!project_save() && !load());
    slot_t got;
    assert(!project_slot_get(proj.piece, &got) && got.pings_ok);
    assert(!memcmp(got.pings, edited, 76));
    assert(!memcmp(got.pings + SCENE_CAPTURE_USED, (uint8_t[6]){0}, 6));
}

static void check_transient_read(unsigned header, unsigned skip)
{
    seed_v2(0);
    memcpy(checkpoint, nor, sizeof nor);
    read_fault_offset = st_sector(OBJ_SCENE2, 0) + (header ? 0u : ST_PAYLOAD_OFF);
    read_fault_skip = skip;
    read_fault_count = 1;
    const int loaded = load();
    assert(!read_fault_count);
    apply();
    const unsigned before = operations;
    fail_after = 16;
    assert(project_save() != 0);
    fail_after = -1;
    assert(!load());
    assert(!loaded);
    assert(operations == before + 17);
    check_snapshot(V2, 0);
    for (unsigned i = 0; i < 4; i++) {
        const uint32_t off = st_sector(objects[i], i & 1u);
        assert(!memcmp(nor + off, checkpoint + off, ST_SECTOR));
    }
    apply();
    assert(!project_save() && !load());
    check_snapshot(V2, 0);
}

static void check_unresolved_read(int fallback)
{
    seed_v2(0);
    if (fallback)
        for (unsigned i = 0; i < 4; i++) fixture_insert(V2, i, 1u - (i & 1u), 40, 1);
    memcpy(checkpoint, nor, sizeof nor);
    read_fault_offset = st_sector(OBJ_SCENE2, 0) + (fallback ? ST_PAYLOAD_OFF : 0u);
    read_fault_skip = (unsigned)fallback;
    read_fault_count = 2;
    assert(load() == (fallback ? 0 : -1));
    assert(!read_fault_count);
    if (fallback) check_snapshot(V2, 1);
    apply();
    const unsigned before = operations;
    assert(project_save() != 0 && operations == before);
    assert(!memcmp(nor, checkpoint, sizeof nor));
    assert(!load());
    check_snapshot(V2, 0);
    apply();
    assert(!project_save() && !load());
    check_snapshot(V2, 0);
}

static void edit_native(int revision)
{
    for (int i = 0; i < NPIECES; i++) {
        project_piece(i);
        apply();
        slot_t s;
        expected_slot(&s, NATIVE, i, revision);
        memcpy(proj.par, s.par, sizeof proj.par);
        proj.pool = s.pool;
        proj.screen = s.screen;
        assert(!project_variant_set(i, variant_at(NATIVE, i, revision)));
        en_seq(s.pings);
        drain();
    }
    proj.leds = revision ? 2 : 0;
    proj.evbars = 4;
    proj.light = 2;
}
static void verify_native_records(uint32_t gen)
{
    static const unsigned first[] = {0,18,37,56};
    static const unsigned count[] = {18,19,19,18};
    uint8_t raw[3840];
    for (unsigned i = 0; i < 4; i++) {
        const unsigned head = i ? 32 : 192;
        assert(plat_store_load(objects[i], raw, sizeof raw) == (int)(head + 200 * count[i]));
        assert(!memcmp(raw, "DRK2\5\0\0\0", 8) && fixture_generation(raw) == gen);
        assert(raw[12] == SCENE_PARAM_SCHEMA && raw[13] == i && raw[14] == 4 && raw[15] == first[i]);
        assert(raw[16] == count[i] && raw[17] == NPIECES);
        if (!i) assert(raw[18] == proj.piece);
        for (unsigned j = i ? DISK_ACTIVE : DISK_PAR + SCENE_PARAM_BYTES; j < head; j++) assert(!raw[j]);
    }
}

static void migrate_packed_save(unsigned format, unsigned schema)
{
    const unsigned slots = format == 3 ? 12 : 14;
    const unsigned total = slots * 4;
    const unsigned params = schema == 1 ? 114 : 121;
    const unsigned stride = params + 87;
    const int origin = schema == 1 ? NATIVE_V1 : NATIVE_56;
    memset(nor, 0xff, sizeof nor);
    assert(load() == -1);
    apply();
    edit_native(0);
    project_piece((int)total - 1);
    for (unsigned index = 0; index < 4; index++) {
        assert(disk_from_project(0, 17) > 0);
        uint8_t *raw = stage.disk;
        write32(raw + 4, format);
        raw[DISK_SCHEMA] = (uint8_t)schema;
        raw[DISK_INDEX] = (uint8_t)index;
        raw[DISK_FIRST] = (uint8_t)(index * slots);
        raw[DISK_COUNT] = (uint8_t)slots;
        raw[DISK_TOTAL] = (uint8_t)total;
        assert(!scene_params_encode_version(raw + DISK_PAR, proj.par, schema));
        memset(raw + DISK_PAR + params, 0, SCENE_HEAD_BYTES - DISK_PAR - params);
        for (unsigned i = 0; i < slots; i++) {
            slot_t slot;
            const unsigned source = index * slots + i;
            uint8_t *target = raw + SCENE_HEAD_BYTES + i * stride;
            assert(!project_slot_get(source, &slot));
            assert(!scene_params_encode_version(target, slot.par, schema));
            memcpy(target + params, proj.slots[source] + SLOT_POOL, PROJECT_SLOT_BYTES - SLOT_POOL);
        }
        assert(!plat_store_save_copy(objects[index], index & 1u, raw, SCENE_HEAD_BYTES + slots * stride));
    }
    assert(!load() && proj.piece == total - 1);
    for (unsigned i = 0; i < total; i++) check_slot((int)i, origin, 0);
    for (unsigned i = total; i < NPIECES; i++) assert(project_variant_get((int)i) == 0);
    apply();
    project_piece(NPIECES - 1);
    apply();
    assert(!project_variant_set(NPIECES - 1, 31));
    assert(!project_save());
    assert(!load() && proj.piece == NPIECES - 1 && project_variant_get(NPIECES - 1) == 31);
    /* 0.15: ALGORITHM 33-64 (variants 32-63) survive a save in the compact record. */
    const uint32_t keep_last = project_variant_get(NPIECES - 2), keep_three = project_variant_get(3);
    assert(!project_variant_set(NPIECES - 2, 63) && !project_variant_set(3, 32));
    assert(!project_save());
    assert(!load() && project_variant_get(NPIECES - 2) == 63 && project_variant_get(3) == 32);
    assert(!project_variant_set(NPIECES - 2, keep_last) && !project_variant_set(3, keep_three));
    assert(!project_save() && !load());
    for (unsigned i = 0; i < total; i++) check_slot((int)i, origin, 0);
}

static void protect_unrelated(void)
{
    assert(!plat_store_save(OBJ_PANEL, "CAL!", 4));
    assert(!plat_store_save(OBJ_PACK, "PACK", 4));
    assert(!plat_store_save(OBJ_PROJ_B, "OLDP", 4));
    for (unsigned i = 0xa0000; i < 0xdc000; i++) nor[i] = (uint8_t)(i ^ (i >> 11));
}
static void check_unrelated(void)
{
    assert(!memcmp(nor + 0x97000, checkpoint + 0x97000, 4u * 4096u));
    assert(!memcmp(nor + 0xa0000, checkpoint + 0xa0000, 62u * 4096u));
}
static void interruption_test(int origin, unsigned boundaries)
{
    memcpy(checkpoint, nor, sizeof nor);
    for (unsigned cut = 0; cut < boundaries; cut++) {
        memcpy(nor, checkpoint, sizeof nor);
        assert(!load());
        check_snapshot(origin, 0);
        apply();
        if (origin == NATIVE) edit_native(1);
        fail_after = (int)cut;
        assert(project_save() != 0);
        /* Retry on the same boot and then retry again after a reboot. */
        fail_after = (int)((cut + 11u) % boundaries);
        assert(project_save() != 0);
        fail_after = -1;
        assert(!load());
        check_snapshot(origin, 0);
        apply();
        if (origin == NATIVE) edit_native(1);
        fail_after = (int)((cut + 19u) % boundaries);
        assert(project_save() != 0);
        fail_after = -1;
        assert(!load());
        check_snapshot(origin, 0);
        apply();
        if (origin == NATIVE) edit_native(1);
        assert(!project_save() && !load());
        check_snapshot(origin, origin == NATIVE ? 1 : 0);
        check_unrelated();
        if (origin == DRK1) {
            assert(!memcmp(nor + 0xfd000, checkpoint + 0xfd000, 4096));
        } else {
            for (unsigned i = 0; i < 4; i++) {
                const uint32_t off = st_sector(objects[i], origin == NATIVE ? 0u : i & 1u);
                assert(!memcmp(nor + off, checkpoint + off, 4096));
            }
        }
    }
}
static void mixed_formats(void)
{
    memset(nor, 0xff, sizeof nor);
    fixture_insert(V1, 0, 0, 20, 0);
    for (unsigned i = 1; i < 4; i++) fixture_insert(V2, i, 0, 20, 1);
    assert(load() == -1);
    for (unsigned i = 1; i < 4; i++) fixture_insert(V1, i, 0, 20, 0);
    assert(!load());
    apply();
    assert(!project_save());
    verify_native_records(21);
    fixture_insert(V2, 0, 1, 21, 1);
    assert(!load());
    check_snapshot(V1, 0);
    apply();
    assert(!project_save() && !load());
    verify_native_records(22);
    check_snapshot(V1, 0);
}

static void check_bad_records(void)
{
    static const struct { unsigned index, offset; uint8_t add, replace; } edits[] = {
        {0,8,2,0}, {0,12,3,1}, {0,13,3,1}, {0,14,3,1}, {0,15,11,1}, {0,16,11,1},
        {0,17,75,1}, {0,18,74,1}, {0,19,3,1}, {0,20,3,1}, {0,21,5,1}, {0,22,3,1},
        {0,23,1,1}, {0,24,0,1}, {0,DISK_PAR,127,0}, {0,DISK_PAR+SCENE_PARAM_BYTES-1,128,0},
        {0,DISK_PAR+SCENE_PARAM_BYTES,1,1}, {0,SCENE_HEAD_BYTES,127,0},
        {0,SCENE_HEAD_BYTES+SCENE_PARAM_BYTES-1,128,0},
        {1,DISK_ACTIVE,3,1}, {1,SCENE_TAIL_HEAD+SCENE_PARAM_BYTES+1,0x60,0},
        {1,SCENE_TAIL_HEAD+SCENE_PARAM_BYTES+2,0x20,0},
    };
    memset(nor, 0xff, sizeof nor);
    assert(load() == -1);
    apply();
    assert(!project_save());
    memcpy(checkpoint, nor, sizeof nor);
    for (unsigned i = 0; i < sizeof edits / sizeof edits[0]; i++) {
        uint8_t raw[PLAT_STORE_MAX];
        uint32_t seq;
        const unsigned object = objects[edits[i].index], at = edits[i].offset;
        memcpy(nor, checkpoint, sizeof nor);
        const int n = plat_store_load_copy(object, 0, raw, sizeof raw, &seq);
        assert(n > (int)at);
        raw[at] = edits[i].replace ? edits[i].add : (uint8_t)(raw[at] | edits[i].add);
        assert(!plat_store_save_copy(object, 0, raw, (uint32_t)n));
        assert(load() == -1);
    }
    uint8_t raw[PLAT_STORE_MAX];
    uint32_t seq;
    memcpy(nor, checkpoint, sizeof nor);
    const int n = plat_store_load_copy(OBJ_SCENE1, 0, raw, sizeof raw, &seq);
    assert(n > 0 && !plat_store_save_copy(OBJ_SCENE1, 0, raw, (uint32_t)n - 1));
    assert(load() == -1);
}
static void check_accessors(void)
{
    slot_t s, prior;
    assert(project_slot_get(-1, &s) && project_slot_get(NPIECES, &s));
    assert(project_slot_put(-1, &s) && project_slot_put(NPIECES, &s));
    assert(project_variant_get(-1) == UINT32_MAX && project_variant_get(NPIECES) == UINT32_MAX);
    assert(project_variant_set(-1, 0) && project_variant_set(NPIECES, 0) && project_variant_set(1, 64));
    assert(!project_variant_set(1, 32) && !project_variant_set(1, 63) && project_variant_get(1) == 63);
    assert(!project_slot_get(1, &s));
    prior = s;
    s.par[P_TEMPO] = -1;
    assert(project_slot_put(1, &s));
    s = prior;
    s.pool = 0x1007;
    assert(project_slot_put(1, &s));
    s = prior;
    s.screen = 3;
    assert(project_slot_put(1, &s));
    s = prior;
    s.pings_ok = 2;
    assert(project_slot_put(1, &s));
    assert(!project_slot_get(1, &s) && !memcmp(&s, &prior, sizeof s));
}
static void check_generate_reset(void)
{
    project_piece(4);
    apply();
    proj.par[P_TUNE] = 17;
    proj.par[P_MIDI] = 1;
    for (int p = P_DACT; p <= P_DDRIFT; p++) proj.par[p] = 73;
    proj.par[P_LOCT] = en_param_info(P_LOCT)->hi;
    slot_t s;
    expected_slot(&s, NATIVE, 5, 0);
    for (int p = 137; p < P_NPARAMS; p++) proj.par[p] = s.par[p];
    project_generate(19);
    assert(proj.par[P_LOCT] == en_param_info(P_LOCT)->hi);
    for (int p = 137; p < P_NPARAMS; p++) assert(proj.par[p] == s.par[p]);
    assert(!project_slot_get(4, &s) && project_variant_get(4) == 19 && !s.pings_ok);
    assert(proj.par[P_TUNE] == 17 && proj.par[P_MIDI] == 1);
    for (int p = P_DACT; p <= P_DDRIFT; p++) assert(proj.par[p] == 73);
    project_piece_reset();
    assert(project_variant_get(4) == 0);
    int16_t factory[P_NPARAMS];
    uint16_t pool;
    en_piece(4, factory, &pool);
    for (int p = 137; p < P_NPARAMS; p++) assert(proj.par[p] == factory[p]);
}
static void check_pack(void)
{
    uint8_t pack[PK_HEAD + PK_NPIECES * (PK_PNAME + 4)] = {0};
    memcpy(pack, "APK1", 4);
    pack[4] = PK_FORMAT; pack[5] = EN_LEVEL; pack[6] = PK_NPIECES;
    fixture_word(pack + 8, sizeof pack, 2);
    pack[10] = 7;
    memcpy(pack + 12, "Scratch Pack", 13);
    for (int i = 0; i < PK_NPIECES; i++) pack[PK_HEAD + i * (PK_PNAME + 4)] = (uint8_t)(65 + i);
    assert(!pk_check(pack, sizeof pack));
    memcpy(stage.pack, pack, sizeof pack);
    assert(!pack_install(stage.pack, sizeof pack));
    assert(!strcmp(pack_title(), "Scratch Pack"));
    assert(!project_save());
    assert(!strcmp(pack_title(), "Scratch Pack"));
    int len;
    const uint8_t *roundtrip = pack_bytes(&len);
    assert(len == sizeof pack && !memcmp(roundtrip, pack, sizeof pack));
    assert(!load() && !strcmp(pack_title(), "Scratch Pack"));
    roundtrip = pack_bytes(&len);
    assert(len == sizeof pack && !memcmp(roundtrip, pack, sizeof pack));
    assert(!pack_install(0, 0) && !pack_have() && !pack_title()[0]);
}

/* ALGORITHM reaches every position, the drone engines (33-64) included: the panel's
 * encoder goes through project_generate, which must keep the whole 0..63 range. */
static void algorithm_reaches_the_engines(void)
{
    project_piece(5);
    for (uint32_t v = 0; v < 64u; v++) {
        project_generate(v);
        if (project_variant_get(proj.piece) != v) {
            fprintf(stderr, "ALGORITHM %u stored as %u\n", v + 1u, project_variant_get(proj.piece));
            assert(0);
        }
    }
    project_generate(0);
}

int main(void)
{
    en_init();
    check_stopped_capture(0);
    check_stopped_capture(1);
    check_changed_capture(CAPTURE_EDITED);
    check_changed_capture(CAPTURE_PLAYING);
    check_changed_capture(CAPTURE_PLAYED);
    check_stopped_scene_selection();
    check_stopped_restart();
    check_batched_scene_selection(4);
    check_batched_scene_selection(10);
    check_transient_read(0, 1);
    check_transient_read(1, 0);
    check_unresolved_read(0);
    check_unresolved_read(1);
    migrate_packed_save(3, 1);
    migrate_packed_save(4, 1);
    migrate_packed_save(4, 2);
    memset(nor, 0xff, sizeof nor);
    protect_unrelated();
    assert(load() == -1);
    check_accessors();
    algorithm_reaches_the_engines();
    apply();
    const unsigned before_edits = saves;
    edit_native(0);
    for (int i = 0; i < NPIECES; i++) {
        project_piece(i);
        apply();
        assert(proj.par[P_TEMPO] == en_param_info(P_TEMPO)->lo +
            (int)((unsigned)(i * 131 + P_TEMPO * 59 + 137) * 1009u % 101u));
        check_slot(i, NATIVE, 0);
    }
    assert(saves == before_edits);
    const unsigned before_save = operations;
    assert(!project_save());
    const unsigned boundaries = operations - before_save;
    verify_native_records(1);
    memset(&proj, 0, sizeof proj);
    assert(!load());
    check_snapshot(NATIVE, 0);
    interruption_test(NATIVE, boundaries);

    /* CRC corruption falls back, and a complete later record still advances generation. */
    nor[st_sector(OBJ_SCENE2, committed_copy[2]) + ST_PAYLOAD_OFF + 20] ^= 1;
    assert(!load());
    check_snapshot(NATIVE, 0);
    apply();
    edit_native(1);
    uint8_t raw[3840];
    assert(plat_store_load(OBJ_SCENE1, raw, sizeof raw) > 0);
    const uint32_t abandoned = fixture_generation(raw);
    assert(!project_save() && !load());
    verify_native_records(abandoned + 1);
    check_snapshot(NATIVE, 1);

    for (int origin = DRK1; origin <= V2; origin++) {
        memset(nor, 0xff, sizeof nor);
        protect_unrelated();
        if (origin == DRK1) {
            fixture_insert(origin, 0, 0, 0, 1);
            fixture_insert(origin, 0, 1, 0, 0);
            assert(!load());
            check_snapshot(origin, 0);
            nor[0xfd000 + ST_PAYLOAD_OFF + 20] ^= 1;
            assert(!load());
            check_snapshot(origin, 1);
            nor[0xfd000 + ST_PAYLOAD_OFF + 20] ^= 1;
        } else {
            for (unsigned i = 0; i < 4; i++) fixture_insert(origin, i, i & 1u, 41, 0);
        }
        interruption_test(origin, boundaries);
    }
    mixed_formats();
    check_bad_records();
    check_generate_reset();
    apply();
    check_pack();
    printf("%u scenes, 4 snapshots × %u interruption boundaries, read retry and fallback, stopped and live captures, DRK2 isolation and metadata validation passed (%zu RAM, %zu staging bytes)\n",
           NPIECES, boundaries, sizeof proj, sizeof stage);
    return 0;
}
