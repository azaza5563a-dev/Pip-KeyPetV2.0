/* Stand-in for the keychain's photo storage (firmware/main/gallery.c): four made-up photos in slots 0, 2, 3 and 5,
   each a different colour field with a white disc, so a step or a delete shows in the picture. */
#include "gallery.h"

static int slots[GAL_MAX] = {0, 2, 3, 5};
static int n = 4;

int gallery_count(void) { return n; }

int gallery_slot(int i) { return i >= 0 && i < n ? slots[i] : -1; }

bool gallery_load(int slot, uint16_t *px)
{
    for (int y = 0; y < GAL_W; y++)
        for (int x = 0; x < GAL_W; x++) {
            int dx = x - 233 + (slot - 2) * 30, dy = y - 233;
            int r = x * 255 / (GAL_W - 1), g = y * 255 / (GAL_W - 1), b = (slot * 50 + 40) & 255;
            if (dx * dx + dy * dy < 70 * 70) r = g = b = 255;
            px[y * GAL_W + x] = (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
        }
    return true;
}

void gallery_delete(int slot)
{
    for (int i = 0; i < n; i++)
        if (slots[i] == slot) {
            for (int k = i; k + 1 < n; k++) slots[k] = slots[k + 1];
            n--;
            return;
        }
}
