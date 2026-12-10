/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef FM1_DARK_ENGINES_IRON_H
#define FM1_DARK_ENGINES_IRON_H
static void dk_iron_stub(const dk_ctx_t *c, float *l, float *r, uint32_t n) { (void)c; (void)l; (void)r; (void)n; }
#define DK_IRON_ENGINES \
    {dk_iron_stub, 1, 1, 1}, {dk_iron_stub, 1, 1, 1}, {dk_iron_stub, 1, 1, 1}, {dk_iron_stub, 1, 1, 1}, \
    {dk_iron_stub, 1, 1, 1}, {dk_iron_stub, 1, 1, 1}, {dk_iron_stub, 1, 1, 1}, {dk_iron_stub, 1, 1, 1},
#endif
