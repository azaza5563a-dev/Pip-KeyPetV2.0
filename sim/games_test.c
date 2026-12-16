/* The logic of the three new games (ui/minigames.h). Run by sim/check.py. */
#include "minigames.h"
#include <stdio.h>
#include <stdlib.h>
#define CHECK(c, msg) do { if (!(c)) { fprintf(stderr, "FAIL: %s\n", msg); exit(1); } } while (0)

int main(void)
{
    /* Память */
    simon_t s;
    simon_new(&s, 7);
    CHECK(s.len == 1 && s.at == 0, "a new game shows one light");
    int first = s.seq[0];
    CHECK(simon_press(&s, (first + 1) & 3) == SIMON_WRONG, "a wrong pad ends it");
    simon_new(&s, 7);
    CHECK(simon_press(&s, s.seq[0]) == SIMON_ROUND && s.len == 2 && s.at == 0, "the right pad finishes round one and grows the sequence");
    CHECK(s.seq[0] == first, "the sequence keeps its start");
    CHECK(simon_press(&s, s.seq[0]) == SIMON_MORE && simon_press(&s, s.seq[1]) == SIMON_ROUND && s.len == 3, "round two");
    simon_new(&s, 99);
    int rounds = 0, r;
    for (;;) { /* play perfectly to the end */
        r = SIMON_MORE;
        for (int i = 0; r == SIMON_MORE; i++) r = simon_press(&s, s.seq[i]);
        if (r == SIMON_WON) break;
        CHECK(r == SIMON_ROUND, "a perfect game never goes wrong");
        rounds++;
    }
    CHECK(s.len == SIMON_MAX && rounds == SIMON_MAX - 1, "a perfect game ends in a win at the longest sequence");
    int counts[4] = {0};
    for (int i = 0; i < SIMON_MAX; i++) counts[s.seq[i]]++;
    CHECK(counts[0] && counts[1] && counts[2] && counts[3], "all four pads turn up");

    /* Реакция */
    react_t x = {0};
    react_start(&x, 1000, 0);
    CHECK(x.state == RX_WAIT && x.go_at == 2500, "the wait is at least 1.5 s");
    react_tick(&x, 2499);
    CHECK(x.state == RX_WAIT, "not yet");
    react_tap(&x, 2000, 0);
    CHECK(x.state == RX_EARLY, "a tap before green is too early");
    react_tap(&x, 3000, 0);
    CHECK(x.state == RX_WAIT, "a tap after that starts again");
    react_start(&x, 5000, 3499);
    CHECK(x.go_at == 5000 + 1500 + 3499, "the wait is at most 5 s");
    react_tick(&x, x.go_at);
    CHECK(x.state == RX_GO, "green on time");
    react_tap(&x, x.go_at + 250, 0);
    CHECK(x.state == RX_DONE && x.ms == 250 && x.best == 250, "the time is measured from green");
    react_start(&x, 0, 0), react_tick(&x, 1500), react_tap(&x, 1500 + 180, 0);
    CHECK(x.ms == 180 && x.best == 180, "a better time becomes the record");
    react_start(&x, 0, 0), react_tick(&x, 1500), react_tap(&x, 1500 + 400, 0);
    CHECK(x.ms == 400 && x.best == 180, "a worse time does not");
    react_start(&x, 4000000000u, 100);
    react_tick(&x, 4000000000u + 1700);
    CHECK(x.state == RX_GO, "the clock may wrap");
    CHECK(react_verdict(150)[0] != 0 && react_verdict(900)[0] != 0, "a word for every time");

    /* Змейка */
    snake_t k;
    snake_new(&k, 3);
    CHECK(k.len == 3 && k.x[0] == 5 && k.x[2] == 3 && k.dir == SN_RIGHT && k.alive, "a snake of three, heading right");
    CHECK(!snake_on(&k, k.fx, k.fy, k.len), "the food is not on the snake");
    k.fx = 9, k.fy = 0; /* out of the way */
    CHECK(snake_step(&k) == 0 && k.x[0] == 6 && k.x[1] == 5 && k.x[2] == 4, "it moves one cell");
    snake_turn(&k, true);
    CHECK(k.dir == SN_DOWN, "right of right is down");
    snake_turn(&k, false), snake_turn(&k, false);
    CHECK(k.dir == SN_UP, "left of down is right, left of right is up");
    snake_new(&k, 3);
    k.fx = 6, k.fy = 5;
    CHECK(snake_step(&k) == 1 && k.len == 4 && k.score == 1, "eating grows it and scores");
    CHECK(!snake_on(&k, k.fx, k.fy, k.len), "new food, not on the snake");
    snake_new(&k, 3);
    k.fx = 0, k.fy = 0;
    int steps = 0;
    while (snake_step(&k) == 0) steps++;
    CHECK(steps == 4 && !k.alive, "it dies at the wall after four more steps (x = 5 to 9)");
    CHECK(snake_step(&k) == -1, "a dead snake stays dead");
    /* a snake long enough to bite itself: grow to 5, then turn right three times in a tight loop */
    snake_new(&k, 3);
    k.len = 5;
    for (int i = 0; i < 5; i++) k.x[i] = (uint8_t)(5 - i), k.y[i] = 5;
    k.fx = k.fy = 9;
    CHECK(snake_step(&k) == 0, "moves");
    snake_turn(&k, true);
    CHECK(snake_step(&k) == 0, "down");
    snake_turn(&k, true);
    CHECK(snake_step(&k) == 0, "left");
    snake_turn(&k, true);
    CHECK(snake_step(&k) == -1, "up into its own body");
    /* chasing its own tail is not a collision: the tail moves on */
    snake_new(&k, 3);
    k.len = 4;
    k.x[0] = 5, k.y[0] = 5, k.x[1] = 5, k.y[1] = 6, k.x[2] = 4, k.y[2] = 6, k.x[3] = 4, k.y[3] = 5; /* a 2 x 2 loop */
    k.dir = SN_LEFT, k.fx = k.fy = 9;
    CHECK(snake_step(&k) == 0, "stepping into the cell the tail just left is allowed");
    /* random play never leaves the board, never puts food on the snake, and the length matches the score */
    uint32_t rnd = 12345;
    for (int game = 0; game < 300; game++) {
        snake_new(&k, (uint32_t)game + 1);
        for (int n = 0; n < 400 && k.alive; n++) {
            int t = (int)(mg_rand(&rnd) % 6);
            if (t == 0) snake_turn(&k, true);
            if (t == 1) snake_turn(&k, false);
            int res = snake_step(&k);
            if (!k.alive) break;
            CHECK(res >= 0 && k.x[0] < SNAKE_W && k.y[0] < SNAKE_H, "stays on the board");
            CHECK(k.len == 3 + k.score && !snake_on(&k, k.fx, k.fy, k.len), "length, score and food agree");
            for (int i = 1; i < k.len; i++) CHECK(!(k.x[i] == k.x[0] && k.y[i] == k.y[0]), "no segment under the head");
        }
    }
    puts("games_test ok");
    return 0;
}
