/* Eye styles: another look for the same eyes. Plain C, no LVGL, header only (the table is checked by sim/face_test.c).
   A style bends what pip.c has already put into each eye_t (the pupil's size and shape, the catchlights), picks the colour of the eye
   and of the pupil, and may switch on an effect the renderer stamps over the finished eyes (face.h face_fx_t: a spiral, a star, drips).
   Moods keep working: their lids, tilt, tears and veins still apply. Style 0 is the original Pip and must stay bit-for-bit what it was.
   eye_opts_t are the owner's own touches on top of any style: colours, sizes, catchlights. All zero = the style as it is. */
#pragma once
#include "eyeopts.h"
#include "face.h"
#include <math.h>
#include <stdint.h>

/* New ones go at the END: the number is what the keychain stores and the panel sends. */
enum { EYES_CLASSIC, EYES_ANIME, EYES_CAT, EYES_GOAT, EYES_HEARTS, EYES_HYPNO, EYES_ROBOT, EYES_BEADS,
       EYES_RAINBOW, EYES_EMERALD, EYES_ICE, EYES_GOLD, EYES_NEGATIVE, EYES_GALAXY,
       EYES_ANGRY, EYES_SWIRL, EYES_SPARKLE, EYES_SHINE, EYES_MELT, EYES_STAR, EYES_GLITCH, EYES_COUNT };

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
    uint8_t fx;           /* FX_*: an effect stamped over the eyes */
    uint16_t ink;         /* the effect's colour */
    uint8_t hide;         /* the pupil is drawn in the eye's own colour (the effect is the pupil, or there is none) */
    uint8_t angry;        /* always the brows of an angry mood, whatever the mood */
} eye_style_t;


static const eye_style_t eye_styles[EYES_COUNT] = {
    [EYES_CLASSIC]  = {.id = "classic", .eye = {255, 255, 255}, .pupil = 0x18C3, .pw_mul = 1, .ph_mul = 1, .square = -1},
    /* big blue irises with two catchlights, the white around them */
    [EYES_ANIME]    = {.id = "anime", .eye = {255, 255, 255}, .pupil = EYE_RGB565(0x2F, 0x6B, 0xFF), .pw_mul = 1.2f, .pw_add = 0.22f, .ph_mul = 1.2f, .ph_add = 0.26f, .glint = 1},
    /* yellow-green eyes, a thin upright slit */
    [EYES_CAT]      = {.id = "cat", .eye = {0xD6, 0xF2, 0x3A}, .pupil = 0x18C3, .pw_mul = 0.3f, .ph_mul = 2.0f},
    /* amber eyes, a wide flat rectangle */
    [EYES_GOAT]     = {.id = "goat", .eye = {0xFF, 0xB9, 0x2E}, .pupil = 0x18C3, .pw_mul = 1.8f, .ph_mul = 0.42f, .square = 1},
    /* the pupils are hearts all the time */
    [EYES_HEARTS]   = {.id = "hearts", .eye = {255, 255, 255}, .pupil = 0x18C3, .pw_mul = 1.3f, .pw_add = 0.06f, .ph_mul = 1.3f, .ph_add = 0.06f, .square = -1, .heart = 1},
    /* a purple spiral turns in each white eye (an effect: cheap, unlike a spiral pupil) */
    [EYES_HYPNO]    = {.id = "hypno", .eye = {255, 255, 255}, .pupil = 0x18C3, .pw_mul = 1, .ph_mul = 1, .square = -1, .fx = FX_SPIRAL, .ink = EYE_RGB565(0x5B, 0x2A, 0x9E), .hide = 1},
    /* cyan screens with a dark square */
    [EYES_ROBOT]    = {.id = "robot", .eye = {0x3D, 0xE6, 0xFF}, .pupil = 0x18C3, .pw_mul = 1.2f, .pw_add = 0.12f, .ph_mul = 1.2f, .ph_add = 0.1f, .square = 1},
    /* the whole eye is a dark glossy bead with two highlights */
    [EYES_BEADS]    = {.id = "beads", .eye = {0x30, 0x34, 0x40}, .pupil = 0x0841, .pw_add = 1.25f, .ph_add = 1.25f, .square = 0, .glint = 1},
    /* big irises with catchlights whose colour wanders round the whole wheel (eyestyle_apply sets it from the time) */
    [EYES_RAINBOW]  = {.id = "rainbow", .eye = {255, 255, 255}, .pupil = 0x0000, .pw_mul = 1.2f, .pw_add = 0.22f, .ph_mul = 1.2f, .ph_add = 0.26f, .square = 0, .glint = 1},
    /* big emerald-green irises with two catchlights */
    [EYES_EMERALD]  = {.id = "emerald", .eye = {255, 255, 255}, .pupil = EYE_RGB565(0x14, 0xC8, 0x6A), .pw_mul = 1.2f, .pw_add = 0.22f, .ph_mul = 1.2f, .ph_add = 0.26f, .square = 0, .glint = 1},
    /* pale ice-blue eyes, small deep-blue pupils */
    [EYES_ICE]      = {.id = "ice", .eye = {0xBF, 0xE9, 0xFF}, .pupil = EYE_RGB565(0x1B, 0x3A, 0x6B), .pw_mul = 0.75f, .ph_mul = 0.75f, .square = 0},
    /* gold eyes, round dark pupils, a glint */
    [EYES_GOLD]     = {.id = "gold", .eye = {0xFF, 0xD2, 0x4A}, .pupil = 0x18C3, .pw_mul = 1.1f, .pw_add = 0.06f, .ph_mul = 1.1f, .ph_add = 0.06f, .square = 0, .glint = 1},
    /* dark eyes with white pupils: the classic look turned inside out */
    [EYES_NEGATIVE] = {.id = "negative", .eye = {0x38, 0x38, 0x44}, .pupil = 0xFFFF, .pw_mul = 1, .ph_mul = 1, .square = 0},
    /* a dark night-blue eye with a spiral whose colour wanders round the wheel */
    [EYES_GALAXY]   = {.id = "galaxy", .eye = {0x14, 0x1A, 0x3A}, .pupil = 0x18C3, .pw_mul = 1, .ph_mul = 1, .square = -1, .fx = FX_SPIRAL, .hide = 1},
    /* flat white eyes under angry brows, whatever the mood (the pupil stays out of it) */
    [EYES_ANGRY]    = {.id = "angry", .eye = {255, 255, 255}, .pupil = 0x18C3, .pw_mul = 1, .ph_mul = 1, .square = -1, .hide = 1, .angry = 1},
    /* only a white spiral line turns, on a black eye */
    [EYES_SWIRL]    = {.id = "swirl", .eye = {8, 8, 8}, .pupil = 0x18C3, .pw_mul = 1, .ph_mul = 1, .square = -1, .fx = FX_SPIRAL, .ink = 0xFFFF, .hide = 1},
    /* white eyes, a black four-point sparkle where the pupil looks */
    [EYES_SPARKLE]  = {.id = "sparkle", .eye = {255, 255, 255}, .pupil = 0x18C3, .pw_mul = 1, .ph_mul = 1, .square = -1, .fx = FX_STAR4, .ink = 0x18C3, .hide = 1},
    /* pink eyes with a white sparkle, a little one next to it and two more twinkling outside */
    [EYES_SHINE]    = {.id = "shine", .eye = {0xF2, 0x3B, 0x78}, .pupil = 0x18C3, .pw_mul = 1, .ph_mul = 1, .square = -1, .fx = FX_SHINE, .ink = 0xFFFF, .hide = 1},
    /* white eyes melting: drips run from the lower edge and drops fall */
    [EYES_MELT]     = {.id = "melt", .eye = {255, 255, 255}, .pupil = 0x18C3, .pw_mul = 1, .ph_mul = 1, .square = -1, .fx = FX_DRIP, .hide = 1},
    /* white eyes, a black five-point star where the pupil looks */
    [EYES_STAR]     = {.id = "star", .eye = {255, 255, 255}, .pupil = 0x18C3, .pw_mul = 1, .ph_mul = 1, .square = -1, .fx = FX_STAR5, .ink = 0x18C3, .hide = 1},
    /* white eyes in a glitch: bands of rows jump sideways */
    [EYES_GLITCH]   = {.id = "glitch", .eye = {255, 255, 255}, .pupil = 0x18C3, .pw_mul = 1, .ph_mul = 1, .square = -1, .fx = FX_GLITCH, .hide = 1},
};

static inline const char *eyestyle_id(int style)
{
    return style >= 0 && style < EYES_COUNT ? eye_styles[style].id : "?";
}

/* The wheel: hue in degrees (any number) to a bright RGB565, full saturation. */
static inline uint16_t eyestyle_hue(uint32_t deg)
{
    deg %= 360;
    int f = (int)(deg % 60) * 255 / 60, r = 0, g = 0, b = 0;
    switch (deg / 60) {
    case 0: r = 255, g = f; break;
    case 1: r = 255 - f, g = 255; break;
    case 2: g = 255, b = f; break;
    case 3: g = 255 - f, b = 255; break;
    case 4: r = f, b = 255; break;
    default: r = 255, b = 255 - f; break;
    }
    return EYE_RGB565(r, g, b);
}

static inline float eyestyle_clamp(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

static inline uint16_t eyestyle_rgb(uint32_t c) { return EYE_RGB565((c >> 16) & 255, (c >> 8) & 255, c & 255); }

/* Call every frame after the two eyes are filled from the mood. r, g, b: the white of the eye as the mood tints it; ms: a running clock
   (the wandering-colour styles go once round the wheel in 12 s, the effects move with it); o: the owner's touches, or NULL. */
static inline void eyestyle_apply(int style, face_t *f, uint8_t r, uint8_t g, uint8_t b, uint32_t ms, const eye_opts_t *o)
{
    if (style < 0 || style >= EYES_COUNT) style = EYES_CLASSIC;
    const eye_style_t *st = &eye_styles[style];
    uint8_t er = st->eye[0], eg = st->eye[1], eb = st->eye[2];
    if (o && o->eye_rgb) er = (uint8_t)(o->eye_rgb >> 16), eg = (uint8_t)(o->eye_rgb >> 8), eb = (uint8_t)o->eye_rgb;
    f->color = EYE_RGB565((r * er + 127) / 255, (g * eg + 127) / 255, (b * eb + 127) / 255);
    uint16_t pupil = style == EYES_RAINBOW ? eyestyle_hue(ms / 33) : st->pupil;
    uint16_t ink = style == EYES_GALAXY ? eyestyle_hue(ms / 33) : st->ink;
    if (o && o->pupil_rgb) pupil = ink = eyestyle_rgb(o->pupil_rgb);
    f->pupil_color = st->hide ? f->color : pupil;
    f->fx.kind = st->fx, f->fx.color = ink, f->fx.ms = ms;
    const float pk = o && o->pupil_pct ? eyestyle_clamp(o->pupil_pct, 50, 150) / 100.0f : 1.0f;
    const float sk = o && o->size_pct ? eyestyle_clamp(o->size_pct, 70, 120) / 100.0f : 1.0f;
    for (int i = 0; i < 2; i++) {
        eye_t *e = &f->eye[i];
        if (style != EYES_CLASSIC) {
            e->pw = eyestyle_clamp(e->pw * st->pw_mul + st->pw_add, 0.06f, 1.25f);
            e->ph = eyestyle_clamp(e->ph * st->ph_mul + st->ph_add, 0.06f, 1.25f);
            if (st->square >= 0) e->square = st->square;
            if (st->heart > e->heart) e->heart = st->heart;
            if (st->glint > e->glint) e->glint = st->glint;
            if (st->angry) { /* the left eye's tilt is positive for angry brows, the right one's negative */
                float dir = i ? -1.0f : 1.0f;
                e->tilt = dir * fmaxf(0.45f, dir * e->tilt), e->lid = fmaxf(e->lid, 0.3f), e->taper = fmaxf(e->taper, 0.3f);
            }
        }
        if (pk != 1.0f) e->pw = eyestyle_clamp(e->pw * pk, 0.06f, 1.25f), e->ph = eyestyle_clamp(e->ph * pk, 0.06f, 1.25f);
        if (sk != 1.0f) e->w *= sk, e->h *= sk, e->depth *= sk;
        if (o && o->glint == 1) e->glint = 1;
        if (o && o->glint == 2) e->glint = 0;
    }
}
