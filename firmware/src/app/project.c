/* SPDX-License-Identifier: GPL-3.0-only */
/* Factory scenes keep independent settings and loops in RAM. Four fixed-size
 * records persist the bank; legacy DRK1 saves import the first eight scenes. */
#include "pack.h"
project_t proj;
uint8_t bank;
static uint16_t pack_n;
static char installed_pack_title[PK_NAME];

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

/* Eight-scene format 2; explicit older layouts are decoded below. */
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
/* Explicit 0.6 layouts: appending parameters must never reinterpret old offsets. */
#define SCENE_V1_PARAMS 137u
typedef struct {
    int16_t par[SCENE_V1_PARAMS];
    uint16_t pool;
    uint8_t pings[EN_SEQ_N], pings_ok, screen;
} scene_slot_v1_t;
typedef struct {
    uint32_t magic, format;
    int16_t par[SCENE_V1_PARAMS];
    uint16_t pool;
    uint8_t leds, piece, screen, evbars;
    scene_slot_v1_t slot[SCENE_BANK_SLOTS];
    uint8_t light, bank, rsv[14];
    uint32_t seed[SCENE_BANK_SLOTS];
} scene_disk_v1_t;
_Static_assert(P_NPARAMS == 149, "update scene format when parameter count changes");
_Static_assert(sizeof(scene_disk_v1_t) == 3216u, "original DRK2 layout is fixed");
/* Project I/O and pack transfers share one main-thread-only staging buffer. */
static union { scene_disk_t disk; uint8_t pack[PK_MAX]; } stage EN_POOL;
_Static_assert(sizeof stage == PK_MAX, "shared staging budget");
static void pack_cache(const uint8_t *bytes, int n)
{
    pack_n = (uint16_t)(n > 0 && !pk_check(bytes, n) ? n : 0);
    if (pack_n) memcpy(installed_pack_title, pk_name(bytes), sizeof installed_pack_title);
    else installed_pack_title[0] = 0;
}
int pack_have(void) { return pack_n != 0; }
const char *pack_title(void) { return pack_n ? installed_pack_title : ""; }
const uint8_t *pack_bytes(int *len)
{
    int n = plat_store_load(OBJ_PACK, stage.pack, sizeof stage.pack);
    pack_cache(stage.pack, n);
    *len = pack_n;
    return stage.pack; /* valid until the next project storage or pack operation */
}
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
static int disk_read(uint32_t obj, unsigned copy)
{
    uint8_t *raw = (uint8_t *)&stage.disk;
    const int n = plat_store_load_copy(obj, copy, &stage.disk, sizeof stage.disk);
    const int legacy = stage.disk.magic == PROJ_MAGIC && stage.disk.format == PROJ_FORMAT;
    if (n == (int)sizeof stage.disk && stage.disk.magic == SCENE_DISK_MAGIC && stage.disk.format == 2u)
        return 1;
    if (!((n == (int)sizeof(scene_disk_v1_t) && stage.disk.magic == SCENE_DISK_MAGIC && stage.disk.format == 1u) ||
          (n == (int)(sizeof(scene_disk_v1_t) - sizeof stage.disk.seed) && legacy)))
        return 0;
    /* Save the trailer and globals before expanding slots backwards in the same buffer. */
    uint8_t trailer[16u + sizeof stage.disk.seed] = {0};
    uint8_t globals[6];
    memcpy(globals, raw + __builtin_offsetof(scene_disk_v1_t, pool), sizeof globals);
    memcpy(trailer, raw + __builtin_offsetof(scene_disk_v1_t, light), legacy ? 16u : sizeof trailer);
    for (int i = (int)SCENE_BANK_SLOTS - 1; i >= 0; i--) {
        uint8_t *old = raw + __builtin_offsetof(scene_disk_v1_t, slot) + (unsigned)i * sizeof(scene_slot_v1_t);
        slot_t *to = &stage.disk.slot[i];
        memmove(&to->pool, old + __builtin_offsetof(scene_slot_v1_t, pool),
                sizeof(scene_slot_v1_t) - __builtin_offsetof(scene_slot_v1_t, pool));
        memmove(to->par, old, SCENE_V1_PARAMS * sizeof(int16_t));
        for (unsigned p = SCENE_V1_PARAMS; p < P_NPARAMS; p++)
            to->par[p] = en_param_info((int)p)->def;
    }
    for (unsigned p = SCENE_V1_PARAMS; p < P_NPARAMS; p++)
        stage.disk.par[p] = en_param_info((int)p)->def;
    memcpy(&stage.disk.pool, globals, sizeof globals);
    memcpy(&stage.disk.light, trailer, sizeof trailer);
    if (!legacy) stage.disk.format = 2u;
    return 1;
}

static uint32_t disk_generation(void)
{
    uint32_t g;
    memcpy(&g, stage.disk.rsv + 4, sizeof g);
    return g;
}
static int disk_check(unsigned index, int legacy)
{
    unsigned i;
    if (legacy) {
        if (stage.disk.magic != PROJ_MAGIC || stage.disk.format != PROJ_FORMAT || stage.disk.piece >= 8u)
            return 0;
    } else if (stage.disk.magic != SCENE_DISK_MAGIC || stage.disk.format != 2u || stage.disk.piece >= NPIECES ||
               stage.disk.rsv[0] != index || stage.disk.rsv[1] != SCENE_BANKS ||
               stage.disk.rsv[2] != NPIECES || stage.disk.rsv[3] != SCENE_BANK_SLOTS || !disk_generation())
        return 0;
    pars_clamp(stage.disk.par);
    if (!pool_ok(stage.disk.pool) || !pars_ok(stage.disk.par))
        return 0;
    for (i = 0; i < SCENE_BANK_SLOTS; i++) {
        pars_clamp(stage.disk.slot[i].par);
        if (!pool_ok(stage.disk.slot[i].pool) || !pars_ok(stage.disk.slot[i].par) ||
            stage.disk.slot[i].pings_ok > 1u || stage.disk.slot[i].screen > 2u || (!legacy && stage.disk.seed[i] >= 32u))
            return 0;
    }
    return 1;
}
static void disk_globals(void)
{
    memcpy(proj.par, stage.disk.par, sizeof proj.par);
    proj.pool = stage.disk.pool;
    proj.piece = stage.disk.piece;
    proj.screen = (uint8_t)(stage.disk.screen % 3u);
    proj.leds = (uint8_t)(stage.disk.leds > 2u ? 1u : stage.disk.leds);
    proj.light = (uint8_t)(stage.disk.light > 2u ? 1u : stage.disk.light);
    proj.evbars = (uint8_t)(stage.disk.evbars > 4u ? 0u : stage.disk.evbars);
    proj.bank = 0;
}
static void disk_from_project(unsigned index, uint32_t gen)
{
    memset(&stage.disk, 0, sizeof stage.disk);
    stage.disk.magic = SCENE_DISK_MAGIC;
    stage.disk.format = 2u;
    memcpy(stage.disk.par, proj.par, sizeof stage.disk.par);
    stage.disk.pool = proj.pool;
    stage.disk.leds = proj.leds;
    stage.disk.piece = proj.piece;
    stage.disk.screen = proj.screen;
    stage.disk.evbars = proj.evbars;
    stage.disk.light = proj.light;
    memcpy(stage.disk.slot, proj.slot + index * SCENE_BANK_SLOTS, sizeof stage.disk.slot);
    memcpy(stage.disk.seed, proj.seed + index * SCENE_BANK_SLOTS, sizeof stage.disk.seed);
    stage.disk.rsv[0] = (uint8_t)index;
    stage.disk.rsv[1] = SCENE_BANKS;
    stage.disk.rsv[2] = NPIECES;
    stage.disk.rsv[3] = SCENE_BANK_SLOTS;
    memcpy(stage.disk.rsv + 4, &gen, sizeof gen);
}
static int disk_find(unsigned index, uint32_t gen)
{
    for (unsigned copy = 0; copy < 2; copy++)
        if (disk_read(scene_object[index], copy) &&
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
    n = plat_store_load(OBJ_PACK, stage.pack, sizeof stage.pack);
    pack_cache(stage.pack, n);
    defaults_of(0, &proj);
    for (unsigned copy = 0; copy < 2; copy++)
        if (disk_read(scene_object[0], copy) && disk_check(0, 0))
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
            if (!disk_read(scene_object[i], copies[i]) ||
                !disk_check(i, 0) || disk_generation() != roots[candidate]) {
                defaults_of(0, &proj);
                return -1;
            }
            if (!i) disk_globals();
            memcpy(proj.slot + i * SCENE_BANK_SLOTS, stage.disk.slot, sizeof stage.disk.slot);
            memcpy(proj.seed + i * SCENE_BANK_SLOTS, stage.disk.seed, sizeof stage.disk.seed);
        }
        memcpy(committed_copy, copies, sizeof copies);
        return 0;
    }
    /* A failed first migration must also preserve the original eight-scene save. */
    int latest = plat_store_current_copy(OBJ_PROJ);
    for (unsigned attempt = 0; latest >= 0 && attempt < 2; attempt++) {
        unsigned copy = (unsigned)latest ^ attempt;
        if (disk_read(OBJ_PROJ, copy) && disk_check(0, 1)) {
            disk_globals();
            memcpy(proj.slot, stage.disk.slot, sizeof stage.disk.slot);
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
        if (plat_store_save_copy(scene_object[index], 1u - committed_copy[index], &stage.disk, sizeof stage.disk))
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
    pack_cache(b, len);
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
    for (unsigned p = SCENE_V1_PARAMS; p < P_NPARAMS; p++)
        s.par[p] = proj.par[p];
    s.par[P_LOCT] = proj.par[P_LOCT];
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
