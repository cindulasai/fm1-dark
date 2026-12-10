/* SPDX-License-Identifier: GPL-3.0-only */
/* Factory scenes keep independent settings and loops in RAM. Four bounded
 * records persist the bank; legacy DRK1 saves import the first eight scenes. */
#include "pack.h"
#include "scene_codec.h"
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

enum {
    SLOT_POOL = SCENE_PARAM_BYTES,
    SLOT_CAPTURE = SLOT_POOL + 2,
    SLOT_HAS_CAPTURE = SLOT_CAPTURE + 82,
    SLOT_VIEW,
    SLOT_VARIANT
};
_Static_assert(EN_SEQ_N == 82 && SLOT_VARIANT + 1 == PROJECT_SLOT_BYTES, "scene capture layout");

#define SCENE_DISK_MAGIC 0x324B5244u /* DRK2 */
#define SCENE_FORMAT 5u
#define SCENE_FORMAT_V4 4u
#define SCENE_FORMAT_V3 3u
#define SCENE_V3_SLOTS 12u
#define SCENE_BANKS 4u
#define SCENE_V4_SLOTS 14u
#define SCENE_HEAD_BYTES 192u
#define SCENE_TAIL_HEAD 32u
#define SCENE_CAPTURE_USED 76u
#define SCENE_COMPACT_SLOT (SCENE_PARAM_BYTES + SCENE_CAPTURE_USED + 3u)
#define SCENE_PAYLOAD_MAX (SCENE_HEAD_BYTES + 18u * SCENE_COMPACT_SLOT)
enum {
    DISK_GEN = 8, DISK_SCHEMA = 12, DISK_INDEX, DISK_RECORDS, DISK_FIRST,
    DISK_COUNT, DISK_TOTAL, DISK_ACTIVE, DISK_LEDS, DISK_VIEW, DISK_EV_BARS,
    DISK_LIGHT, DISK_RESERVED, DISK_POOL, DISK_PAR = DISK_POOL + 2
};

/* Old layouts are pinned to the released byte offsets and sizes. DRK1 is
 * the 137-parameter layout without DRK2's eight trailing variation IDs. */
#define SCENE_V1_PARAMS 137u
#define LEGACY_SLOTS 8u
#define LEGACY_TOTAL 32u
#define LEGACY_CAPTURE 82u
enum { OLD_PAR = 8, OLD_DRK1_BYTES = 3184 };
typedef struct {
    unsigned params, bytes, pool, first_slot, stride, trailer;
} old_layout_t;
static const old_layout_t OLD_V1 = {137u, 3216u, 282u, 288u, 360u, 3168u};
static const old_layout_t OLD_V2 = {149u, 3432u, 306u, 312u, 384u, 3384u};

/* Project I/O and pack transfers share one main-thread-only staging buffer. */
static union { uint8_t disk[PK_MAX]; uint8_t pack[PK_MAX]; } stage EN_POOL;
_Static_assert(sizeof stage == PK_MAX && SCENE_PAYLOAD_MAX <= PLAT_STORE_MAX, "shared staging budget");
_Static_assert(NPIECES == 18 + 19 + 19 + 18 &&
               SCENE_TAIL_HEAD + 19u * SCENE_COMPACT_SLOT <= PLAT_STORE_MAX, "scene bank capacity");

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
static uint8_t save_blocked;
static const uint32_t scene_object[SCENE_BANKS] = {OBJ_SCENE0, OBJ_SCENE1, OBJ_SCENE2, OBJ_SCENE3};
static uint16_t read16(const uint8_t *p)
{
    return (uint16_t)((uint32_t)p[0] | (uint32_t)p[1] << 8);
}
static uint32_t read32(const uint8_t *p)
{
    return (uint32_t)read16(p) | (uint32_t)read16(p + 2) << 16;
}
static void write16(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
}
static void write32(uint8_t *p, uint32_t value)
{
    write16(p, (uint16_t)value);
    write16(p + 2, (uint16_t)(value >> 16));
}

static int pool_ok(uint32_t p)                   /* the root and at least two more notes */
{
    int n = 0, i;
    for (i = 0; i < 12; i++)
        n += (int)(p >> i & 1u);
    return (p & 1u) && !(p >> 12) && n >= 3;
}

int project_slot_get(int i, slot_t *out)
{
    if (i < 0 || i >= NPIECES)
        return -1;
    const uint8_t *s = proj.slots[i];
    if (scene_params_decode(out->par, s))
        return -1;
    out->pool = read16(s + SLOT_POOL);
    memcpy(out->pings, s + SLOT_CAPTURE, sizeof out->pings);
    out->pings_ok = s[SLOT_HAS_CAPTURE];
    out->screen = s[SLOT_VIEW];
    return 0;
}
int project_slot_put(int i, const slot_t *in)
{
    if (i < 0 || i >= NPIECES || !pool_ok(in->pool) || in->pings_ok > 1u || in->screen > 2u)
        return -1;
    uint8_t *s = proj.slots[i];
    if (scene_params_encode(s, in->par))
        return -1;
    write16(s + SLOT_POOL, in->pool);
    memcpy(s + SLOT_CAPTURE, in->pings, sizeof in->pings);
    s[SLOT_HAS_CAPTURE] = in->pings_ok;
    s[SLOT_VIEW] = in->screen;
    return 0;
}
uint32_t project_variant_get(int i)
{
    return i < 0 || i >= NPIECES ? UINT32_MAX : proj.slots[i][SLOT_VARIANT];
}
int project_variant_set(int i, uint32_t variant)
{
    if (i < 0 || i >= NPIECES || variant >= 64u)
        return -1;
    proj.slots[i][SLOT_VARIANT] = (uint8_t)variant;
    return 0;
}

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
static int keep_scene(int capture_idle)           /* the piece playing, into its slot (with its ping loops) */
{
    if (bank_stale)
        return 0;
    slot_t s;
    const uint8_t *stored = proj.slots[proj.piece];
    memcpy(s.par, proj.par, sizeof s.par);
    s.pool = proj.pool;
    s.screen = proj.screen;
    memcpy(s.pings, stored + SLOT_CAPTURE, sizeof s.pings);
    s.pings_ok = (uint8_t)(en_seq_capture(s.pings, capture_idle) || stored[SLOT_HAS_CAPTURE]);
    return project_slot_put(proj.piece, &s);
}
/* Selection and link operations retain the current pattern even while stopped. */
static int keep(void) { return keep_scene(1); }

void project_defaults(void)
{
    slot_t s = {.pings = {0}};
    memset(&proj, 0, sizeof proj);
    proj.magic = PROJ_MAGIC;
    proj.format = PROJ_FORMAT;
    proj.leds = 1;
    for (int i = 0; i < NPIECES; i++) {
        recipe(i, &s);
        project_slot_put(i, &s);
        if (!i)
            take(&s);
    }
    for (int p = 0; p < P_NPARAMS; p++)
        if (global_par(p))
            proj.par[p] = en_param_info(p)->def;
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
typedef struct {
    uint32_t generation;
    uint8_t format, schema, total;
} scene_record_t;

static unsigned disk_first(unsigned index, unsigned format)
{
    static const uint8_t first[] = {0, 18, 37, 56, 74};
    if (format == SCENE_FORMAT) return first[index];
    return index * (format == SCENE_FORMAT_V3 ? SCENE_V3_SLOTS : SCENE_V4_SLOTS);
}

static unsigned disk_head(unsigned index, unsigned format)
{
    return index && format == SCENE_FORMAT ? SCENE_TAIL_HEAD : SCENE_HEAD_BYTES;
}

static unsigned disk_param_bytes(unsigned schema)
{
    return schema == 1u ? SCENE_V1_PARAM_BYTES : SCENE_PARAM_BYTES;
}

static unsigned disk_slot_bytes(unsigned format, unsigned schema)
{
    if (format == SCENE_FORMAT) return SCENE_COMPACT_SLOT;
    return disk_param_bytes(schema) + PROJECT_SLOT_BYTES - SCENE_PARAM_BYTES;
}

static unsigned disk_count(unsigned index, unsigned total, unsigned format)
{
    const unsigned first = disk_first(index, format);
    if (first >= total) return 0;
    const unsigned slots = disk_first(index + 1u, format) - first;
    const unsigned left = total - first;
    return left < slots ? left : slots;
}

static uint32_t compact_flags(const uint8_t *slot)
{
    return (uint32_t)slot[0] | (uint32_t)slot[1] << 8 | (uint32_t)slot[2] << 16;
}

static const old_layout_t *old_layout(unsigned format)
{
    return format == 2u ? &OLD_V2 : &OLD_V1;
}

static int disk_read(unsigned index, unsigned copy, scene_record_t *record)
{
    uint8_t *raw = stage.disk;
    uint32_t seq;
    int n = plat_store_load_copy(scene_object[index], copy, raw, sizeof stage, &seq);
    if (n == PLAT_STORE_READ_ERROR)
        n = plat_store_load_copy(scene_object[index], copy, raw, sizeof stage, &seq);
    if (n == PLAT_STORE_READ_ERROR)
        return -1;
    if (n < 8)
        return 0;
    const uint32_t magic = read32(raw), format = read32(raw + 4);
    if (magic == PROJ_MAGIC && format == PROJ_FORMAT && n == OLD_DRK1_BYTES && !index) {
        *record = (scene_record_t){seq, 0, 0, LEGACY_SLOTS};
        return 1;
    }
    if (magic != SCENE_DISK_MAGIC)
        return 0;
    if (format >= SCENE_FORMAT_V3 && format <= SCENE_FORMAT && n >= (int)disk_head(index, format)) {
        const unsigned total = raw[DISK_TOTAL], count = disk_count(index, total, format);
        const unsigned schema = raw[DISK_SCHEMA];
        if ((schema != 1u && schema != SCENE_PARAM_SCHEMA) ||
            (format == SCENE_FORMAT && schema != SCENE_PARAM_SCHEMA) ||
            (format == SCENE_FORMAT_V3 && schema != 1u) ||
            total < LEGACY_TOTAL || total > disk_first(SCENE_BANKS, format) ||
            raw[DISK_INDEX] != index || raw[DISK_RECORDS] != SCENE_BANKS ||
            raw[DISK_FIRST] != disk_first(index, format) || raw[DISK_COUNT] != count ||
            n != (int)(disk_head(index, format) + count * disk_slot_bytes(format, schema)))
            return 0;
        *record = (scene_record_t){read32(raw + DISK_GEN), (uint8_t)format, (uint8_t)schema, (uint8_t)total};
        return record->generation != 0;
    }
    const old_layout_t *layout = old_layout(format);
    if ((format != 1u && format != 2u) || n != (int)layout->bytes)
        return 0;
    const uint8_t *meta = raw + layout->trailer + 2;
    if (meta[0] != index || meta[1] != SCENE_BANKS || meta[2] != LEGACY_TOTAL || meta[3] != LEGACY_SLOTS)
        return 0;
    *record = (scene_record_t){read32(meta + 4), (uint8_t)format, 0, LEGACY_TOTAL};
    return record->generation != 0;
}

static int disk_check(unsigned index, const scene_record_t *record)
{
    const uint8_t *raw = stage.disk;
    if (record->format >= SCENE_FORMAT_V3) {
        const unsigned format = record->format, schema = record->schema, params = disk_param_bytes(schema);
        const unsigned head = disk_head(index, format);
        const int compact = format == SCENE_FORMAT;
        unsigned padding = DISK_ACTIVE;
        if (!compact || !index) {
            if (raw[DISK_ACTIVE] >= record->total || raw[DISK_LEDS] > 2u ||
                raw[DISK_VIEW] > 2u || raw[DISK_EV_BARS] > 4u || raw[DISK_LIGHT] > 2u ||
                raw[DISK_RESERVED] || !pool_ok(read16(raw + DISK_POOL)) ||
                scene_params_decode_version(0, raw + DISK_PAR, schema))
                return 0;
            padding = DISK_PAR + params;
        }
        for (unsigned i = padding; i < head; i++)
            if (raw[i]) return 0;
        for (unsigned i = 0; i < disk_count(index, record->total, format); i++) {
            const uint8_t *s = raw + head + i * disk_slot_bytes(format, schema);
            const uint8_t *meta = s + params;
            if (scene_params_decode_version(0, s, schema)) return 0;
            if (compact) {
                const uint32_t flags = compact_flags(meta);
                if (flags >> 21 || !pool_ok(flags & 0xfffu) || (flags >> 13 & 3u) == 3u) return 0;
            } else if (!pool_ok(read16(meta)) || meta[SLOT_HAS_CAPTURE - SLOT_POOL] > 1u ||
                       meta[SLOT_VIEW - SLOT_POOL] > 2u || meta[SLOT_VARIANT - SLOT_POOL] >= 32u) {
                return 0;
            }
        }
    } else {
        const old_layout_t *layout = old_layout(record->format);
        if (raw[layout->pool + 3] >= record->total || !pool_ok(read16(raw + layout->pool)))
            return 0;
        for (unsigned i = 0; i < LEGACY_SLOTS; i++) {
            const uint8_t *s = raw + layout->first_slot + i * layout->stride + 2 * layout->params;
            if (!pool_ok(read16(s)) || s[2 + LEGACY_CAPTURE] > 1u || s[3 + LEGACY_CAPTURE] > 2u ||
                (record->format && read32(raw + layout->trailer + 16 + i * 4) >= 32u))
                return 0;
        }
    }
    return 1;
}

static void old_pars(int16_t *out, const uint8_t *raw, unsigned count)
{
    for (unsigned p = 0; p < count; p++)
        out[p] = scene_signed16(read16(raw + 2 * p));
    for (unsigned p = count; p < P_NPARAMS; p++)
        out[p] = en_param_info((int)p)->def;
    out[P_DGLIDE_MODE] = EN_GLIDE_SCENE;
    pars_clamp(out);                            /* retain the old range-narrowing behavior */
}

static int disk_apply(unsigned index, const scene_record_t *record)
{
    const uint8_t *raw = stage.disk;
    if (record->format >= SCENE_FORMAT_V3) {
        if (!index) {
            scene_params_decode_version(proj.par, raw + DISK_PAR, record->schema);
            proj.pool = read16(raw + DISK_POOL);
            proj.piece = raw[DISK_ACTIVE];
            proj.leds = raw[DISK_LEDS];
            proj.screen = raw[DISK_VIEW];
            proj.evbars = raw[DISK_EV_BARS];
            proj.light = raw[DISK_LIGHT];
        }
        const unsigned format = record->format, count = disk_count(index, record->total, format);
        uint8_t (*target)[PROJECT_SLOT_BYTES] = proj.slots + disk_first(index, format);
        const uint8_t *source = raw + disk_head(index, format);
        if (format == SCENE_FORMAT) {
            for (unsigned i = 0; i < count; i++) {
                const uint8_t *slot = source + i * SCENE_COMPACT_SLOT;
                const uint32_t flags = compact_flags(slot + SCENE_PARAM_BYTES);
                memcpy(target[i], slot, SCENE_PARAM_BYTES);
                write16(target[i] + SLOT_POOL, (uint16_t)(flags & 0xfffu));
                memcpy(target[i] + SLOT_CAPTURE, slot + SCENE_PARAM_BYTES + 3u, SCENE_CAPTURE_USED);
                memset(target[i] + SLOT_CAPTURE + SCENE_CAPTURE_USED, 0, EN_SEQ_N - SCENE_CAPTURE_USED);
                target[i][SLOT_HAS_CAPTURE] = (uint8_t)(flags >> 12 & 1u);
                target[i][SLOT_VIEW] = (uint8_t)(flags >> 13 & 3u);
                target[i][SLOT_VARIANT] = (uint8_t)(flags >> 15 & 63u);   /* (0.15: six bits, ALGORITHM 1-64) */
            }
        } else if (record->schema == SCENE_PARAM_SCHEMA) {
            memcpy(target, source, count * PROJECT_SLOT_BYTES);
        } else {
            for (unsigned i = 0; i < count; i++) {
                const uint8_t *slot = source + i * disk_slot_bytes(format, record->schema);
                int16_t values[P_NPARAMS];
                if (scene_params_decode_version(values, slot, record->schema) || scene_params_encode(target[i], values))
                    return -1;
                memcpy(target[i] + SLOT_POOL, slot + SCENE_V1_PARAM_BYTES, PROJECT_SLOT_BYTES - SLOT_POOL);
            }
        }
        return 0;
    }
    const old_layout_t *layout = old_layout(record->format);
    if (!index) {
        const uint8_t *pool = raw + layout->pool;
        old_pars(proj.par, raw + OLD_PAR, layout->params);
        proj.pool = read16(pool);
        proj.leds = pool[2] > 2u ? 1u : pool[2];
        proj.piece = pool[3];
        proj.screen = (uint8_t)(pool[4] % 3u);
        proj.evbars = pool[5] > 4u ? 0u : pool[5];
        proj.light = raw[layout->trailer] > 2u ? 1u : raw[layout->trailer];
    }
    for (unsigned i = 0; i < LEGACY_SLOTS; i++) {
        const uint8_t *s = raw + layout->first_slot + i * layout->stride;
        slot_t decoded;
        old_pars(decoded.par, s, layout->params);
        s += 2 * layout->params;
        decoded.pool = read16(s);
        memcpy(decoded.pings, s + 2, LEGACY_CAPTURE);
        decoded.pings_ok = s[2 + LEGACY_CAPTURE];
        decoded.screen = s[3 + LEGACY_CAPTURE];
        const int scene = (int)(index * LEGACY_SLOTS + i);
        const uint32_t variant = record->format ? read32(raw + layout->trailer + 16 + i * 4) : 0;
        if (project_slot_put(scene, &decoded) || project_variant_set(scene, variant))
            return -1;
    }
    return 0;
}

static int disk_from_project(unsigned index, uint32_t gen)
{
    const unsigned first = disk_first(index, SCENE_FORMAT), count = disk_count(index, NPIECES, SCENE_FORMAT);
    const unsigned head = disk_head(index, SCENE_FORMAT);
    uint8_t *raw = stage.disk;
    memset(raw, 0, head);
    write32(raw, SCENE_DISK_MAGIC);
    write32(raw + 4, SCENE_FORMAT);
    write32(raw + DISK_GEN, gen);
    raw[DISK_SCHEMA] = SCENE_PARAM_SCHEMA;
    raw[DISK_INDEX] = (uint8_t)index;
    raw[DISK_RECORDS] = SCENE_BANKS;
    raw[DISK_FIRST] = (uint8_t)first;
    raw[DISK_COUNT] = (uint8_t)count;
    raw[DISK_TOTAL] = NPIECES;
    if (!index) {
        if (scene_params_encode(raw + DISK_PAR, proj.par)) return -1;
        raw[DISK_ACTIVE] = proj.piece;
        raw[DISK_LEDS] = proj.leds;
        raw[DISK_VIEW] = proj.screen;
        raw[DISK_EV_BARS] = proj.evbars;
        raw[DISK_LIGHT] = proj.light;
        write16(raw + DISK_POOL, proj.pool);
    }
    for (unsigned i = 0; i < count; i++) {
        const uint8_t *slot = proj.slots[first + i];
        uint8_t *dest = raw + head + i * SCENE_COMPACT_SLOT;
        const uint32_t flags = (uint32_t)read16(slot + SLOT_POOL)
             | (uint32_t)slot[SLOT_HAS_CAPTURE] << 12 | (uint32_t)slot[SLOT_VIEW] << 13
             | (uint32_t)slot[SLOT_VARIANT] << 15;
        memcpy(dest, slot, SCENE_PARAM_BYTES);
        dest[SCENE_PARAM_BYTES] = (uint8_t)flags;
        dest[SCENE_PARAM_BYTES + 1] = (uint8_t)(flags >> 8);
        dest[SCENE_PARAM_BYTES + 2] = (uint8_t)(flags >> 16);
        memcpy(dest + SCENE_PARAM_BYTES + 3u, slot + SLOT_CAPTURE, SCENE_CAPTURE_USED);
    }
    return (int)(head + count * SCENE_COMPACT_SLOT);
}

static int disk_same(const scene_record_t *a, const scene_record_t *b)
{
    return a->generation == b->generation && a->format == b->format &&
           a->schema == b->schema && a->total == b->total;
}
static int generation_after(uint32_t a, uint32_t b)
{
    return a && (!b || (a != b && a - b < 0x80000000u));
}
static int disk_newer(const scene_record_t *a, const scene_record_t *b)
{
    if (a->format && b->format)
        return generation_after(a->generation, b->generation);
    if (a->format || b->format)
        return a->format != 0;
    return a->generation > b->generation;  /* DRK1 orders by the storage header sequence */
}

int project_load(void)
{
    scene_record_t records[SCENE_BANKS][2] = {{{0}}};
    uint8_t valid[SCENE_BANKS][2] = {{0}};
    bank = bank_stale = 0;
    generation = 0;
    save_blocked = 0;
    memset(committed_copy, 1, sizeof committed_copy);
    pack_cache(stage.pack, plat_store_load(OBJ_PACK, stage.pack, sizeof stage.pack));
    project_defaults();
    for (unsigned index = 0; index < SCENE_BANKS; index++)
        for (unsigned copy = 0; copy < 2; copy++) {
            scene_record_t *record = &records[index][copy];
            const int read = disk_read(index, copy, record);
            if (read < 0)
                save_blocked = 1; /* An unreadable copy may belong to a newer complete generation. */
            if (read <= 0)
                continue;
            if (record->format && generation_after(record->generation, generation))
                generation = record->generation;    /* include abandoned partial writes */
            valid[index][copy] = (uint8_t)disk_check(index, record);
        }

    const unsigned newest = (unsigned)disk_newer(&records[0][1], &records[0][0]);
    int confirmed = 0;
    for (unsigned attempt = 0; attempt < 2; attempt++) {
        const unsigned root_copy = newest ^ attempt;
        const scene_record_t *root = &records[0][root_copy];
        const unsigned count = root->format ? SCENE_BANKS : 1u;
        uint8_t copies[SCENE_BANKS] = {(uint8_t)root_copy, 1, 1, 1};
        if (!valid[0][root_copy])
            continue;
        unsigned index;
        for (index = 1; index < count; index++) {
            unsigned copy;
            for (copy = 0; copy < 2; copy++)
                if (valid[index][copy] && disk_same(root, &records[index][copy]))
                    break;
            if (copy == 2)
                break;
            copies[index] = (uint8_t)copy;
        }
        if (index != count)
            continue;
        if (!confirmed) {
            memcpy(committed_copy, copies, sizeof copies);
            confirmed = 1;
        }
        for (index = 0; index < count; index++) {
            scene_record_t current;
            if (disk_read(index, copies[index], &current) <= 0 || !disk_same(root, &current) ||
                disk_apply(index, &current))
                break;
        }
        if (index == count)
            return 0;
        save_blocked = 1;  /* Keep confirmed copies safe until a clean scan, even if an older copy loads. */
        project_defaults();
    }
    return -1;
}
int project_save(void)
{
    if (save_blocked || proj.piece >= NPIECES || proj.leds > 2u || proj.evbars > 4u || proj.light > 2u || keep_scene(0))
        return -1;
    if (!++generation)
        ++generation;
    /* Retry the uncommitted copies; never erase any bank of the committed snapshot. */
    for (unsigned i = 1; i <= SCENE_BANKS; i++) {
        const unsigned index = i % SCENE_BANKS;
        const int n = disk_from_project(index, generation);
        if (n < 0 || plat_store_save_copy(scene_object[index], 1u - committed_copy[index], stage.disk, (uint32_t)n))
            return -1;
    }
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
    slot_t s;
    if (!project_slot_get(proj.piece, &s))
        take(&s);
}

void project_piece_reset(void)
{
    slot_t s;
    project_variant_set(proj.piece, 0);
    recipe(proj.piece, &s);
    s.screen = proj.screen;                      /* (the view stays as it is) */
    take(&s);
    proj.slots[proj.piece][SLOT_HAS_CAPTURE] = 0;  /* its loops are grown afresh */
}

static void project_generate_pattern(uint32_t seed, int keep_pattern)
{
    slot_t s;
    if ((keep_pattern && keep()) || project_slot_get(proj.piece, &s))
        return;
    seed %= 64u;                                 /* (0.15) 1-32 voicings, 33-64 the drone engines */
    if (!keep_pattern) {
        en_piece_variant(proj.piece, seed, s.par, &s.pool);
        for (int p = P_DACT; p <= P_DDRIFT; p++)
            s.par[p] = proj.par[p];
        for (unsigned p = SCENE_V1_PARAMS; p < P_NPARAMS; p++)
            s.par[p] = proj.par[p];
        s.par[P_LOCT] = proj.par[P_LOCT];
        s.par[P_GLIDE] = proj.par[P_GLIDE];
        s.par[P_VIB] = proj.par[P_VIB];
        s.par[P_ORN] = proj.par[P_ORN];
    }
    s.screen = proj.screen;
    project_variant_set(proj.piece, seed);
    take(&s);
    memcpy(s.par, proj.par, sizeof s.par);
    if (!keep_pattern) s.pings_ok = 0;
    project_slot_put(proj.piece, &s);
}

void project_generate(uint32_t seed) { project_generate_pattern(seed, 0); }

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

void project_activate(int transition, int seed)
{
    const uint8_t *s = proj.slots[proj.piece];
    pk_piece_t pk;
    int scene = proj.piece;
    bank_stale = 0;
    if (pack_piece(bank, proj.piece, &pk)) {     /* (packs) its air, before the parameters ask for it; its patches */
        pk_air(&pk);
        pk_patch(&pk);
        scene = -1;
    }
    en_scene_restore(scene, project_variant_get(proj.piece), proj.par, proj.pool,
                     s[SLOT_HAS_CAPTURE] ? s + SLOT_CAPTURE : 0, transition, seed);
}
void project_apply(void) { project_activate(EN_SCENE_APPLY, -1); }
