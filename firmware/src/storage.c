/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * X0X / AMB-1: object map changed (see below). */
/* Persistent storage on the SPI NOR.
 *
 * Every object has an A/B sector pair. A save goes to the copy that is not
 * the current one: erase the sector, program the payload (from offset 256),
 * then the 32-byte header at offset 0 last. The header is the commit record;
 * on load the valid copy with the highest seq wins, so a torn write leaves
 * the previous copy in charge.
 *
 * Flash access goes through three hooks (also used by the host test):
 *   st_read(off, dst, n)   st_erase(off)   st_prog(off, src, n)
 */
#define ST_MAGIC 0x30583058u                   /* "X0X0": never mistaken for a Felucca object */
#define ST_SECTOR 4096u
#define ST_PAYLOAD_OFF 256u
#define ST_PAYLOAD_MAX (ST_SECTOR - ST_PAYLOAD_OFF)

/* flash map, AMB-1 (plat.h OBJ_*): the project at 0xFC000 (Felucca's FL_GLOB), the panel calibration at
 * 0xDC000 (Felucca's user-preset area). Nothing above 0xDFFFF: 0xE0000.. is the update loader's
 * staging area. The magic is X0X's, so a project is told apart by its own magic (project.c). */
typedef struct {
    uint32_t magic;
    uint16_t type, slot;
    uint32_t seq, len, crc, rsv[2];
    uint32_t hcrc;
} st_hdr_t;

static int st_read(uint32_t off, void *dst, uint32_t n);
static int st_erase(uint32_t off);
static int st_prog(uint32_t off, const void *src, uint32_t n);

static uint32_t st_crc_update(uint32_t c, const void *p, uint32_t n)   /* zlib CRC-32, 4 bits per step */
{
    static const uint32_t T[16] = {
        0x00000000u, 0x1DB71064u, 0x3B6E20C8u, 0x26D930ACu, 0x76DC4190u, 0x6B6B51F4u, 0x4DB26158u, 0x5005713Cu,
        0xEDB88320u, 0xF00F9344u, 0xD6D6A3E8u, 0xCB61B38Cu, 0x9B64C2B0u, 0x86D3D2D4u, 0xA00AE278u, 0xBDBDF21Cu};
    const uint8_t *b = p;
    while (n--) {
        c ^= *b++;
        c = (c >> 4) ^ T[c & 15u];
        c = (c >> 4) ^ T[c & 15u];
    }
    return c;
}

static uint32_t st_crc32(const void *p, uint32_t n)
{
    return ~st_crc_update(0xFFFFFFFFu, p, n);
}

static uint32_t st_sector(uint32_t obj, uint32_t copy)  /* flash offset of copy A (0) / B (1) */
{
    if (obj >= OBJ_SCENE1 && obj <= OBJ_SCENE3)
        return (obj == OBJ_SCENE3 ? 0xDE000u : 0x9B000u + (obj - OBJ_SCENE1) * 2u * ST_SECTOR) + copy * ST_SECTOR;
    return (obj == OBJ_PANEL ? 0xDC000u : obj == OBJ_PACK ? 0x97000u : obj == OBJ_PROJ_B ? 0x99000u : 0xFC000u) +
           copy * ST_SECTOR;
}

/* Flash reads and writes use a single aligned page of scratch RAM. */
static uint8_t st_page[256] __attribute__((aligned(4)));

static int st_head(uint32_t obj, uint32_t copy, st_hdr_t *h)   /* commit record valid: 0 */
{
    if (obj >= OBJ_NOBJ)
        return -1;
    if (st_read(st_sector(obj, copy), h, sizeof *h))
        return PLAT_STORE_READ_ERROR;
    if (h->magic != ST_MAGIC || h->type != obj || h->len > ST_PAYLOAD_MAX ||
        h->hcrc != st_crc32(h, sizeof *h - 4u))
        return -1;
    return 0;
}

static int st_body(uint32_t obj, uint32_t copy, const st_hdr_t *h)
{
    const uint32_t base = st_sector(obj, copy) + ST_PAYLOAD_OFF;
    uint32_t crc = 0xFFFFFFFFu;
    for (uint32_t off = 0; off < h->len; off += sizeof st_page) {
        const uint32_t n = h->len - off > sizeof st_page ? sizeof st_page : h->len - off;
        if (st_read(base + off, st_page, n))
            return PLAT_STORE_READ_ERROR;
        crc = st_crc_update(crc, st_page, n);
    }
    return ~crc == h->crc ? 0 : -1;
}

/* The current copy is the valid one with the highest sequence (A on a tie). */
static int st_current(uint32_t obj, st_hdr_t *h)
{
    st_hdr_t a, b;
    int va = st_head(obj, 0, &a) == 0, vb = st_head(obj, 1, &b) == 0;
    if (vb && (!va || b.seq > a.seq)) {
        if (st_body(obj, 1, &b) == 0) {
            *h = b;
            return 1;
        }
        vb = 0;
    }
    if (va && st_body(obj, 0, &a) == 0) {
        *h = a;
        return 0;
    }
    if (vb && st_body(obj, 1, &b) == 0) {
        *h = b;
        return 1;
    }
    return -1;
}

/* load object into dst (up to max bytes); returns the length, or -1 */
static int st_load(uint32_t obj, void *dst, uint32_t max)
{
    st_hdr_t h;
    const int copy = st_current(obj, &h);
    if (copy < 0) return -1;
    if (h.len > max) h.len = max;
    if (h.len && st_read(st_sector(obj, (uint32_t)copy) + ST_PAYLOAD_OFF, dst, h.len))
        return PLAT_STORE_READ_ERROR;
    return (int)h.len;
}

/* Explicit copies let a multi-object transaction preserve its committed generation. */
static int st_load_copy(uint32_t obj, uint32_t copy, void *dst, uint32_t max, uint32_t *seq)
{
    st_hdr_t h;
    if (copy > 1u) return -1;
    const int head = st_head(obj, copy, &h);
    if (head) return head;
    if (h.len > max) return -1;
    const int body = st_body(obj, copy, &h);
    if (body) return body;
    if (h.len && st_read(st_sector(obj, copy) + ST_PAYLOAD_OFF, dst, h.len))
        return PLAT_STORE_READ_ERROR;
    *seq = h.seq;
    return (int)h.len;
}

static int st_save_copy(uint32_t obj, uint32_t copy, const void *src, uint32_t len)
{
    uint32_t seq, base, off;
    int cur, rc;
    st_hdr_t h;
    if (obj >= OBJ_NOBJ || copy > 1u || len > ST_PAYLOAD_MAX)
        return -1;
    cur = st_current(obj, &h);
    seq = cur < 0 ? 0u : h.seq;
    base = st_sector(obj, copy);
    if ((rc = st_erase(base)) != 0)
        return rc;
    uint32_t crc = 0xFFFFFFFFu;
    for (off = 0; off < len; off += sizeof st_page) {
        const uint32_t n = len - off > sizeof st_page ? sizeof st_page : len - off;
        for (uint32_t i = 0; i < n; i++) st_page[i] = ((const uint8_t *)src)[off + i];
        crc = st_crc_update(crc, st_page, n);
        if ((rc = st_prog(base + ST_PAYLOAD_OFF + off, st_page, n)) != 0)
            return rc;
    }
    h.magic = ST_MAGIC;
    h.type = (uint16_t)obj;
    h.slot = (uint16_t)copy;
    h.seq = seq + 1u;
    h.len = len;
    h.crc = ~crc;
    h.rsv[0] = h.rsv[1] = 0xFFFFFFFFu;
    h.hcrc = st_crc32(&h, sizeof h - 4u);
    if ((rc = st_prog(base, &h, sizeof h)) != 0)       /* the commit record, last */
        return rc;
    {   /* read back: a write-protected or failing part must not report SAVED */
        st_hdr_t chk;
        uint32_t c = copy;
        if (st_head(obj, c, &chk) || chk.seq != h.seq || st_body(obj, c, &chk))
            return -7;
    }
    return 0;
}

static int st_save(uint32_t obj, const void *src, uint32_t len)
{
    st_hdr_t h;
    int cur = st_current(obj, &h);
    return st_save_copy(obj, cur == 0 ? 1u : 0u, src, len);
}
