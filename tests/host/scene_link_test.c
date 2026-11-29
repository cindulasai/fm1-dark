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
    assert(lk.mode == 'w' && lk.len == sizeof(slot_t));
    assert(lk_do(LK_OPEN, (const uint8_t[]){LK_A_PROJ}, 1) == LK_REFUSED && !lk.mode);
    assert(lk_do(LK_WRITE, arg, 2) == LK_BAD);
    proj.seed[31] = 23;
    proj.slot[31].par[P_ROOT] = 7;
    link_slot_copy(31, 30);
    assert(proj.seed[30] == 23 && proj.slot[30].par[P_ROOT] == 7);
    proj.seed[29] = 4;
    link_slot_swap(29, 30);
    assert(proj.seed[29] == 23 && proj.seed[30] == 4);
    link_slot_reset(29);
    assert(proj.seed[29] == 0);
    puts("scene link: legacy area IDs, bounded slot transfers, oversized transfer refusals and variant copy/swap/reset passed");
    return 0;
}
