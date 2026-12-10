/* The gallery's storage layout and the two codecs its upload needs: plain C, nothing from the board (sim/gal_test.c checks them).
   Photos live in the "storage" partition of the keychain, from 1 MB on (the mood history and the battery log have the first 80 KB).
   A slot is 448 KB: one 4 KB header sector (written last, only when the upload checked out), then 466 x 466 RGB565. */
#pragma once
#include <stddef.h>
#include <stdint.h>

#define GAL_W 466
#define GAL_PIX_BYTES (GAL_W * GAL_W * 2) /* 434 312 */
#define GAL_BASE 0x100000u
#define GAL_SLOT 0x70000u
#define GAL_HDR 0x1000u
#define GAL_MAX 52 /* (0x17E0000 - 1 MB) / 448 KB: what the partition holds */

_Static_assert(GAL_HDR + GAL_PIX_BYTES <= GAL_SLOT, "a photo must fit its slot");
_Static_assert(GAL_SLOT % 4096 == 0 && GAL_BASE % 4096 == 0, "slots are made of whole flash sectors");

static inline int gal_b64_val(int c)
{
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    return c == '+' ? 62 : c == '/' ? 63 : -1;
}

/* Standard base64 (with padding) to bytes: the number of bytes, or -1 for bad text or too little room. */
static inline long gal_b64_decode(const char *s, uint8_t *out, size_t cap)
{
    size_t n = 0, len = 0;
    while (s[len]) len++;
    if (len % 4) return -1;
    for (size_t i = 0; i < len; i += 4) {
        int v[4], pad = 0;
        for (int k = 0; k < 4; k++) {
            if (s[i + k] == '=' && i + 4 == len && k >= 2) { v[k] = 0, pad++; continue; }
            if (pad || (v[k] = gal_b64_val((unsigned char)s[i + k])) < 0) return -1;
        }
        uint32_t w = (uint32_t)v[0] << 18 | (uint32_t)v[1] << 12 | (uint32_t)v[2] << 6 | (uint32_t)v[3];
        int take = 3 - pad;
        if (n + (size_t)take > cap) return -1;
        out[n++] = (uint8_t)(w >> 16);
        if (take > 1) out[n++] = (uint8_t)(w >> 8);
        if (take > 2) out[n++] = (uint8_t)w;
    }
    return (long)n;
}

/* CRC-32 as zlib and the panel's JavaScript compute it; chain it by passing the last result back in. */
static inline uint32_t gal_crc32(uint32_t crc, const uint8_t *p, size_t n)
{
    crc = ~crc;
    while (n--) {
        crc ^= *p++;
        for (int k = 0; k < 8; k++) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

/* Zooming the gallery's photo: zoom100 is 100 (the whole photo), 200 (2x), 300 (3x); (ox, oy) is the window's top-left corner in photo pixels.
   The window is ceil(466 * 100 / zoom100) photo pixels wide, so the last screen column still lands inside the photo. */
static inline int gal_view_size(int zoom100) { return (GAL_W * 100 + zoom100 - 1) / zoom100; }

static inline void gal_view_clamp(int zoom100, int *ox, int *oy)
{
    int m = GAL_W - gal_view_size(zoom100);
    *ox = *ox < 0 ? 0 : *ox > m ? m : *ox;
    *oy = *oy < 0 ? 0 : *oy > m ? m : *oy;
}

/* The screen's GAL_W x GAL_W RGB565 from the photo src: each photo pixel becomes a block (nearest neighbour). Clamp (ox, oy) first. */
static inline void gal_view_render(const uint16_t *src, uint16_t *dst, int zoom100, int ox, int oy)
{
    int16_t col[GAL_W];
    for (int x = 0; x < GAL_W; x++) col[x] = (int16_t)(ox + x * 100 / zoom100);
    for (int y = 0; y < GAL_W; y++) {
        const uint16_t *r = src + (size_t)(oy + y * 100 / zoom100) * GAL_W;
        uint16_t *d = dst + (size_t)y * GAL_W;
        for (int x = 0; x < GAL_W; x++) d[x] = r[col[x]];
    }
}
