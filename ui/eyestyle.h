/* Eye styles: another look for the same eyes. Plain C, no LVGL, header only (nothing to add to the CMake lists).
   A style never touches the renderer (face.c): it only bends what pip.c has already put into each eye_t (the pupil's
   size and shape, the heart, the catchlights, the spiral) and picks the colour of the eye and of the pupil. Moods keep
   working: their pupil size, lids, tilt, tears and veins still apply, the style just redraws the pupil in its own way.
   Style 0 is the original Pip and must stay bit-for-bit what it was. */
#pragma once
#include "face.h"
#include <stdint.h>

enum { EYES_CLASSIC, EYES_ANIME, EYES_CAT, EYES_GOAT, EYES_HEARTS, EYES_HYPNO, EYES_ROBOT, EYES_BEADS, EYES_COUNT };

#define EYE_RGB565(r, g, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))

typedef struct {
    const char *id;       /* for the debug page and the log */
    uint8_t eye[3];       /* the colour of the eye (multiplied by the mood's tint), 255 = as it was */
    uint16_t pupil;       /* the colour of the pupil */
    float pw_mul, pw_add; /* pupil size = mood's * mul + add, ball units, then clamped */
    float ph_mul, ph_add;
    float square;         /* -1: the mood decides; else forced 0 (round) .. 1 (square) */
    float heart;          /* 0: the mood decides; 1: always hearts */
    float glint;          /* 0: the mood decides; else at least this much catchlight */
    float spiral;         /* 0: none; else a hypnotic spiral (not for a heart: love stays love) */
} eye_style_t;

static const eye_style_t eye_styles[EYES_COUNT] = {
    [EYES_CLASSIC] = {"classic", {255, 255, 255}, 0x18C3, 1, 0, 1, 0, -1, 0, 0, 0},
    /* big blue irises with two catchlights, the white around them */
    [EYES_ANIME]   = {"anime", {255, 255, 255}, EYE_RGB565(0x2F, 0x6B, 0xFF), 1.2f, 0.22f, 1.2f, 0.26f, 0, 0, 1, 0},
    /* yellow-green eyes, a thin upright slit */
    [EYES_CAT]     = {"cat", {0xD6, 0xF2, 0x3A}, 0x18C3, 0.3f, 0, 2.0f, 0, 0, 0, 0, 0},
    /* amber eyes, a wide flat rectangle */
    [EYES_GOAT]    = {"goat", {0xFF, 0xB9, 0x2E}, 0x18C3, 1.8f, 0, 0.42f, 0, 1, 0, 0, 0},
    /* the pupils are hearts all the time */
    [EYES_HEARTS]  = {"hearts", {255, 255, 255}, 0x18C3, 1.3f, 0.06f, 1.3f, 0.06f, -1, 1, 0, 0},
    /* a spiral turns in each eye */
    [EYES_HYPNO]   = {"hypno", {255, 255, 255}, EYE_RGB565(0x5B, 0x2A, 0x9E), 1.0f, 0.3f, 1.0f, 0.3f, 0, 0, 0, 1},
    /* cyan screens with a dark square */
    [EYES_ROBOT]   = {"robot", {0x3D, 0xE6, 0xFF}, 0x18C3, 1.2f, 0.12f, 1.2f, 0.1f, 1, 0, 0, 0},
    /* the whole eye is a dark glossy bead with two highlights */
    [EYES_BEADS]   = {"beads", {0x30, 0x34, 0x40}, 0x0841, 0, 1.25f, 0, 1.25f, 0, 0, 1, 0},
};

static inline const char *eyestyle_id(int style)
{
    return style >= 0 && style < EYES_COUNT ? eye_styles[style].id : "?";
}

static inline float eyestyle_clamp(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

/* Call every frame after the two eyes are filled from the mood. r, g, b: the white of the eye as the mood tints it. */
static inline void eyestyle_apply(int style, face_t *f, uint8_t r, uint8_t g, uint8_t b)
{
    if (style < 0 || style >= EYES_COUNT) style = EYES_CLASSIC;
    const eye_style_t *st = &eye_styles[style];
    f->color = EYE_RGB565((r * st->eye[0] + 127) / 255, (g * st->eye[1] + 127) / 255, (b * st->eye[2] + 127) / 255);
    f->pupil_color = st->pupil;
    if (style == EYES_CLASSIC) return;
    for (int i = 0; i < 2; i++) {
        eye_t *e = &f->eye[i];
        e->pw = eyestyle_clamp(e->pw * st->pw_mul + st->pw_add, 0.06f, 1.25f);
        e->ph = eyestyle_clamp(e->ph * st->ph_mul + st->ph_add, 0.06f, 1.25f);
        if (st->square >= 0) e->square = st->square;
        if (st->heart > e->heart) e->heart = st->heart;
        if (st->glint > e->glint) e->glint = st->glint;
        if (st->spiral > 0 && e->heart < 0.5f) e->spiral = st->spiral;
    }
}
