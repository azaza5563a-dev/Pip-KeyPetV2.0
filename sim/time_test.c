/* Setting the clock by hand (ui/timeset.h). Run by sim/check.py. */
#include "timeset.h"
#include <stdio.h>
#include <stdlib.h>
#define CHECK(c, msg) do { if (!(c)) { fprintf(stderr, "FAIL: %s\n", msg); exit(1); } } while (0)

static int64_t at(int y, int mo, int d, int h, int mi) { return ts_days_from_civil(y, mo, d) * 86400 + h * 3600 + mi * 60; }

int main(void)
{
    CHECK(ts_days_from_civil(1970, 1, 1) == 0 && at(2026, 10, 10, 12, 0) == 1791633600LL, "days from civil (the sim's START)");
    for (int64_t d = -800; d < 40000; d += 37) { /* civil <-> days round trip */
        int y, m, dd;
        ts_civil_from_days(d, &y, &m, &dd);
        CHECK(ts_days_from_civil(y, m, dd) == d, "civil round trip");
    }
    ts_civil_t c = ts_split(at(2028, 2, 29, 23, 59) + 30);
    CHECK(c.year == 2028 && c.mon == 2 && c.day == 29 && c.hour == 23 && c.min == 59 && c.sec == 30, "split a leap day");

    int64_t u = at(2026, 12, 1, 7, 30); int tz = 300; /* local 12:30 */
    ts_step(&u, &tz, TS_HOUR, 1);
    CHECK(u == at(2026, 12, 1, 8, 30) && tz == 300, "hour +1");
    ts_step(&u, &tz, TS_HOUR, 12); /* 13:30 + 12 wraps to 01:30 local, same day */
    CHECK(ts_split(u + 300 * 60).hour == 1 && ts_split(u + 300 * 60).day == 1, "hour wraps inside the day");
    u = at(2026, 12, 1, 7, 30), tz = 300;
    ts_step(&u, &tz, TS_MIN, -31);
    CHECK(ts_split(u + 300 * 60).min == 59 && ts_split(u + 300 * 60).hour == 12, "minute wraps inside the hour");
    u = at(2028, 1, 31, 0, 0), tz = 0;
    ts_step(&u, &tz, TS_MON, 1);
    CHECK(ts_split(u).mon == 2 && ts_split(u).day == 29, "month +1 from Jan 31 in a leap year");
    u = at(2027, 1, 31, 0, 0);
    ts_step(&u, &tz, TS_MON, 1);
    CHECK(ts_split(u).mon == 2 && ts_split(u).day == 28, "month +1 from Jan 31");
    u = at(2026, 12, 15, 0, 0);
    ts_step(&u, &tz, TS_MON, 1);
    CHECK(ts_split(u).mon == 1 && ts_split(u).year == 2026, "month wraps without touching the year");
    u = at(2026, 12, 31, 0, 0);
    ts_step(&u, &tz, TS_DAY, 1);
    CHECK(ts_split(u).day == 1 && ts_split(u).mon == 12, "day wraps inside the month");
    u = at(2028, 2, 29, 0, 0);
    ts_step(&u, &tz, TS_YEAR, 1);
    CHECK(ts_split(u).year == 2029 && ts_split(u).day == 28, "year +1 from a leap day");
    u = at(2025, 6, 1, 0, 0);
    ts_step(&u, &tz, TS_YEAR, -5);
    CHECK(ts_split(u).year == TS_MIN_YEAR, "year stops at 2025");
    u = at(2026, 12, 1, 7, 30), tz = 300;
    int64_t before = u;
    ts_step(&u, &tz, TS_TZ, 1);
    CHECK(u == before && tz == 360, "the zone moves the local time, not the instant");
    tz = 14 * 60;
    ts_step(&u, &tz, TS_TZ, 1);
    CHECK(tz == 14 * 60, "zone stops at +14");
    CHECK(!ts_is_real(0) && ts_is_real(at(2026, 1, 1, 0, 0)) && ts_is_real(ts_default_utc()), "what counts as a real clock");
    puts("time_test ok");
    return 0;
}
