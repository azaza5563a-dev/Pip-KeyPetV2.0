/* The calculator's logic (ui/calc.h): the arithmetic a keychain owner will type. Run by sim/check.py. */
#include "calc.h"
#include <stdio.h>
#include <stdlib.h>
#define CHECK(c, msg) do { if (!(c)) { fprintf(stderr, "FAIL: %s\n", msg); exit(1); } } while (0)

static calc_t c;
static void type(const char *s) /* 0-9 . + - * / ^ = % n(egate) r(oot) C(lear) <(delete) */
{
    for (; *s; s++) {
        int k = *s >= '0' && *s <= '9' ? *s - '0' : *s == '.' ? CK_DOT : *s == '+' ? CK_ADD : *s == '-' ? CK_SUB : *s == '*' ? CK_MUL :
                *s == '/' ? CK_DIV : *s == '^' ? CK_POW : *s == 'r' ? CK_SQRT : *s == '=' ? CK_EQ : *s == '%' ? CK_PCT : *s == 'n' ? CK_NEG : *s == 'C' ? CK_CLR : CK_DEL;
        calc_key(&c, k);
    }
}
static bool shows(const char *seq, const char *want)
{
    char t[32];
    calc_reset(&c);
    type(seq);
    calc_text(&c, t, sizeof t);
    if (strcmp(t, want)) fprintf(stderr, "%s -> \"%s\", want \"%s\"\n", seq, t, want);
    return !strcmp(t, want);
}

int main(void)
{
    CHECK(shows("2+3=", "5"), "2+3");
    CHECK(shows("2+3*4=", "20"), "left to right");
    CHECK(shows("10/4=", "2.5"), "division");
    CHECK(shows("1/3=", "0.333333333333"), "1/3 fits 12 digits");
    CHECK(shows("0.1+0.2=", "0.3"), "float noise hidden");
    CHECK(shows("5/0=", "ошибка"), "divide by zero");
    CHECK(shows("5/0=C", "0"), "clear after an error");
    CHECK(shows("12<<", "0") || shows("12<<", ""), "delete everything typed");
    CHECK(shows("12<3", "13"), "delete one digit");
    CHECK(shows("7n", "-7"), "negate typed");
    CHECK(shows("7n+2=", "-5"), "negative operand");
    CHECK(shows("5=n", "-5"), "negate a result");
    CHECK(shows("2*3=+4=", "10"), "continue from a result");
    CHECK(shows("2+3=4", "4"), "a digit after a result starts over");
    CHECK(shows("2+*3=", "6"), "a second operator replaces the first");
    CHECK(shows("200+10%=", "220"), "percent of the left operand");
    CHECK(shows("50%", "0.5"), "percent alone");
    CHECK(shows("1.5+1.5=", "3"), "decimals");
    CHECK(shows(".5+.5=", "1"), "a leading point");
    CHECK(shows("1..2", "1.2"), "one point only");
    CHECK(shows("000", "0"), "no leading zeros");
    CHECK(shows("999999999999*10=", "1e+13"), "huge numbers use an exponent");
    CHECK(shows("2-5=", "-3"), "subtraction below zero");
    CHECK(shows("9r", "3"), "root of a typed number");
    CHECK(shows("2r", "1.41421356237"), "root of 2 to 12 digits");
    CHECK(shows("16r=", "4"), "root, then equals");
    CHECK(shows("9+16r=", "13"), "root of the second operand only");
    CHECK(shows("9=r", "3"), "root of a result");
    CHECK(shows("9r*2=", "6"), "operator after a root");
    CHECK(shows("9r4", "4"), "a digit after a root starts a new number");
    CHECK(shows("0r", "0"), "root of zero");
    CHECK(shows("4nr", "ошибка"), "root of a negative number is an error");
    CHECK(shows("2^10=", "1024"), "power");
    CHECK(shows("2^0.5=", "1.41421356237"), "fractional power");
    CHECK(shows("2^3^2=", "64"), "powers run left to right like the other operations");
    CHECK(shows("5^0=", "1"), "anything to the zero");
    CHECK(shows("2^2n=", "0.25"), "negative exponent");
    CHECK(shows("0^1n=", "ошибка"), "zero to a negative power");
    CHECK(shows("8n^0.5=", "ошибка"), "a negative base with a fractional power");
    CHECK(shows("10^999=", "ошибка"), "a power too big");
    CHECK(shows("3+2^2=", "25"), "left to right: (3+2)^2");
    calc_reset(&c);
    type("12C");
    char t[32];
    calc_text(&c, t, sizeof t);
    CHECK(!strcmp(t, "0"), "first C clears the entry");
    puts("calc_test ok");
    return 0;
}
