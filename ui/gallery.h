/* The gallery: photos kept on the keychain. What the Галерея app sees (apps.c) and what the debug link fills (debug.c `pic`).
   The photos can go IN (from the panel, over the cable) and be deleted; nothing here reads one back out to a host: the only way
   a photo leaves the board is the screen. */
#pragma once
#include "galcodec.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* the app's side: pipsim and the web simulator have stand-ins (sim/gallery_sim.c) */
int gallery_count(void);                        /* the photos on the board */
int gallery_slot(int i);                        /* the i-th photo's slot, in slot order; -1 when out of range */
bool gallery_load(int slot, uint16_t *pixels);  /* the photo as GAL_W x GAL_W RGB565 into pixels (GAL_PIX_BYTES) */
void gallery_delete(int slot);                  /* gone from the list at once, the flash wiped in the background */

/* the board's side (firmware/main/gallery.c, used by the debug link only): 0 = ok */
int gallery_begin(int slot);                                            /* erase the slot for a new photo */
int gallery_write(int slot, uint32_t offset, const uint8_t *d, size_t n); /* a piece, anywhere inside the photo */
int gallery_end(int slot, uint32_t crc);                                /* check all of it against the panel's CRC-32, then publish it */
int gallery_json(char *out, size_t n);                                  /* {"max":52,"used":[0,3],"busy":[]} */
