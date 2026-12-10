/* The gallery's codecs and storage layout (ui/galcodec.h). Run by sim/check.py. */
#include "galcodec.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(c, msg) do { if (!(c)) { fprintf(stderr, "FAIL: %s\n", msg); exit(1); } } while (0)

int main(void)
{
    uint8_t b[8];
    CHECK(gal_b64_decode("TWFu", b, sizeof b) == 3 && !memcmp(b, "Man", 3), "three bytes");
    CHECK(gal_b64_decode("TWE=", b, sizeof b) == 2 && !memcmp(b, "Ma", 2), "two bytes, one pad");
    CHECK(gal_b64_decode("TQ==", b, sizeof b) == 1 && b[0] == 'M', "one byte, two pads");
    CHECK(gal_b64_decode("", b, sizeof b) == 0, "empty");
    CHECK(gal_b64_decode("//79", b, sizeof b) == 3 && b[0] == 0xFF && b[1] == 0xFE && b[2] == 0xFD, "the + and / digits");
    CHECK(gal_b64_decode("+/+/", b, sizeof b) == 3 && b[0] == 0xFB && b[1] == 0xFF && b[2] == 0xBF, "the + and / digits again");
    CHECK(gal_b64_decode("TWF", b, sizeof b) == -1, "length not a multiple of 4");
    CHECK(gal_b64_decode("TW!u", b, sizeof b) == -1, "a stray character");
    CHECK(gal_b64_decode("T===", b, sizeof b) == -1, "three pads");
    CHECK(gal_b64_decode("TQ==TWFu", b, sizeof b) == -1, "padding in the middle");
    CHECK(gal_b64_decode("TWFuTWFu", b, 5) == -1, "no room");
    CHECK(gal_b64_decode("TWFuTWFu", b, 6) == 6 && !memcmp(b, "ManMan", 6), "exactly enough room");

    /* a 360-byte piece, the size the panel sends, round-trips */
    static const char *abc = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    uint8_t src[360], back[400];
    char enc[490];
    for (int i = 0; i < 360; i++) src[i] = (uint8_t)(i * 7 + 3);
    for (int i = 0, o = 0; i < 360; i += 3) {
        uint32_t w = (uint32_t)src[i] << 16 | (uint32_t)src[i + 1] << 8 | src[i + 2];
        enc[o++] = abc[w >> 18 & 63], enc[o++] = abc[w >> 12 & 63], enc[o++] = abc[w >> 6 & 63], enc[o++] = abc[w & 63];
        enc[o] = 0;
    }
    CHECK(strlen(enc) == 480 && gal_b64_decode(enc, back, sizeof back) == 360 && !memcmp(src, back, 360), "a 360-byte piece");

    CHECK(gal_crc32(0, (const uint8_t *)"123456789", 9) == 0xCBF43926u, "the CRC-32 check value");
    CHECK(gal_crc32(0, (const uint8_t *)"", 0) == 0, "CRC of nothing");
    uint32_t whole = gal_crc32(0, (const uint8_t *)"123456789", 9);
    uint32_t split = gal_crc32(gal_crc32(0, (const uint8_t *)"1234", 4), (const uint8_t *)"56789", 5);
    CHECK(whole == split, "the CRC chains across pieces");


    /* the zoom: the whole photo is the photo; 2x doubles each pixel; the window never leaves the photo (built with the address sanitizer) */
    uint16_t *ph = malloc(GAL_PIX_BYTES), *dst = malloc(GAL_PIX_BYTES);
    for (int i = 0; i < GAL_W * GAL_W; i++) ph[i] = (uint16_t)(i * 7 + 1);
    gal_view_render(ph, dst, 100, 0, 0);
    CHECK(!memcmp(ph, dst, GAL_PIX_BYTES), "zoom 1x is the photo itself");
    gal_view_render(ph, dst, 200, 0, 0);
    CHECK(dst[0] == ph[0] && dst[1] == ph[0] && dst[2] == ph[1] && dst[GAL_W] == ph[0] && dst[2 * GAL_W + 2] == ph[GAL_W + 1], "zoom 2x doubles every pixel");
    int ox = 10000, oy = -5;
    gal_view_clamp(200, &ox, &oy);
    CHECK(ox == GAL_W - 233 && oy == 0, "the window is clamped to the photo");
    CHECK(gal_view_size(100) == GAL_W && gal_view_size(200) == 233 && gal_view_size(300) == 156, "window sizes");
    static const int zooms[] = {100, 150, 200, 250, 300, 400};
    for (size_t z = 0; z < sizeof zooms / sizeof *zooms; z++)
        for (int k = 0; k < 4; k++) {
            int cx = k & 1 ? 100000 : -100000, cy = k & 2 ? 100000 : -100000;
            gal_view_clamp(zooms[z], &cx, &cy);
            gal_view_render(ph, dst, zooms[z], cx, cy); /* an out-of-range read here is caught by the sanitizer */
        }
    CHECK(dst[GAL_W * GAL_W - 1] == ph[GAL_W * GAL_W - 1], "the far corner at the largest zoom is the photo's last pixel");
    free(ph);
    free(dst);
    CHECK(GAL_PIX_BYTES == 434312, "a photo's size");
    CHECK((0x17E0000u - GAL_BASE) / GAL_SLOT == GAL_MAX, "52 photos fit the storage partition");
    puts("gal_test ok");
    return 0;
}
