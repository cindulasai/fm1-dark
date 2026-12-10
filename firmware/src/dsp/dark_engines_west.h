/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef FM1_DARK_ENGINES_WEST_H
#define FM1_DARK_ENGINES_WEST_H
static void dk_west_stub(const dk_ctx_t *c, float *l, float *r, uint32_t n) { (void)c; (void)l; (void)r; (void)n; }
#define DK_WEST_ENGINES \
    {dk_west_stub, 1, 1, 1, 0}, {dk_west_stub, 1, 1, 1, 0}, {dk_west_stub, 1, 1, 1, 0}, {dk_west_stub, 1, 1, 1, 0}, \
    {dk_west_stub, 1, 1, 1, 0}, {dk_west_stub, 1, 1, 1, 0}, {dk_west_stub, 1, 1, 1, 0}, {dk_west_stub, 1, 1, 1, 0},
#endif
