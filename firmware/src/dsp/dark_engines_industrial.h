/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef FM1_DARK_ENGINES_INDUSTRIAL_H
#define FM1_DARK_ENGINES_INDUSTRIAL_H
static void dk_industrial_stub(const dk_ctx_t *c, float *l, float *r, uint32_t n) { (void)c; (void)l; (void)r; (void)n; }
#define DK_INDUSTRIAL_ENGINES \
    {dk_industrial_stub, 1, 1, 1, 0}, {dk_industrial_stub, 1, 1, 1, 0}, {dk_industrial_stub, 1, 1, 1, 0}, {dk_industrial_stub, 1, 1, 1, 0}, \
    {dk_industrial_stub, 1, 1, 1, 0}, {dk_industrial_stub, 1, 1, 1, 0}, {dk_industrial_stub, 1, 1, 1, 0}, {dk_industrial_stub, 1, 1, 1, 0},
#endif
