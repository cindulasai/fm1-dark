/* SPDX-License-Identifier: GPL-3.0-only */
/* Factory scenes keep independent settings and loops in RAM. Four fixed-size
 * records persist the bank; legacy DRK1 saves import the first eight scenes. */
#include "pack.h"
project_t proj;
uint8_t bank;
static uint8_t pack_b[PK_MAX];                   /* the pack installed (pack_n 0: none) */
static uint16_t pack_n;

int pack_have(void) { return pack_n != 0; }
const char *pack_title(void) { return pack_n ? pk_name(pack_b) : ""; }
const uint8_t *pack_bytes(int *len)
{
    *len = pack_n;
    return pack_b;
}
uint32_t proj_obj(void) { return OBJ_SCENE0; }
static int pack_piece(int b, int i, pk_piece_t *p) { (void)b; (void)i; (void)p; return 0; }

const char *piece_name(int i)
{
    pk_piece_t p;
    return pack_piece(bank, i, &p) ? (const char *)p.name : en_piece_name(i);
}
int piece_light(int i)
{
    pk_piece_t p;                                /* (1.6) AISLING's own eight: light */
    return !pack_piece(bank, i, &p) || (p.flags & PK_LIGHT);
}
int piece_empty(int b, int i)                    /* (1.6) piece i of bank b is a place the pack left empty */
{
    pk_piece_t p;
    return pack_piece(b, i, &p) && pk_empty(&p);
}
int screen_light(void) { return proj.light == 2 ? piece_light(proj.piece) : proj.light != 0; }

static int global_par(int p) { return p == P_TUNE || p == P_MIDI; }

static void recipe_of(int b, int i, slot_t *s)
{
    pk_piece_t p;
    if (pack_piece(b, i, &p))
        pk_recipe(&p, s->par, &s->pool);
    else
        en_piece(i, s->par, &s->pool);
    s->pings_ok = 0;
    s->screen = 0;
}
static void recipe(int i, slot_t *s) { recipe_of(bank, i, s); }
void piece_recipe(int i, int16_t *par, uint16_t *pool)
{
    slot_t s;
    recipe(i, &s);
    memcpy(par, s.par, sizeof s.par);
    *pool = s.pool;
}

/* Fixed eight-scene disk layout also matches the original DRK1 format 3 save. */
#define SCENE_DISK_MAGIC 0x324B5244u /* DRK2 */
#define SCENE_BANK_SLOTS 8u
#define SCENE_BANKS 4u
typedef struct {
    uint32_t magic, format;
    int16_t par[P_NPARAMS];
    uint16_t pool;
    uint8_t leds, piece, screen, evbars;
    slot_t slot[SCENE_BANK_SLOTS];
    uint8_t light, bank, rsv[14];
    uint32_t seed[SCENE_BANK_SLOTS];
} scene_disk_t;
static scene_disk_t disk EN_POOL;
static uint32_t generation;
static uint8_t committed_copy[SCENE_BANKS] = {1, 1, 1, 1};
static const uint32_t scene_object[SCENE_BANKS] = {OBJ_SCENE0, OBJ_SCENE1, OBJ_SCENE2, OBJ_SCENE3};
_Static_assert(sizeof(scene_disk_t) <= PLAT_STORE_MAX, "scene bank must fit storage payload");
_Static_assert(NPIECES == SCENE_BANK_SLOTS * SCENE_BANKS, "four banks of eight scenes");

static void take(const slot_t *s)                /* a piece's settings into play, the globals kept */
{
    int p;
    for (p = 0; p < P_NPARAMS; p++)
        if (!global_par(p))
            proj.par[p] = s->par[p];
    proj.pool = s->pool;
    proj.screen = (uint8_t)(s->screen % 3u);      /* (each piece its own view) */
}

static uint8_t bank_stale;                       /* (packs) the bank just changed: the engine still has the other's
                                                  * piece, so nothing is kept from it till this one's is applied */
static void keep(void)                           /* the piece playing, into its slot (with its ping loops) */
{
    int p;
    if (bank_stale)
        return;
    for (p = 0; p < P_NPARAMS; p++)
        proj.slot[proj.piece].par[p] = proj.par[p];
    proj.slot[proj.piece].pool = proj.pool;
    proj.slot[proj.piece].screen = proj.screen;
    en_seq_get(proj.slot[proj.piece].pings);
    proj.slot[proj.piece].pings_ok = 1;
}

static void defaults_of(int b, project_t *x)     /* bank b's recipes, its first piece playing */
{
    int i;
    memset(x, 0, sizeof *x);
    x->magic = PROJ_MAGIC;
    x->format = PROJ_FORMAT;
    for (i = 0; i < NPIECES; i++)
        recipe_of(b, i, &x->slot[i]);
    for (i = 0; i < P_NPARAMS; i++)
        x->par[i] = global_par(i) ? en_param_info(i)->def : x->slot[0].par[i];
    x->pool = x->slot[0].pool;
    x->leds = 1;
    x->light = 0;                                /* (1.6) the screen as the piece is, and the eight are light */
}
void project_defaults(void) { defaults_of(bank, &proj); }

static int pool_ok(uint32_t p)                   /* the root and at least two more notes */
{
    int n = 0, i;
    for (i = 0; i < 12; i++)
        n += (int)(p >> i & 1u);
    return (p & 1u) && !(p >> 12) && n >= 3;
}

static int pars_ok(const int16_t *par)
{
    int i;
    for (i = 0; i < P_NPARAMS; i++) {
        const en_param_t *p = en_param_info(i);
        if (par[i] < p->lo || par[i] > p->hi)
            return 0;
    }
    return 1;
}

static void pars_clamp(int16_t *par)            /* a value out of its (now narrower) range: to its end, not the whole
                                                  * project thrown away (1.3.0's one-sided knobs) */
{
    int i;
    for (i = 0; i < P_NPARAMS; i++) {
        const en_param_t *p = en_param_info(i);
        if (par[i] < p->lo)
            par[i] = p->lo;
        if (par[i] > p->hi)
            par[i] = p->hi;
    }
}
static uint32_t disk_generation(void)
{
    uint32_t g;
    memcpy(&g, disk.rsv + 4, sizeof g);
    return g;
}
static int disk_check(unsigned index, int legacy)
{
    unsigned i;
    if (legacy) {
        if (disk.magic != PROJ_MAGIC || disk.format != PROJ_FORMAT || disk.piece >= 8u)
            return 0;
    } else if (disk.magic != SCENE_DISK_MAGIC || disk.format != 1u || disk.piece >= NPIECES ||
               disk.rsv[0] != index || disk.rsv[1] != SCENE_BANKS ||
               disk.rsv[2] != NPIECES || disk.rsv[3] != SCENE_BANK_SLOTS || !disk_generation())
        return 0;
    pars_clamp(disk.par);
    if (!pool_ok(disk.pool) || !pars_ok(disk.par))
        return 0;
    for (i = 0; i < SCENE_BANK_SLOTS; i++) {
        pars_clamp(disk.slot[i].par);
        if (!pool_ok(disk.slot[i].pool) || !pars_ok(disk.slot[i].par) ||
            disk.slot[i].pings_ok > 1u || disk.slot[i].screen > 2u || (!legacy && disk.seed[i] >= 32u))
            return 0;
    }
    return 1;
}
static void disk_globals(void)
{
    memcpy(proj.par, disk.par, sizeof proj.par);
    proj.pool = disk.pool;
    proj.piece = disk.piece;
    proj.screen = (uint8_t)(disk.screen % 3u);
    proj.leds = (uint8_t)(disk.leds > 2u ? 1u : disk.leds);
    proj.light = (uint8_t)(disk.light > 2u ? 1u : disk.light);
    proj.evbars = (uint8_t)(disk.evbars > 4u ? 0u : disk.evbars);
    proj.bank = 0;
}
static void disk_from_project(unsigned index, uint32_t gen)
{
    memset(&disk, 0, sizeof disk);
    disk.magic = SCENE_DISK_MAGIC;
    disk.format = 1u;
    memcpy(disk.par, proj.par, sizeof disk.par);
    disk.pool = proj.pool;
    disk.leds = proj.leds;
    disk.piece = proj.piece;
    disk.screen = proj.screen;
    disk.evbars = proj.evbars;
    disk.light = proj.light;
    memcpy(disk.slot, proj.slot + index * SCENE_BANK_SLOTS, sizeof disk.slot);
    memcpy(disk.seed, proj.seed + index * SCENE_BANK_SLOTS, sizeof disk.seed);
    disk.rsv[0] = (uint8_t)index;
    disk.rsv[1] = SCENE_BANKS;
    disk.rsv[2] = NPIECES;
    disk.rsv[3] = SCENE_BANK_SLOTS;
    memcpy(disk.rsv + 4, &gen, sizeof gen);
}
static int disk_find(unsigned index, uint32_t gen)
{
    for (unsigned copy = 0; copy < 2; copy++)
        if (plat_store_load_copy(scene_object[index], copy, &disk, sizeof disk) == (int)sizeof disk &&
            disk_check(index, 0) && disk_generation() == gen)
            return (int)copy;
    return -1;
}
int project_load(void)
{
    uint32_t roots[2] = {0, 0};
    uint8_t copies[SCENE_BANKS];
    int n;
    bank = bank_stale = 0;
    generation = 0;
    memset(committed_copy, 1, sizeof committed_copy);
    n = plat_store_load(OBJ_PACK, pack_b, sizeof pack_b);
    pack_n = (uint16_t)(n > 0 && !pk_check(pack_b, n) ? n : 0);
    defaults_of(0, &proj);
    for (unsigned copy = 0; copy < 2; copy++)
        if (plat_store_load_copy(scene_object[0], copy, &disk, sizeof disk) == (int)sizeof disk && disk_check(0, 0))
            roots[copy] = disk_generation();
    if (roots[1] > roots[0]) {
        uint32_t t = roots[0]; roots[0] = roots[1]; roots[1] = t;
    }
    generation = roots[0];                  /* never reuse an abandoned commit generation */
    for (unsigned candidate = 0; candidate < 2; candidate++) {
        unsigned i;
        if (!roots[candidate]) continue;
        for (i = 0; i < SCENE_BANKS; i++) {
            int copy = disk_find(i, roots[candidate]);
            if (copy < 0) break;
            copies[i] = (uint8_t)copy;
        }
        if (i != SCENE_BANKS) continue;
        for (i = 0; i < SCENE_BANKS; i++) {
            if (plat_store_load_copy(scene_object[i], copies[i], &disk, sizeof disk) != (int)sizeof disk ||
                !disk_check(i, 0) || disk_generation() != roots[candidate]) {
                defaults_of(0, &proj);
                return -1;
            }
            if (!i) disk_globals();
            memcpy(proj.slot + i * SCENE_BANK_SLOTS, disk.slot, sizeof disk.slot);
            memcpy(proj.seed + i * SCENE_BANK_SLOTS, disk.seed, sizeof disk.seed);
        }
        memcpy(committed_copy, copies, sizeof copies);
        return 0;
    }
    /* A failed first migration must also preserve the original eight-scene save. */
    int latest = plat_store_current_copy(OBJ_PROJ);
    for (unsigned attempt = 0; latest >= 0 && attempt < 2; attempt++) {
        unsigned copy = (unsigned)latest ^ attempt;
        if (plat_store_load_copy(OBJ_PROJ, copy, &disk, sizeof disk) == (int)(sizeof disk - sizeof disk.seed) && disk_check(0, 1)) {
            disk_globals();
            memcpy(proj.slot, disk.slot, sizeof disk.slot);
            committed_copy[0] = (uint8_t)copy;
            return 0;
        }
    }
    return -1;
}
int project_save(void)
{
    uint32_t next = generation + 1u;
    if (!next) next = 1;
    keep();
    /* Retry the uncommitted copies; never erase any bank of the committed snapshot. */
    for (unsigned i = 1; i <= SCENE_BANKS; i++) {
        unsigned index = i % SCENE_BANKS;
        disk_from_project(index, next);
        if (plat_store_save_copy(scene_object[index], 1u - committed_copy[index], &disk, sizeof disk))
            return -1;
    }
    generation = next;
    for (unsigned i = 0; i < SCENE_BANKS; i++) committed_copy[i] = (uint8_t)(1u - committed_copy[i]);
    return 0;
}
int project_bank(int b)
{
    (void)b;
    bank = proj.bank = 0;
    return 0;
}
int pack_install(const uint8_t *b, int len)
{
    static const uint8_t none[4] = {0, 0, 0, 0};
    const int why = len ? pk_check(b, len) : 0;
    if (why) return why;
    if (plat_store_save(OBJ_PACK, len ? b : none, len ? (uint32_t)len : sizeof none))
        return 4;
    if (len) memmove(pack_b, b, (unsigned)len);
    pack_n = (uint16_t)len;
    return 0;
}

void project_piece(int i)
{
    keep();
    proj.piece = (uint8_t)((i % NPIECES + NPIECES) % NPIECES);
    take(&proj.slot[proj.piece]);
}

void project_piece_reset(void)
{
    slot_t s;
    proj.seed[proj.piece] = 0;
    recipe(proj.piece, &s);
    s.screen = proj.screen;                      /* (the view stays as it is) */
    take(&s);
    proj.slot[proj.piece].pings_ok = 0;          /* (its loops grown afresh too) */
}

void project_generate(uint32_t seed)
{
    slot_t s;
    memset(&s, 0, sizeof s);
    seed %= 32u;
    en_piece_variant(proj.piece, seed, s.par, &s.pool);
    for (int p = P_DACT; p <= P_DDRIFT; p++)
        s.par[p] = proj.par[p];
    s.screen = proj.screen;
    proj.seed[proj.piece] = seed;
    take(&s);
    memcpy(proj.slot[proj.piece].par, proj.par, sizeof s.par);
    proj.slot[proj.piece].pool = proj.pool;
    proj.slot[proj.piece].screen = proj.screen;
    proj.slot[proj.piece].pings_ok = 0;
}

void pack_patch_own(int l)                       /* (1.6) layer l's Patch as the piece playing has it */
{
    pk_piece_t pk;
    const uint8_t *q = 0;
    int i;
    if (pack_piece(bank, proj.piece, &pk) && (pk.pmask >> l & 1))
        for (q = pk.patches, i = 0; i < l; i++)
            if (pk.pmask >> i & 1)
                q += EN_PATCH_N;
    en_patch(l, q);
}

void project_apply(void)                         /* (then en_regrow keeps the piece's loops, if it has them) */
{
    int i;
    const slot_t *s = &proj.slot[proj.piece];
    pk_piece_t pk;
    bank_stale = 0;
    if (pack_piece(bank, proj.piece, &pk)) {     /* (packs) its air, before the parameters ask for it; its patches */
        pk_air(&pk);
        pk_patch(&pk);
    } else {
        en_scene_patch_seed(proj.piece, proj.seed[proj.piece]);
    }
    for (i = 0; i < P_NPARAMS; i++)
        en_set(i, proj.par[i]);
    en_pool(proj.pool);
    en_seq(s->pings_ok ? s->pings : 0);
}
