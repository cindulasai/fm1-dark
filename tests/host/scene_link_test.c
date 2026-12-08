/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#define main scene_host_main
#include "../../host/amb_host.c"
#undef main
int main(void)
{
    uint8_t arg[4] = {0};
    en_init();
    project_defaults();
    assert(LK_A_FLASH == 9 && LK_A_PACK == 10);
    assert(sizeof lk_x == PK_MAX);
    arg[0] = LK_A_PROJ;
    assert(lk_do(LK_BEGIN, arg, 1) == LK_REFUSED && !lk.mode);
    assert(lk_do(LK_OPEN, arg, 1) == LK_REFUSED && !lk.mode);
    arg[0] = LK_A_FLASH;
    assert(lk_do(LK_BEGIN, arg, 1) == LK_REFUSED && !lk.mode);
    assert(lk_do(LK_OPEN, arg, 1) == LK_REFUSED && !lk.mode);
    arg[0] = LK_A_SLOT;
    assert(lk_do(LK_BEGIN, arg, 1) == LK_OK);
    assert(lk.mode == 'w' && lk.len == sizeof(slot_t) && sizeof(slot_t) == 402);
    assert(lk_do(LK_OPEN, (const uint8_t[]){LK_A_PROJ}, 1) == LK_REFUSED && !lk.mode);
    assert(lk_do(LK_WRITE, arg, 2) == LK_BAD);
    slot_t s, got;
    const int last = NPIECES - 1;
    assert(!project_slot_get(last, &s));
    s.par[P_ROOT] = 7;
    s.par[P_TEMPO] = 160;
    s.pool = 0x327;
    s.pings_ok = 1;
    s.screen = 2;
    for (int i = 0; i < EN_SEQ_N; i++) s.pings[i] = (uint8_t)(i * 5 + 17);
    assert(!project_slot_put(last, &s) && !project_variant_set(last, 23));
    assert(lk_do(LK_COPY, (const uint8_t[]){last, 2}, 2) == LK_OK);
    assert(project_variant_get(2) == 23 && !project_slot_get(2, &got) && !memcmp(&s, &got, sizeof s));
    assert(!project_variant_set(3, 4));
    assert(lk_do(LK_SWAP, (const uint8_t[]){3, 2}, 2) == LK_OK);
    assert(project_variant_get(3) == 23 && project_variant_get(2) == 4);
    assert(lk_do(LK_COPY, (const uint8_t[]){NPIECES, 2}, 2) == LK_BAD);
    assert(lk_do(LK_OPEN, (const uint8_t[]){LK_A_SLOT + 3}, 1) == LK_OK);
    assert(lk.len == sizeof(slot_t) && !memcmp(&lk_x.s, &s, sizeof s));
    assert(lk_do(LK_RESET, (const uint8_t[]){3}, 1) == LK_OK);
    assert(project_variant_get(3) == 0 && !project_slot_get(3, &got) && !got.pings_ok);
    assert(!project_variant_set(7, 5));
    assert(lk_do(LK_BEGIN, (const uint8_t[]){LK_A_SLOT + 7}, 1) == LK_OK);
    lk_x.s = s;
    lk_x.s.par[P_ROOT] = 30;
    lk_x.s.pings_ok = 2;
    const uint32_t sum = lk_sum(lk_x.b, lk.len);
    const uint8_t sum_bytes[] = {sum & 127u, sum >> 7 & 127u, sum >> 14 & 127u};
    assert(lk_do(LK_COMMIT, sum_bytes, sizeof sum_bytes) == LK_OK);
    s.par[P_ROOT] = 11;
    assert(project_variant_get(7) == 0 && !project_slot_get(7, &got) && !memcmp(&s, &got, sizeof s));

    uint8_t legacy[LINK_PRE_SCULPT_SLOT], frame[66];
    const unsigned prefix = P_DGLIDE_MODE * sizeof *s.par;
    memcpy(legacy, &s, prefix);
    memcpy(legacy + prefix, &s.pool, sizeof legacy - prefix);
    assert(lk_do(LK_BEGIN, (const uint8_t[]){LK_A_SLOT + 7}, 1) == LK_OK);
    for (unsigned off = 0; off < sizeof legacy; off += 42) {
        unsigned count = sizeof legacy - off < 42 ? sizeof legacy - off : 42;
        put14(frame, (int)off);
        assert(lk_do(LK_WRITE, frame, 2 + lk_pack(frame + 2, legacy + off, count)) == LK_OK);
    }
    const uint32_t old_sum = lk_sum(legacy, sizeof legacy);
    const uint8_t old_bytes[] = {old_sum & 127u, old_sum >> 7 & 127u, old_sum >> 14 & 127u};
    assert(lk_do(LK_COMMIT, old_bytes, sizeof old_bytes) == LK_OK);
    for (int p = P_DGLIDE_MODE; p < P_NPARAMS; p++)
        s.par[p] = p == P_DGLIDE_MODE ? EN_GLIDE_SCENE : en_param_info(p)->def;
    assert(!project_slot_get(7, &got) && !memcmp(&s, &got, sizeof s));

    proj.par[P_TEMPO] = 100;
    en_playing = 1;
    assert(jr_go(last));
    jr.n = 4;
    jr.six = en_bars;
    en_bars += 32;
    jr_tick();
    assert(jr.tempo == 130);
    puts("Scene link: legacy areas and slot bytes, import/export, variation copy/swap/reset, Journey tempo passed");
    return 0;
}
