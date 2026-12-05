/* The gallery's storage on the board (ui/gallery.h). Photos sit in the "storage" partition from 1 MB on, in 448 KB slots
   (ui/galcodec.h): a 4 KB header sector, written last and only when the upload's CRC-32 checked out, then 466 x 466 RGB565.
   A photo goes in over the debug link (debug.c `pic`) and out through the screen only: nothing here reads one back to a host. */
#include "gallery.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_partition.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TAG "gallery"

typedef struct {
    char magic[4]; /* "PIC1" */
    uint16_t w, h;
    uint32_t bytes, crc;
} hdr_t;

static const esp_partition_t *part;
static volatile uint64_t busy; /* a bit per slot: being erased for an upload, or wiped after a delete */
static int up_slot = -1;       /* the slot an upload is filling, and how much of it has arrived */
static uint32_t up_got;

static bool ready(void)
{
    if (!part) part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, "storage");
    return part && part->size >= GAL_BASE + GAL_SLOT;
}

static int slots(void)
{
    if (!ready()) return 0;
    uint32_t n = (part->size - GAL_BASE) / GAL_SLOT;
    return n > GAL_MAX ? GAL_MAX : (int)n;
}

static size_t at(int s) { return GAL_BASE + (size_t)s * GAL_SLOT; }

static bool used(int s)
{
    hdr_t h;
    if (s < 0 || s >= slots() || (busy >> s & 1)) return false;
    if (esp_partition_read(part, at(s), &h, sizeof h) != ESP_OK) return false;
    return !memcmp(h.magic, "PIC1", 4) && h.w == GAL_W && h.h == GAL_W && h.bytes == GAL_PIX_BYTES;
}

int gallery_count(void)
{
    int n = 0;
    for (int s = 0; s < slots(); s++) n += used(s);
    return n;
}

int gallery_slot(int i)
{
    for (int s = 0; s < slots(); s++)
        if (used(s) && i-- == 0) return s;
    return -1;
}

bool gallery_load(int slot, uint16_t *pixels)
{
    if (!used(slot)) return false;
    return esp_partition_read(part, at(slot) + GAL_HDR, pixels, GAL_PIX_BYTES) == ESP_OK;
}

static void wipe_task(void *arg)
{
    int s = (int)(intptr_t)arg;
    esp_partition_erase_range(part, at(s) + GAL_HDR, GAL_SLOT - GAL_HDR); /* the photo's pixels, not just its name tag */
    busy &= ~(1ull << s);
    vTaskDelete(NULL);
}

void gallery_delete(int slot)
{
    if (slot < 0 || slot >= slots() || (busy >> slot & 1)) return;
    esp_partition_erase_range(part, at(slot), GAL_HDR); /* gone from every list at once */
    busy |= 1ull << slot;
    if (xTaskCreate(wipe_task, "wipe", 4096, (void *)(intptr_t)slot, 3, NULL) != pdPASS) wipe_task((void *)(intptr_t)slot);
}

int gallery_begin(int slot)
{
    if (slot < 0 || slot >= slots()) return -1;
    if (busy >> slot & 1) return -2;
    busy |= 1ull << slot;
    esp_err_t e = esp_partition_erase_range(part, at(slot), GAL_SLOT);
    busy &= ~(1ull << slot);
    if (e != ESP_OK) return -3;
    up_slot = slot, up_got = 0;
    return 0;
}

int gallery_write(int slot, uint32_t offset, const uint8_t *d, size_t n)
{
    if (slot != up_slot || slot < 0 || (size_t)offset + n > GAL_PIX_BYTES) return -1;
    if (esp_partition_write(part, at(slot) + GAL_HDR + offset, d, n) != ESP_OK) return -2;
    up_got += (uint32_t)n;
    return 0;
}

int gallery_end(int slot, uint32_t crc)
{
    if (slot != up_slot || slot < 0 || up_got != GAL_PIX_BYTES) return -1;
    up_slot = -1;
    uint8_t *blk = heap_caps_malloc(4096, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (!blk) return -2;
    uint32_t sum = 0;
    for (size_t o = 0; o < GAL_PIX_BYTES; o += 4096) { /* read back what actually landed in the flash, to check it, nowhere else */
        size_t n = GAL_PIX_BYTES - o < 4096 ? GAL_PIX_BYTES - o : 4096;
        if (esp_partition_read(part, at(slot) + GAL_HDR + o, blk, n) != ESP_OK) { free(blk); return -3; }
        sum = gal_crc32(sum, blk, n);
    }
    free(blk);
    if (sum != crc) {
        ESP_LOGW(TAG, "slot %d: CRC %08x, the panel said %08x", slot, (unsigned)sum, (unsigned)crc);
        return -4;
    }
    hdr_t h = {.magic = {'P', 'I', 'C', '1'}, .w = GAL_W, .h = GAL_W, .bytes = GAL_PIX_BYTES, .crc = sum};
    return esp_partition_write(part, at(slot), &h, sizeof h) == ESP_OK ? 0 : -5;
}

int gallery_json(char *out, size_t n)
{
    int k = snprintf(out, n, "{\"max\":%d,\"used\":[", slots()), c = 0;
    for (int s = 0; s < slots() && k < (int)n - 8; s++)
        if (used(s)) k += snprintf(out + k, n - (size_t)k, "%s%d", c++ ? "," : "", s);
    k += snprintf(out + k, n - (size_t)k, "],\"busy\":[");
    c = 0;
    for (int s = 0; s < slots() && k < (int)n - 8; s++)
        if (busy >> s & 1) k += snprintf(out + k, n - (size_t)k, "%s%d", c++ ? "," : "", s);
    return k + snprintf(out + k, n - (size_t)k, "]}");
}
