#include <stdlib.h>
#include <time.h>

#include <lh/os/timestamp.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/near.h>
#include <lh/test/string.h>

/* 2020-01-01 00:00:00 UTC: any clock that works reads later than this. */
static const lh_timestamp_t g_since = 1577836800;

lh_void
os_timestamp_now_reads_a_real_time(lh_test_t *test)
{
    lh_timestamp_t now = 0;

    lh_test_require(test, lh_os_timestamp_try_get_now(&now));
    lh_test_check_gt(test, now, g_since);
}

lh_void
os_timestamp_the_zone_offset_is_a_real_one(lh_test_t *test)
{
    lh_timestamp_t now = 0;
    lh_s32_t offset = 0;

    lh_test_require(test, lh_os_timestamp_try_get_now(&now));
    lh_test_require(test, lh_os_timestamp_try_get_zone_offset(now, &offset));
    /* UTC-12 .. UTC+14, in whole minutes. */
    lh_test_check_ge(test, offset, -12 * 3600);
    lh_test_check_le(test, offset, 14 * 3600);
    lh_test_check_eq(test, offset % 60, 0);
}

lh_void
os_timestamp_local_is_utc_plus_the_offset_and_back(lh_test_t *test)
{
    const lh_timestamp_t utc = 1750000000; /* 2025-06-15, far from any change */
    lh_s32_t offset = 0;
    lh_timestamp_t local = 0;
    lh_timestamp_t back = 0;

    lh_test_require(test, lh_os_timestamp_try_get_zone_offset(utc, &offset));
    lh_test_require(test, lh_os_timestamp_try_get_local(utc, &local));
    lh_test_check_eq(test, local, utc + offset);
    lh_test_require(test, lh_os_timestamp_try_get_utc(local, &back));
    lh_test_check_eq(test, back, utc);
}

lh_void
os_timestamp_local_now_is_now_in_the_local_zone(lh_test_t *test)
{
    lh_timestamp_t local = 0;
    lh_timestamp_t now = 0;
    lh_s32_t offset = 0;

    lh_test_require(test, lh_os_timestamp_try_get_local_now(&local));
    lh_test_require(test, lh_os_timestamp_try_get_now(&now));
    lh_test_require(test, lh_os_timestamp_try_get_zone_offset(now, &offset));
    lh_test_check_le(test, local, now + offset);
    lh_test_check_ge(test, local, now + offset - 2);
}

#if !defined(_WIN32)
/* POSIX reads the zone from TZ, so a fixed one pins the numbers. */
lh_void
os_timestamp_a_fixed_zone_gives_its_offset(lh_test_t *test)
{
    const char *saved = getenv("TZ");
    const lh_test_string_t keep = lh_test_string_from(saved != lh_null ? saved : "");
    lh_s32_t offset = 0;

    setenv("TZ", "XYZ-3", 1);
    tzset();
    lh_test_check(test, lh_os_timestamp_try_get_zone_offset(1750000000, &offset));
    lh_test_check_eq(test, offset, 3 * 3600);
    if (saved != lh_null)
    {
        setenv("TZ", keep.data, 1);
    }
    else
    {
        unsetenv("TZ");
    }
    tzset();
}

lh_void
os_timestamp_a_daylight_zone_changes_its_offset_through_the_year(lh_test_t *test)
{
    const char *saved = getenv("TZ");
    const lh_test_string_t keep = lh_test_string_from(saved != lh_null ? saved : "");
    lh_s32_t winter = 0;
    lh_s32_t summer = 0;
    lh_timestamp_t utc = 0;

    /* Central Europe: UTC+1, UTC+2 from the last Sunday of March. */
    setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1);
    tzset();
    lh_test_check(test, lh_os_timestamp_try_get_zone_offset(1736942400, &winter)); /* 2025-01-15 */
    lh_test_check(test, lh_os_timestamp_try_get_zone_offset(1752580800, &summer)); /* 2025-07-15 */
    lh_test_check_eq(test, winter, 3600);
    lh_test_check_eq(test, summer, 7200);
    /* 2025-03-30 02:30 local is skipped: it is moved forward to 03:30 CEST. */
    lh_test_check(test, lh_os_timestamp_try_get_utc(1743301800, &utc));
    lh_test_check_eq(test, utc, 1743301800 - 3600);
    /* 2025-10-26 02:30 local comes twice: the second time, 02:30 CET. */
    lh_test_check(test, lh_os_timestamp_try_get_utc(1761445800, &utc));
    lh_test_check_eq(test, utc, 1761445800 - 3600);
    if (saved != lh_null)
    {
        setenv("TZ", keep.data, 1);
    }
    else
    {
        unsetenv("TZ");
    }
    tzset();
}
#endif

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_timestamp, now_reads_a_real_time),
    lh_test_entry_of(os_timestamp, the_zone_offset_is_a_real_one),
    lh_test_entry_of(os_timestamp, local_is_utc_plus_the_offset_and_back),
    lh_test_entry_of(os_timestamp, local_now_is_now_in_the_local_zone),
#if !defined(_WIN32)
    lh_test_entry_of(os_timestamp, a_fixed_zone_gives_its_offset),
    lh_test_entry_of(os_timestamp, a_daylight_zone_changes_its_offset_through_the_year),
#endif /* !defined(_WIN32) */
};

const lh_test_list_t lh_os_timestamp_tests = lh_test_list_initializer(entries);
