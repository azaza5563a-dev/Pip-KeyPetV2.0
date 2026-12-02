/* Setting the clock by hand (the "Время" app, the panel's time form): pure C, no LVGL, header only
   (sim/time_test.c checks it). Dates are worked out here (days from civil), nothing depends on the libc's timegm. */
#pragma once
#include <stdint.h>

enum { TS_HOUR, TS_MIN, TS_DAY, TS_MON, TS_YEAR, TS_TZ, TS_FIELDS };

#define TS_MIN_YEAR 2025 /* the board counts the clock as real after 2025-01-01 (main.c pet_clock) */
#define TS_MAX_YEAR 2099
#define TS_TZ_MIN (-12 * 60)
#define TS_TZ_MAX (14 * 60)

static inline int64_t ts_days_from_civil(int y, int m, int d) /* 1970-01-01 = 0 */
{
    y -= m <= 2;
    int64_t era = (y >= 0 ? y : y - 399) / 400;
    int yoe = (int)(y - era * 400), doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

static inline void ts_civil_from_days(int64_t z, int *y, int *m, int *d)
{
    z += 719468;
    int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    int doe = (int)(z - era * 146097), yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    int doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
    *d = doy - (153 * mp + 2) / 5 + 1;
    *m = mp + (mp < 10 ? 3 : -9);
    *y = (int)(yoe + era * 400) + (*m <= 2);
}

static inline int ts_days_in_month(int y, int m)
{
    static const int n[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return m == 2 && (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0)) ? 29 : n[m - 1];
}

typedef struct { int year, mon, day, hour, min, sec; } ts_civil_t;

static inline ts_civil_t ts_split(int64_t local) /* seconds already shifted to the local zone */
{
    int64_t days = local >= 0 ? local / 86400 : -((-local + 86399) / 86400);
    int sod = (int)(local - days * 86400);
    ts_civil_t c;
    ts_civil_from_days(days, &c.year, &c.mon, &c.day);
    c.hour = sod / 3600, c.min = sod % 3600 / 60, c.sec = sod % 60;
    return c;
}

static inline int64_t ts_join(ts_civil_t c)
{
    return ts_days_from_civil(c.year, c.mon, c.day) * 86400 + c.hour * 3600 + c.min * 60 + c.sec;
}

/* Is this a clock somebody set? (the board's idea of "real") */
static inline int ts_is_real(int64_t utc) { return utc >= ts_days_from_civil(TS_MIN_YEAR, 1, 1) * 86400; }

/* What the app shows when the clock was never set: a date near the build, to save the taps. */
static inline int64_t ts_default_utc(void) { return ts_days_from_civil(2026, 12, 1) * 86400 + 12 * 3600; }

/* One + or - on a field of the local time. The hour and the minute wrap inside their own unit (the date stays),
   the day wraps inside the month, the month 1..12 (the day shrinks to fit), the year stops at the ends; the zone
   moves the local time by an hour and leaves the instant as it was. Seconds go to 0 when the minute moves. */
static inline void ts_step(int64_t *utc, int *tz_min, int field, int delta)
{
    if (field == TS_TZ) {
        int tz = *tz_min + delta * 60;
        *tz_min = tz < TS_TZ_MIN ? TS_TZ_MIN : tz > TS_TZ_MAX ? TS_TZ_MAX : tz;
        return;
    }
    ts_civil_t c = ts_split(*utc + (int64_t)*tz_min * 60);
    switch (field) {
    case TS_HOUR: c.hour = ((c.hour + delta) % 24 + 24) % 24; break;
    case TS_MIN: c.min = ((c.min + delta) % 60 + 60) % 60, c.sec = 0; break;
    case TS_DAY: {
        int n = ts_days_in_month(c.year, c.mon);
        c.day = ((c.day - 1 + delta) % n + n) % n + 1;
        break;
    }
    case TS_MON:
        c.mon = ((c.mon - 1 + delta) % 12 + 12) % 12 + 1;
        if (c.day > ts_days_in_month(c.year, c.mon)) c.day = ts_days_in_month(c.year, c.mon);
        break;
    case TS_YEAR:
        c.year += delta;
        if (c.year < TS_MIN_YEAR) c.year = TS_MIN_YEAR;
        if (c.year > TS_MAX_YEAR) c.year = TS_MAX_YEAR;
        if (c.day > ts_days_in_month(c.year, c.mon)) c.day = ts_days_in_month(c.year, c.mon);
        break;
    }
    *utc = ts_join(c) - (int64_t)*tz_min * 60;
}
