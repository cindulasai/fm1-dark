/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef FM1_DARK_ENGINES_BODY_H
#define FM1_DARK_ENGINES_BODY_H
static void dk_bodies_stub(const dk_ctx_t *c, float *l, float *r, uint32_t n) { (void)c; (void)l; (void)r; (void)n; }
#define DK_BODY_ENGINES \
    {dk_bodies_stub, 1, 1, 1, 0}, {dk_bodies_stub, 1, 1, 1, 0}, {dk_bodies_stub, 1, 1, 1, 0}, {dk_bodies_stub, 1, 1, 1, 0}, \
    {dk_bodies_stub, 1, 1, 1, 0}, {dk_bodies_stub, 1, 1, 1, 0}, {dk_bodies_stub, 1, 1, 1, 0}, {dk_bodies_stub, 1, 1, 1, 0},
#endif
