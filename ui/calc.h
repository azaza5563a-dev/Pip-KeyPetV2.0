/* Calculator logic for the Калькулятор app: plain C, no LVGL, header only (sim/calc_test.c checks it).
   A pocket calculator: digits, the point, + - x / ^, =, %, +/-, the square root, C (clear, a second press clears everything), <- (delete).
   Operations run left to right as they are typed (2 + 3 x 4 = 20), like on a desk calculator. */
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { CALC_NONE, CALC_ADD, CALC_SUB, CALC_MUL, CALC_DIV, CALC_POW };
enum { CK_0, CK_1, CK_2, CK_3, CK_4, CK_5, CK_6, CK_7, CK_8, CK_9, CK_DOT, CK_ADD, CK_SUB, CK_MUL, CK_DIV, CK_EQ, CK_PCT, CK_NEG, CK_CLR, CK_DEL, CK_POW, CK_SQRT };

typedef struct {
    char in[20];   /* what is being typed, "" = nothing yet */
    double acc;    /* the left operand / the running result */
    int op;        /* CALC_* waiting for its right operand */
    bool fresh;    /* the display shows a result: a digit starts a new number */
    bool err;      /* division by zero or overflow */
} calc_t;

static inline void calc_reset(calc_t *c) { memset(c, 0, sizeof *c); c->fresh = true; }

static inline double calc_value(const calc_t *c) { return c->in[0] ? atof(c->in) : c->acc; }

static inline double calc_apply(double a, int op, double b, bool *err)
{
    switch (op) {
    case CALC_ADD: return a + b;
    case CALC_SUB: return a - b;
    case CALC_MUL: return a * b;
    case CALC_DIV: if (b == 0) { *err = true; return 0; } return a / b;
    case CALC_POW: { double r = pow(a, b); if (!isfinite(r)) { *err = true; return 0; } return r; } /* 0^-1, (-8)^0.5, 10^999 */
    }
    return b;
}

/* the number as the display writes it: at most 12 digits, no trailing zeros, an exponent when huge or tiny */
static inline void calc_format(double v, char *out, size_t n)
{
    if (!isfinite(v)) { snprintf(out, n, "ошибка"); return; }
    if (fabs(v) >= 1e12 || (v != 0 && fabs(v) < 1e-9)) { snprintf(out, n, "%.6g", v); return; }
    int whole = 0; /* digits before the point */
    for (double a = fabs(v); a >= 1; a /= 10) whole++;
    char t[48];
    snprintf(t, sizeof t, "%.*f", 12 - whole, v);
    char *dot = strchr(t, '.');
    if (dot) { /* trim the zeros, then the point */
        char *e = t + strlen(t) - 1;
        while (e > dot && *e == '0') *e-- = 0;
        if (e == dot) *e = 0;
    }
    if (!strcmp(t, "-0")) strcpy(t, "0");
    snprintf(out, n, "%s", t);
}

static inline void calc_text(const calc_t *c, char *out, size_t n)
{
    if (c->err) { snprintf(out, n, "ошибка"); return; }
    if (c->in[0]) { snprintf(out, n, "%s", c->in); return; }
    calc_format(c->acc, out, n);
}

static inline void calc_commit(calc_t *c) /* the typed number meets the waiting operation */
{
    double v = calc_value(c);
    c->acc = c->op ? calc_apply(c->acc, c->op, v, &c->err) : v;
    if (!isfinite(c->acc)) c->err = true, c->acc = 0;
    c->in[0] = 0;
}

static inline void calc_key(calc_t *c, int k)
{
    if (c->err && k != CK_CLR) return;
    size_t len = strlen(c->in);
    switch (k) {
    case CK_0: case CK_1: case CK_2: case CK_3: case CK_4: case CK_5: case CK_6: case CK_7: case CK_8: case CK_9:
        if (c->fresh) { c->in[0] = 0, len = 0, c->fresh = false; if (!c->op) c->acc = 0; }
        if (!strcmp(c->in, "0")) c->in[0] = 0, len = 0;
        if (!strcmp(c->in, "-0")) c->in[1] = 0, len = 1;
        if (len < 12) c->in[len] = (char)('0' + k), c->in[len + 1] = 0;
        break;
    case CK_DOT:
        if (c->fresh) { c->in[0] = 0, len = 0, c->fresh = false; if (!c->op) c->acc = 0; }
        if (!strchr(c->in, '.') && len < 12) {
            if (!len || !strcmp(c->in, "-")) strcat(c->in, "0");
            strcat(c->in, ".");
        }
        break;
    case CK_ADD: case CK_SUB: case CK_MUL: case CK_DIV: case CK_POW: {
        int op = k == CK_ADD ? CALC_ADD : k == CK_SUB ? CALC_SUB : k == CK_MUL ? CALC_MUL : k == CK_DIV ? CALC_DIV : CALC_POW;
        if (c->in[0] || !c->op) calc_commit(c); /* a second operator in a row just replaces the first */
        c->op = op, c->fresh = true;
        break;
    }
    case CK_EQ:
        if (c->op) calc_commit(c);
        else if (c->in[0]) calc_commit(c);
        c->op = CALC_NONE, c->fresh = true;
        break;
    case CK_PCT: /* 50 + 10 % = 5; alone: divides by 100 */
        if (!c->in[0]) c->acc /= 100;
        else if (c->op == CALC_ADD || c->op == CALC_SUB) snprintf(c->in, sizeof c->in, "%g", c->acc * atof(c->in) / 100);
        else snprintf(c->in, sizeof c->in, "%g", atof(c->in) / 100);
        break;
    case CK_SQRT: { /* of what is on the display; the result is the entry, so 9 + 16 sqrt = 13 and a digit after it starts a new number */
        double v = calc_value(c);
        if (v < 0) { c->err = true; break; }
        calc_format(sqrt(v), c->in, sizeof c->in);
        c->fresh = true;
        break;
    }
    case CK_NEG:
        if (c->in[0]) {
            if (c->in[0] == '-') memmove(c->in, c->in + 1, len);
            else if (len < 12) memmove(c->in + 1, c->in, len + 1), c->in[0] = '-';
        } else c->acc = -c->acc;
        break;
    case CK_DEL:
        if (c->in[0]) { c->in[len - 1] = 0; if (!strcmp(c->in, "-")) c->in[0] = 0; }
        break;
    case CK_CLR:
        if (c->in[0] && !c->err) c->in[0] = 0; /* the first press clears the entry */
        else calc_reset(c);                    /* the second (or any after a result) clears everything */
        break;
    }
}
