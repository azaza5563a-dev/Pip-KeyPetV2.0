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
