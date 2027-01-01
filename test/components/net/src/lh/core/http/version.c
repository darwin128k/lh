#include <string.h>

#include <lh/core/http/version.h>
#include <lh/core/str/view/initializer.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_bool_t
version_parse(const char *text, lh_u8_t *minor)
{
    return lh_http_parse_version((lh_str_view_t)lh_str_view_initializer(text, strlen(text)), minor);
}

lh_void
http_parse_version_reads_the_minor_digit(lh_test_t *test)
{
    lh_u8_t minor = 9;
    lh_test_require(test, version_parse("HTTP/1.0", &minor));
    lh_test_check_eq(test, minor, 0);
    lh_test_require(test, version_parse("HTTP/1.1", &minor));
    lh_test_check_eq(test, minor, 1);
}

lh_void
http_parse_version_rejects_anything_else_and_keeps_the_output(lh_test_t *test)
{
    lh_u8_t minor = 7;
    const char *bads[] = {"HTTP/2.0", "HTTP/1.x", "http/1.1", "HTTP/1.10", "HTTP/1.", "HTTP 1.1"};

    for (lh_usize_t i_bad = 0; i_bad < sizeof(bads) / sizeof(bads[0]); ++i_bad)
    {
        const char *bad = bads[i_bad];

        lh_test_at(test, bad);
        lh_test_check(test, !version_parse(bad, &minor));
    }
    lh_test_check_eq(test, minor, 7);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(http_parse_version, reads_the_minor_digit),
    lh_test_entry_of(http_parse_version, rejects_anything_else_and_keeps_the_output),
};

const lh_test_list_t lh_core_http_version_tests = lh_test_list_initializer(entries);
