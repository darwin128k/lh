/**
 * @file header.c
 * @brief Finding and reading the `HEADER RECORD*******` lines of an XPORT file.
 */

#include <string.h>

#include <lh/core/xpt/header.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

static const char k_marker[] = "HEADER RECORD*******";
static const char k_namestr[] = "NAMESTR HEADER RECORD!!!!!!!";
static const char k_obs[] = "OBS     HEADER RECORD!!!!!!!";

/* A record of spaces with the marker and then @p name. */
lh_void
append_record(lh_test_block_t *bytes, const char *name)
{
    lh_test_block_t record = lh_test_block_from_byte(' ', 80U);

    memcpy(record.data, k_marker, strlen(k_marker));
    memcpy(&record.data[strlen(k_marker)], name, strlen(name));
    lh_test_block_append(bytes, record.data, record.size);
}

lh_memory_view_t
header_view_of(const lh_test_block_t *bytes)
{
    lh_memory_view_t view;
    lh_memory_view_init(&view, bytes->data, bytes->size);
    return view;
}

lh_void
xpt_header_find_returns_the_offset_of_the_named_record(lh_test_t *test)
{
    lh_test_block_t bytes = {0};
    append_record(&bytes, "LIBRARY HEADER RECORD!!!!!!!");
    append_record(&bytes, k_namestr);
    append_record(&bytes, k_obs);
    const lh_memory_view_t view = header_view_of(&bytes);

    lh_test_check_eq(test, lh_xpt_header_find(&view, lh_str_view_lit("LIBRARY HEADE")), 0U);
    lh_test_check_eq(test, lh_xpt_header_find(&view, lh_str_view_lit("NAMESTR HEADE")), 80U);
    lh_test_check_eq(test, lh_xpt_header_find(&view, lh_str_view_lit("OBS     HEAD")), 160U);
}

lh_void
xpt_header_find_keeps_the_last_record_of_that_name(lh_test_t *test)
{
    lh_test_block_t bytes = {0};
    append_record(&bytes, k_namestr);
    append_record(&bytes, k_obs);
    append_record(&bytes, k_namestr);
    const lh_memory_view_t view = header_view_of(&bytes);

    lh_test_check_eq(test, lh_xpt_header_find(&view, lh_str_view_lit("NAMESTR HEADE")), 160U);
}

lh_void
xpt_header_find_reports_no_record_at_all(lh_test_t *test)
{
    const lh_test_block_t bytes = lh_test_block_from_byte('A', 400U);
    const lh_memory_view_t view = header_view_of(&bytes);

    lh_test_check_eq(test, lh_xpt_header_find(&view, lh_str_view_lit("NAMESTR HEADE")),
                     LH_XPT_HEADER_INVALID);
}

lh_void
xpt_header_has_name_compares_the_bytes_at_offset_twenty(lh_test_t *test)
{
    lh_test_block_t bytes = {0};
    append_record(&bytes, k_namestr);
    const lh_memory_view_t view = header_view_of(&bytes);

    lh_test_check(test, lh_xpt_header_has_name(&view, 0U, lh_str_view_lit("NAMESTR HEADE")));
    /* One byte more is one byte more of the record to match, and it matches too. */
    lh_test_check(test, lh_xpt_header_has_name(&view, 0U, lh_str_view_lit("NAMESTR HEADER")));
    lh_test_check(test, !lh_xpt_header_has_name(&view, 0U, lh_str_view_lit("OBS     HEAD")));
    lh_test_check(test, !lh_xpt_header_has_name(&view, 0U, lh_str_view_lit("NAMESTR HEADE ")));
}

lh_void
xpt_header_has_name_refuses_a_record_that_runs_past_the_end(lh_test_t *test)
{
    lh_test_block_t bytes = {0};
    append_record(&bytes, k_namestr);
    const lh_memory_view_t view = header_view_of(&bytes);

    lh_test_check(test, !lh_xpt_header_has_name(&view, 75U, lh_str_view_lit("NAMESTR HEADE")));
    lh_test_check(test, !lh_xpt_header_has_name(&view, 80U, lh_str_view_lit("NAMESTR HEADE")));
}

lh_void
xpt_header_get_nvars_reads_the_right_aligned_decimal_at_offset_54(lh_test_t *test)
{
    lh_test_block_t bytes = {0};
    append_record(&bytes, k_namestr);

    memcpy(&bytes.data[54], "  12", 4U);
    lh_memory_view_t view = header_view_of(&bytes);
    lh_test_check_eq(test, lh_xpt_header_get_nvars(&view, 0U), 12U);

    memcpy(&bytes.data[54], "0012", 4U);
    view = header_view_of(&bytes);
    lh_test_check_eq(test, lh_xpt_header_get_nvars(&view, 0U), 12U);

    memcpy(&bytes.data[54], "9999", 4U);
    view = header_view_of(&bytes);
    lh_test_check_eq(test, lh_xpt_header_get_nvars(&view, 0U), 9999U);
}

lh_void
xpt_header_get_nvars_reports_zero_when_the_field_is_not_a_number(lh_test_t *test)
{
    lh_test_block_t bytes = {0};
    append_record(&bytes, k_namestr);

    memcpy(&bytes.data[54], "    ", 4U);
    lh_memory_view_t view = header_view_of(&bytes);
    lh_test_check_eq(test, lh_xpt_header_get_nvars(&view, 0U), 0U);

    memcpy(&bytes.data[54], "1 2 ", 4U);
    view = header_view_of(&bytes);
    lh_test_check_eq(test, lh_xpt_header_get_nvars(&view, 0U), 0U);

    memcpy(&bytes.data[54], "12x4", 4U);
    view = header_view_of(&bytes);
    lh_test_check_eq(test, lh_xpt_header_get_nvars(&view, 0U), 0U);

    lh_test_check_eq(test, lh_xpt_header_get_nvars(&view, 70U), 0U);
    lh_test_check_eq(test, lh_xpt_header_get_nvars(&view, 400U), 0U);
}

lh_void
xpt_header_refuses_a_null_view(lh_test_t *test)
{
    lh_test_check_death_of_assert(test,
                                  lh_xpt_header_find(lh_null, lh_str_view_lit("NAMESTR HEADE")));
    lh_test_check_death_of_assert(test, lh_xpt_header_get_nvars(lh_null, 0U));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(xpt_header_find, returns_the_offset_of_the_named_record),
    lh_test_entry_of(xpt_header_find, keeps_the_last_record_of_that_name),
    lh_test_entry_of(xpt_header_find, reports_no_record_at_all),
    lh_test_entry_of(xpt_header_has_name, compares_the_bytes_at_offset_twenty),
    lh_test_entry_of(xpt_header_has_name, refuses_a_record_that_runs_past_the_end),
    lh_test_entry_of(xpt_header_get_nvars, reads_the_right_aligned_decimal_at_offset_54),
    lh_test_entry_of(xpt_header_get_nvars, reports_zero_when_the_field_is_not_a_number),
    lh_test_entry_of(xpt_header, refuses_a_null_view),
};

const lh_test_list_t lh_core_xpt_header_tests = lh_test_list_initializer(entries);
