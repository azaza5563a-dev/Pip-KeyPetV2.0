/* The owner's own touches on an eye style (see eyestyle.h): colours, sizes, catchlights. All zero = the style as it is. */
#pragma once
#include <stdint.h>

typedef struct {
    uint32_t eye_rgb, pupil_rgb; /* 0 = the style's own; else 0x1000000 | 0xRRGGBB. The pupil colour is the effect's ink where the pupil is hidden */
    uint8_t pupil_pct, size_pct; /* 0 = 100. The pupil's size (also a star's) 50..150, the eyes' size 70..120 */
    uint8_t glint;               /* 0 = the style's own, 1 = catchlights always, 2 = never */
} eye_opts_t;
