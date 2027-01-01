#include <lh/core/version.h>
#include <lh/core/version/initializer.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
version_set_roundtrip_via_getters(lh_test_t *test)
{
    lh_version_t ver = {0};
    lh_version_set(&ver, 2, 5, 9);
    lh_test_check_eq(test, lh_version_get_major(&ver), 2);
    lh_test_check_eq(test, lh_version_get_minor(&ver), 5);
    lh_test_check_eq(test, lh_version_get_patch(&ver), 9);
}

lh_void
version_set_major_keeps_minor_and_patch(lh_test_t *test)
{
    lh_version_t ver = lh_version_initializer(1, 2, 3);
    lh_version_set_major(&ver, 99);
    lh_test_check_eq(test, lh_version_get_major(&ver), 99);
    lh_test_check_eq(test, lh_version_get_minor(&ver), 2);
    lh_test_check_eq(test, lh_version_get_patch(&ver), 3);
}

lh_void
version_set_minor_keeps_major_and_patch(lh_test_t *test)
{
    lh_version_t ver = lh_version_initializer(1, 2, 3);
    lh_version_set_minor(&ver, 88);
    lh_test_check_eq(test, lh_version_get_major(&ver), 1);
    lh_test_check_eq(test, lh_version_get_minor(&ver), 88);
    lh_test_check_eq(test, lh_version_get_patch(&ver), 3);
}

lh_void
version_set_patch_keeps_major_and_minor(lh_test_t *test)
{
    lh_version_t ver = lh_version_initializer(1, 2, 3);
    lh_version_set_patch(&ver, 77);
    lh_test_check_eq(test, lh_version_get_major(&ver), 1);
    lh_test_check_eq(test, lh_version_get_minor(&ver), 2);
    lh_test_check_eq(test, lh_version_get_patch(&ver), 77);
}

lh_void
version_getters_return_stored_components(lh_test_t *test)
{
    const lh_version_t ver = lh_version_initializer(11, 12, 13);
    lh_test_check_eq(test, lh_version_get_major(&ver), 11);
    lh_test_check_eq(test, lh_version_get_minor(&ver), 12);
    lh_test_check_eq(test, lh_version_get_patch(&ver), 13);
}

lh_void
version_is_at_least_greater_major(lh_test_t *test)
{
    const lh_version_t device = lh_version_initializer(2, 0, 0);
    const lh_version_t min_req = lh_version_initializer(1, 9, 9);
    lh_test_check_eq(test, lh_version_is_at_least(&device, &min_req), lh_bool_true);
}

lh_void
version_is_at_least_same_major_greater_minor(lh_test_t *test)
{
    const lh_version_t device = lh_version_initializer(1, 5, 0);
    const lh_version_t min_req = lh_version_initializer(1, 4, 9);
    lh_test_check_eq(test, lh_version_is_at_least(&device, &min_req), lh_bool_true);
}

lh_void
version_is_at_least_same_major_minor_greater_patch(lh_test_t *test)
{
    const lh_version_t device = lh_version_initializer(1, 2, 10);
    const lh_version_t min_req = lh_version_initializer(1, 2, 9);
    lh_test_check_eq(test, lh_version_is_at_least(&device, &min_req), lh_bool_true);
}

lh_void
version_is_at_least_equal_is_accepted(lh_test_t *test)
{
    const lh_version_t device = lh_version_initializer(3, 4, 5);
    const lh_version_t min_req = lh_version_initializer(3, 4, 5);
    lh_test_check_eq(test, lh_version_is_at_least(&device, &min_req), lh_bool_true);
}

lh_void
version_is_at_least_lower_major_rejected(lh_test_t *test)
{
    const lh_version_t device = lh_version_initializer(0, 9, 9);
    const lh_version_t min_req = lh_version_initializer(1, 0, 0);
    lh_test_check_eq(test, lh_version_is_at_least(&device, &min_req), lh_bool_false);
}

lh_void
version_is_at_least_same_major_lower_minor_rejected(lh_test_t *test)
{
    const lh_version_t device = lh_version_initializer(2, 0, 99);
    const lh_version_t min_req = lh_version_initializer(2, 1, 0);
    lh_test_check_eq(test, lh_version_is_at_least(&device, &min_req), lh_bool_false);
}

lh_void
version_is_at_least_same_major_minor_lower_patch_rejected(lh_test_t *test)
{
    const lh_version_t device = lh_version_initializer(1, 0, 0);
    const lh_version_t min_req = lh_version_initializer(1, 0, 1);
    lh_test_check_eq(test, lh_version_is_at_least(&device, &min_req), lh_bool_false);
}

lh_void
version_equals_matching_components(lh_test_t *test)
{
    const lh_version_t a = lh_version_initializer(1, 2, 3);
    const lh_version_t b = lh_version_initializer(1, 2, 3);
    lh_test_check_eq(test, lh_version_equals(&a, &b), lh_bool_true);
}

lh_void
version_equals_mismatch_rejected(lh_test_t *test)
{
    const lh_version_t a = lh_version_initializer(1, 2, 3);
    const lh_version_t b = lh_version_initializer(1, 2, 4);
    lh_test_check_eq(test, lh_version_equals(&a, &b), lh_bool_false);
}

lh_void
version_is_less_lower_is_strict(lh_test_t *test)
{
    const lh_version_t older = lh_version_initializer(1, 2, 3);
    const lh_version_t newer = lh_version_initializer(1, 2, 4);
    lh_test_check_eq(test, lh_version_is_less(&older, &newer), lh_bool_true);
    lh_test_check_eq(test, lh_version_is_less(&newer, &older), lh_bool_false);
    lh_test_check_eq(test, lh_version_is_less(&older, &older), lh_bool_false);
}

lh_void
version_is_greater_mirror_of_is_less(lh_test_t *test)
{
    const lh_version_t older = lh_version_initializer(1, 2, 3);
    const lh_version_t newer = lh_version_initializer(1, 2, 4);
    lh_test_check_eq(test, lh_version_is_greater(&newer, &older), lh_bool_true);
    lh_test_check_eq(test, lh_version_is_greater(&older, &newer), lh_bool_false);
}

lh_void
version_is_compatible_stable_same_major_at_least(lh_test_t *test)
{
    const lh_version_t have = lh_version_initializer(1, 4, 0);
    const lh_version_t need = lh_version_initializer(1, 2, 9);
    lh_test_check_eq(test, lh_version_is_compatible(&have, &need), lh_bool_true);
}

lh_void
version_is_compatible_stable_lower_minor_rejected(lh_test_t *test)
{
    const lh_version_t have = lh_version_initializer(1, 1, 9);
    const lh_version_t need = lh_version_initializer(1, 2, 0);
    lh_test_check_eq(test, lh_version_is_compatible(&have, &need), lh_bool_false);
}

lh_void
version_is_compatible_stable_other_major_rejected(lh_test_t *test)
{
    const lh_version_t have = lh_version_initializer(2, 0, 0);
    const lh_version_t need = lh_version_initializer(1, 9, 9);
    lh_test_check_eq(test, lh_version_is_compatible(&have, &need), lh_bool_false);
}

lh_void
version_is_compatible_zero_major_same_minor_newer_patch(lh_test_t *test)
{
    const lh_version_t have = lh_version_initializer(0, 3, 1);
    const lh_version_t need = lh_version_initializer(0, 3, 0);
    lh_test_check_eq(test, lh_version_is_compatible(&have, &need), lh_bool_true);
}

lh_void
version_is_compatible_zero_major_other_minor_rejected(lh_test_t *test)
{
    const lh_version_t have = lh_version_initializer(0, 4, 0);
    const lh_version_t need = lh_version_initializer(0, 3, 0);
    lh_test_check_eq(test, lh_version_is_compatible(&have, &need), lh_bool_false);
}

lh_void
version_is_compatible_zero_major_older_patch_rejected(lh_test_t *test)
{
    const lh_version_t have = lh_version_initializer(0, 3, 0);
    const lh_version_t need = lh_version_initializer(0, 3, 1);
    lh_test_check_eq(test, lh_version_is_compatible(&have, &need), lh_bool_false);
}

lh_void
version_parse_parses_core_semver(lh_test_t *test)
{
    lh_version_t ver = {0};
    lh_test_require_eq(test, lh_version_parse("1.2.3", 5, &ver), lh_bool_true);
    lh_test_check_eq(test, lh_version_get_major(&ver), 1);
    lh_test_check_eq(test, lh_version_get_minor(&ver), 2);
    lh_test_check_eq(test, lh_version_get_patch(&ver), 3);
}

lh_void
version_parse_parses_zero_and_max(lh_test_t *test)
{
    lh_version_t ver = {0};
    lh_test_require_eq(test, lh_version_parse("0.0.0", 5, &ver), lh_bool_true);
    lh_test_check_eq(test, lh_version_equals(&ver, &ver), lh_bool_true);

    lh_test_require_eq(test, lh_version_parse("65535.255.255", 13, &ver), lh_bool_true);
    lh_test_check_eq(test, lh_version_get_major(&ver), 65535);
    lh_test_check_eq(test, lh_version_get_minor(&ver), 255);
    lh_test_check_eq(test, lh_version_get_patch(&ver), 255);
}

lh_void
version_parse_rejects_leading_zeros(lh_test_t *test)
{
    lh_version_t ver = lh_version_initializer(9, 9, 9);
    lh_test_check_eq(test, lh_version_parse("01.2.3", 6, &ver), lh_bool_false);
    lh_test_check_eq(test, lh_version_get_major(&ver), 9);
}

lh_void
version_parse_rejects_wrong_component_count(lh_test_t *test)
{
    lh_version_t ver = {0};
    lh_test_check_eq(test, lh_version_parse("1.2", 3, &ver), lh_bool_false);
    lh_test_check_eq(test, lh_version_parse("1.2.3.4", 7, &ver), lh_bool_false);
}

lh_void
version_parse_rejects_prerelease_and_build(lh_test_t *test)
{
    lh_version_t ver = {0};
    lh_test_check_eq(test, lh_version_parse("1.2.3-rc.1", 10, &ver), lh_bool_false);
    lh_test_check_eq(test, lh_version_parse("1.2.3+build", 11, &ver), lh_bool_false);
}

lh_void
version_parse_rejects_out_of_range(lh_test_t *test)
{
    lh_version_t ver = {0};
    lh_test_check_eq(test, lh_version_parse("65536.0.0", 9, &ver), lh_bool_false);
    lh_test_check_eq(test, lh_version_parse("1.256.0", 7, &ver), lh_bool_false);
    lh_test_check_eq(test, lh_version_parse("1.0.256", 7, &ver), lh_bool_false);
}

lh_void
version_format_writes_core_semver(lh_test_t *test)
{
    const lh_version_t ver = lh_version_initializer(1, 2, 3);
    lh_char_t buf[LH_VERSION_TEXT_MAX];
    const lh_usize_t written = lh_version_format(&ver, buf, sizeof(buf));
    lh_test_check_eq(test, written, 5U);
    lh_test_check_chars_eq(test, buf, written, "1.2.3");
}

lh_void
version_format_writes_max_and_refuses_short_buffer(lh_test_t *test)
{
    const lh_version_t ver = lh_version_initializer(65535, 255, 255);
    lh_char_t buf[LH_VERSION_TEXT_MAX];
    lh_test_check_eq(test, lh_version_format(&ver, buf, LH_VERSION_TEXT_MAX), 13U);
    lh_test_check_chars_eq(test, buf, 13, "65535.255.255");
    lh_test_check_eq(test, lh_version_format(&ver, buf, 12), 0U);
}

lh_void
version_format_roundtrip_via_parse(lh_test_t *test)
{
    const lh_version_t src = lh_version_initializer(12, 0, 9);
    lh_version_t dst = {0};
    lh_char_t buf[LH_VERSION_TEXT_MAX];
    const lh_usize_t n = lh_version_format(&src, buf, sizeof(buf));
    lh_test_require_ne(test, n, 0U);
    lh_test_require_eq(test, lh_version_parse(buf, n, &dst), lh_bool_true);
    lh_test_check_eq(test, lh_version_equals(&src, &dst), lh_bool_true);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(version_set, roundtrip_via_getters),
    lh_test_entry_of(version_set_major, keeps_minor_and_patch),
    lh_test_entry_of(version_set_minor, keeps_major_and_patch),
    lh_test_entry_of(version_set_patch, keeps_major_and_minor),
    lh_test_entry_of(version_getters, return_stored_components),
    lh_test_entry_of(version_is_at_least, greater_major),
    lh_test_entry_of(version_is_at_least, same_major_greater_minor),
    lh_test_entry_of(version_is_at_least, same_major_minor_greater_patch),
    lh_test_entry_of(version_is_at_least, equal_is_accepted),
    lh_test_entry_of(version_is_at_least, lower_major_rejected),
    lh_test_entry_of(version_is_at_least, same_major_lower_minor_rejected),
    lh_test_entry_of(version_is_at_least, same_major_minor_lower_patch_rejected),
    lh_test_entry_of(version_equals, matching_components),
    lh_test_entry_of(version_equals, mismatch_rejected),
    lh_test_entry_of(version_is_less, lower_is_strict),
    lh_test_entry_of(version_is_greater, mirror_of_is_less),
    lh_test_entry_of(version_is_compatible, stable_same_major_at_least),
    lh_test_entry_of(version_is_compatible, stable_lower_minor_rejected),
    lh_test_entry_of(version_is_compatible, stable_other_major_rejected),
    lh_test_entry_of(version_is_compatible, zero_major_same_minor_newer_patch),
    lh_test_entry_of(version_is_compatible, zero_major_other_minor_rejected),
    lh_test_entry_of(version_is_compatible, zero_major_older_patch_rejected),
    lh_test_entry_of(version_parse, parses_core_semver),
    lh_test_entry_of(version_parse, parses_zero_and_max),
    lh_test_entry_of(version_parse, rejects_leading_zeros),
    lh_test_entry_of(version_parse, rejects_wrong_component_count),
    lh_test_entry_of(version_parse, rejects_prerelease_and_build),
    lh_test_entry_of(version_parse, rejects_out_of_range),
    lh_test_entry_of(version_format, writes_core_semver),
    lh_test_entry_of(version_format, writes_max_and_refuses_short_buffer),
    lh_test_entry_of(version_format, roundtrip_via_parse),
};

const lh_test_list_t lh_core_version_tests = lh_test_list_initializer(entries);
