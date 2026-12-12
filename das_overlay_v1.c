#include "das_overlay_v1.h"

/* Short reads are legal. Never let a provider's invalid count advance a
 * pointer beyond the resident manifest buffer or overlay window. */
static int overlay_read_v1(int fd, kword_t *dst, unsigned int n)
{
    while (n != 0U) {
        unsigned int chunk = n > 128U ? 128U : n;
        int got = dsys_read_words(fd, dst, chunk);
        if (got <= 0 || (unsigned int)got > chunk)
            return -1;
        dst += (unsigned int)got;
        n -= (unsigned int)got;
    }
    return 0;
}

/* Non-cryptographic 36-bit integrity check, bound to the trusted resident
 * manifest. This catches accidental corruption, not hostile substitutions
 * engineered to collide. All arithmetic is explicitly modulo 2^36. */
static kword_t overlay_checksum_v1(const kword_t *p, unsigned int n)
{
    kword_t h = 1UL;
    while (n-- != 0U) {
        h = (((((h << 5U) | (h >> 31U)) & DAS_OVL_MASK_V1) ^
            *p++) + 010001UL) & DAS_OVL_MASK_V1;
    }
    return h;
}

#ifdef DAS_OVL_CHAIN_V32
static int overlay_layout_v1(const kword_t *m, kword_t *window,
    unsigned int capacity)
{
    unsigned int count, base;

    if (m == 0 || window == 0 || m[0] != DAS_OVL_MAGIC_V1)
        return -1;
    base = (unsigned int)(m[2] >> 18U);
    count = (unsigned int)(m[3] >> 18U);
    if (count == 0U || count > DAS_OVL_MAX_COUNT_V1 ||
        capacity == 0U || capacity != (m[2] & DAS_OVL_HALF_V1) ||
        base < 020U || base >= 040000U || capacity > 040000U - base ||
        base != ((kword_t)window & DAS_OVL_HALF_V1) ||
        (m[3] & DAS_OVL_HALF_V1) <=
            DAS_OVL_HEADER_V1 + count * DAS_OVL_RECORD_V1)
        return -1;
    return 0;
}

static int overlay_header_v1(int fd, const kword_t *m)
{
    kword_t h[DAS_OVL_HEADER_V1];
    unsigned int i;

    if (overlay_read_v1(fd, h, DAS_OVL_HEADER_V1) != 0)
        return -1;
    for (i = 0U; i < DAS_OVL_HEADER_V1; ++i)
        if (h[i] != m[i])
            return -1;
    return 0;
}

int das_overlay_open_chain_v32(struct das_overlay_v1 *s, kword_t *path,
    const kword_t *m, kword_t *window, unsigned int capacity,
    unsigned int tail)

{
    unsigned int total;
    int fd;

    if (s->busy || s->fd >= 0)
        return -1;
    s->active = 0U;
    s->manifest = m;
    s->window = window;
    if (overlay_layout_v1(m, window, capacity) != 0)
        return -1;
    total = (unsigned int)(m[3] & DAS_OVL_HALF_V1);
    if (tail > DAS_OVL_HALF_V1 - total)
        return -1;
    total += tail;
    s->total = total;
    s->origin = 0U;
    fd = dsys_open(path, SYS_O_RDONLY);
    if (fd < 0)
        return -1;
    if (overlay_header_v1(fd, m) != 0 ||
        dsys_seek(fd, 0UL, SYS_SEEK_END) != total)
        goto fail;
    s->fd = fd;
#ifdef DAS_OVL_STREAM_V2
    s->cursor = total;
#endif
    return 0;
fail:
    (void)dsys_close(fd);
    return -1;
}

int das_overlay_next_v32(struct das_overlay_v1 *s, const kword_t *m,
    kword_t *window, unsigned int capacity)
{
    unsigned int end;

    if (s->busy || s->fd < 0 || s->origin != 0U || !s->active ||
        overlay_layout_v1(m, window, capacity) != 0)
        return -1;
    end = (unsigned int)(s->manifest[3] & DAS_OVL_HALF_V1);
    if (s->cursor != end || end >= s->total ||
        (m[3] & DAS_OVL_HALF_V1) != s->total - end)
        return -1;
    /* The next header is already under the file cursor. On failure
     * retain the old window, but invalidate cursor knowledge. */
    s->cursor = (unsigned int)DAS_OVL_HALF_V1 + 1U;
    if (overlay_header_v1(s->fd, m) != 0)
        return -1;
    s->manifest = m;
    s->window = window;
    s->origin = end;
    s->cursor = DAS_OVL_HEADER_V1;
    s->active = 0U;
    return 0;
}
#else
int das_overlay_open_v1(struct das_overlay_v1 *s, kword_t *path,
    const kword_t *m, kword_t *window, unsigned int capacity)
{
    kword_t h[DAS_OVL_HEADER_V1];
    unsigned int i, count, base;
    int fd;

    if (s->busy || s->fd >= 0)
        return -1;
    s->active = 0U;
    s->manifest = m;
    s->window = window;
    if (m == 0 || window == 0 || m[0] != DAS_OVL_MAGIC_V1)
        return -1;
    base = (unsigned int)(m[2] >> 18U);
    count = (unsigned int)(m[3] >> 18U);
    if (count == 0U || count > DAS_OVL_MAX_COUNT_V1 ||
        capacity == 0U || capacity != (m[2] & DAS_OVL_HALF_V1) ||
        base < 020U || base >= 040000U || capacity > 040000U - base ||
        base != ((kword_t)window & DAS_OVL_HALF_V1) ||
        (m[3] & DAS_OVL_HALF_V1) <=
            DAS_OVL_HEADER_V1 + count * DAS_OVL_RECORD_V1)
        return -1;
    fd = dsys_open(path, SYS_O_RDONLY);
    if (fd < 0)
        return -1;
    if (overlay_read_v1(fd, h, DAS_OVL_HEADER_V1) != 0)
        goto fail;
    for (i = 0U; i < DAS_OVL_HEADER_V1; ++i)
        if (h[i] != m[i])
            goto fail;
    if (dsys_seek(fd, 0UL, SYS_SEEK_END) !=
            (m[3] & DAS_OVL_HALF_V1))
        goto fail;
    s->fd = fd;
#ifdef DAS_OVL_STREAM_V2
    s->cursor = (unsigned int)(m[3] & DAS_OVL_HALF_V1);
#endif
    return 0;
fail:
    (void)dsys_close(fd);
    return -1;
}

#endif

int das_overlay_close_v1(struct das_overlay_v1 *s)
{
    int fd;
    if (s->busy || s->fd < 0)
        return -1;
    fd = s->fd;
    s->fd = -1;
    s->active = 0U;
    return dsys_close(fd);
}

/* Check directory and extent before invalidating an existing image.
 * After invalidation stream directly into the one reserved window.
 * A failed load never leaves an executable overlay published. */
static int overlay_replace_v1(struct das_overlay_v1 *s, unsigned int id)
{
    const kword_t *m = s->manifest;
    const kword_t *r;
    kword_t disk[DAS_OVL_RECORD_V1];
    unsigned int count, total, pos, len, i;

    if (s->fd < 0)
        return -1;
    count = (unsigned int)(m[3] >> 18U);
    if (id >= count)
        return -1;
    if (s->active == id + 1U)
        return 0;
    pos = DAS_OVL_HEADER_V1 + id * DAS_OVL_RECORD_V1;
    r = m + pos;
    total = (unsigned int)(m[3] & DAS_OVL_HALF_V1);
    len = (unsigned int)r[1];
#ifdef DAS_OVL_STREAM_V2
    if (r[0] < DAS_OVL_HEADER_V1 + DAS_OVL_RECORD_V1 ||
#else
    if (r[0] < DAS_OVL_HEADER_V1 + count * DAS_OVL_RECORD_V1 ||
#endif
        r[0] >= total || r[1] == 0UL ||
        r[1] > (m[2] & DAS_OVL_HALF_V1) ||
        r[1] > total - r[0] || r[2] >= r[1])
        return -1;
#ifdef DAS_OVL_STREAM_V2
    /* Inline record precedes its payload. On a contiguous transition
     * the descriptor already points to the record; no seek needed.
     * Always recheck the record, even on a repeated child load.
     * A failed I/O invalidates cursor knowledge, not the old image
     * until destructive payload reading actually begins. */
    pos = (unsigned int)r[0] - DAS_OVL_RECORD_V1;
    i = s->cursor;
    s->cursor = (unsigned int)DAS_OVL_HALF_V1 + 1U;
#ifdef DAS_OVL_CHAIN_V32
    if (i != pos && dsys_seek(s->fd, (kword_t)(s->origin + pos),
            SYS_SEEK_SET) != s->origin + pos)
#else
    if (i != pos && dsys_seek(s->fd, (kword_t)pos, SYS_SEEK_SET) != pos)
#endif
        return -1;
    if (overlay_read_v1(s->fd, disk, DAS_OVL_RECORD_V1) != 0)
        return -1;
#else
    if (dsys_seek(s->fd, (kword_t)pos, SYS_SEEK_SET) != pos ||
        overlay_read_v1(s->fd, disk, DAS_OVL_RECORD_V1) != 0)
        return -1;
#endif
    for (i = 0U; i < DAS_OVL_RECORD_V1; ++i)
        if (disk[i] != r[i])
            return -1;
#ifndef DAS_OVL_STREAM_V2
    if (dsys_seek(s->fd, r[0], SYS_SEEK_SET) != r[0])
        return -1;
#endif
    s->active = 0U;
    if (overlay_read_v1(s->fd, s->window, len) != 0 ||
        overlay_checksum_v1(s->window, len) != r[3])
        return -1;
#ifdef DAS_OVL_STREAM_V2
    s->cursor = (unsigned int)r[0] + len;
#endif
    s->active = id + 1U;
    return 0;
}

static int overlay_load_v1(struct das_overlay_v1 *s, unsigned int id)
{
    if (s->busy)
        return -1;
    return overlay_replace_v1(s, id);
}

static int overlay_invoke_v1(struct das_overlay_v1 *s, unsigned int id,
    void *arg)
{
    int (*entry)(void *);
    const kword_t *r;

    r = s->manifest + DAS_OVL_HEADER_V1 + id * DAS_OVL_RECORD_V1;
    entry = (int (*)(void *))(s->window + (unsigned int)r[2]);
    return (*entry)(arg);
}

int das_overlay_call_v1(struct das_overlay_v1 *s, unsigned int id,
    void *arg, int *result)
{
    if (result == 0 || overlay_load_v1(s, id) != 0)
        return -1;
    s->busy = 1U;
    *result = overlay_invoke_v1(s, id, arg);
    s->busy = 0U;
    return 0;
}

int das_overlay_child_v1(struct das_overlay_v1 *s, unsigned int id,
    void *arg, int *result)
{
    unsigned int parent;
    int rc, value;

    if (s->busy != 1U || s->active == 0U || result == 0)
        return -1;
    parent = s->active - 1U;
    if (id == parent)
        return -1;
    s->busy = 2U;
    value = 0;
    rc = overlay_replace_v1(s, id);
    if (rc == 0)
        value = overlay_invoke_v1(s, id, arg);

    /* A live return PC still points into the parent's original image.
     * Even a failed child read may have overwritten that address. Never
     * return unless the original image is active and verified again. */
    if (overlay_replace_v1(s, parent) != 0) {
        (void)dsys_writechar(2, 'O');
        (void)dsys_writechar(2, 'V');
        (void)dsys_writechar(2, 'L');
        (void)dsys_writechar(2, '\n');
        for (;;)
            (void)dsys_exit(126);
    }
    s->busy = 1U;
    if (rc == 0)
        *result = value;
    return rc;
}
