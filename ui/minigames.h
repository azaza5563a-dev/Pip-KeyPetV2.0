/* The logic of the three new games (Память, Реакция, Змейка): plain C, no LVGL, header only (sim/games_test.c checks it).
   The screens are in apps.c; they only draw these and feed them taps and ticks. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

static inline uint32_t mg_rand(uint32_t *rng) { *rng = *rng * 1664525u + 1013904223u; return *rng >> 16; }

/* ---------- Память: repeat the lights ---------- */
#define SIMON_MAX 40
typedef struct { uint8_t seq[SIMON_MAX]; int len, at; uint32_t rng; } simon_t;
enum { SIMON_WRONG, SIMON_MORE, SIMON_ROUND, SIMON_WON };

static inline void simon_add(simon_t *s)
{
    if (s->len < SIMON_MAX) s->seq[s->len++] = (uint8_t)(mg_rand(&s->rng) & 3);
    s->at = 0;
}
static inline void simon_new(simon_t *s, uint32_t seed) { s->len = s->at = 0, s->rng = seed ? seed : 1, simon_add(s); }

/* A pad (0..3) was pressed while repeating: wrong; right, more to go; the round is done (the sequence is one longer, shown again); all done. */
static inline int simon_press(simon_t *s, int pad)
{
    if (s->at >= s->len || s->seq[s->at] != pad) return SIMON_WRONG;
    if (++s->at < s->len) return SIMON_MORE;
    if (s->len >= SIMON_MAX) return SIMON_WON;
    simon_add(s);
    return SIMON_ROUND;
}

/* ---------- Реакция: tap when it turns green ---------- */
enum { RX_IDLE, RX_WAIT, RX_GO, RX_DONE, RX_EARLY };
typedef struct { int state, ms, best; uint32_t go_at; } react_t;

static inline void react_start(react_t *r, uint32_t now, uint32_t rnd) { r->state = RX_WAIT, r->go_at = now + 1500 + rnd % 3500; }
static inline void react_tick(react_t *r, uint32_t now)
{
    if (r->state == RX_WAIT && (int32_t)(now - r->go_at) >= 0) r->state = RX_GO;
}
static inline void react_tap(react_t *r, uint32_t now, uint32_t rnd)
{
    if (r->state == RX_WAIT) r->state = RX_EARLY;
    else if (r->state == RX_GO) {
        r->ms = (int)(now - r->go_at), r->state = RX_DONE;
        if (!r->best || r->ms < r->best) r->best = r->ms;
    } else react_start(r, now, rnd);
}
static inline const char *react_verdict(int ms)
{
    return ms < 200 ? "молния" : ms < 250 ? "очень быстро" : ms < 320 ? "быстро" : ms < 450 ? "нормально" : "сонно";
}

/* ---------- Змейка: a 10 x 10 board, turn left or right ---------- */
#define SNAKE_W 10
#define SNAKE_H 10
#define SNAKE_CELLS (SNAKE_W * SNAKE_H)
enum { SN_UP, SN_RIGHT, SN_DOWN, SN_LEFT };
typedef struct { uint8_t x[SNAKE_CELLS], y[SNAKE_CELLS]; int len, dir, fx, fy, score; bool alive; uint32_t rng; } snake_t;

static inline bool snake_on(const snake_t *s, int x, int y, int upto) /* is (x, y) one of the first upto segments? */
{
    for (int i = 0; i < upto; i++)
        if (s->x[i] == x && s->y[i] == y) return true;
    return false;
}

static inline void snake_food(snake_t *s)
{
    int start = (int)(mg_rand(&s->rng) % SNAKE_CELLS);
    for (int k = 0; k < SNAKE_CELLS; k++) {
        int c = (start + k) % SNAKE_CELLS, x = c % SNAKE_W, y = c / SNAKE_W;
        if (!snake_on(s, x, y, s->len)) { s->fx = x, s->fy = y; return; }
    }
    s->alive = false; /* the board is full: that is a win, and the end */
}

static inline void snake_new(snake_t *s, uint32_t seed)
{
    s->rng = seed ? seed : 1, s->len = 3, s->dir = SN_RIGHT, s->score = 0, s->alive = true;
    for (int i = 0; i < 3; i++) s->x[i] = (uint8_t)(5 - i), s->y[i] = 5; /* the head first, heading right */
    snake_food(s);
}

static inline void snake_turn(snake_t *s, bool right) { s->dir = (s->dir + (right ? 1 : 3)) % 4; }

/* One move: -1 it died (wall or itself), 0 moved, 1 ate and grew. */
static inline int snake_step(snake_t *s)
{
    if (!s->alive) return -1;
    int nx = s->x[0] + (s->dir == SN_RIGHT) - (s->dir == SN_LEFT), ny = s->y[0] + (s->dir == SN_DOWN) - (s->dir == SN_UP);
    if (nx < 0 || ny < 0 || nx >= SNAKE_W || ny >= SNAKE_H) return s->alive = false, -1;
    bool eat = nx == s->fx && ny == s->fy;
    if (snake_on(s, nx, ny, eat ? s->len : s->len - 1)) return s->alive = false, -1; /* the tail's cell is free again unless he grows */
    int keep = eat ? s->len : s->len - 1;
    for (int i = keep; i > 0; i--) s->x[i] = s->x[i - 1], s->y[i] = s->y[i - 1];
    s->x[0] = (uint8_t)nx, s->y[0] = (uint8_t)ny;
    if (eat) {
        s->len++, s->score++;
        snake_food(s);
    }
    return eat ? 1 : 0;
}
