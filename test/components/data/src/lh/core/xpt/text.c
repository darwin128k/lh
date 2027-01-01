/**
 * @file text.c
 * @brief The printable-ASCII test that tells text columns from numeric ones.
 */

#include <lh/core/xpt/text.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_memory_view_t
text_view_of(const lh_test_string_t *bytes)
{
    lh_memory_view_t view;
    lh_memory_view_init(&view, bytes->data, bytes->size);
    return view;
}

lh_void
xpt_text_is_printable_accepts_the_whole_printable_range(lh_test_t *test)
{
    lh_test_string_t bytes = {0};

    lh_test_string_append(&bytes, " ");
    lh_test_string_append(&bytes, "~");
    lh_test_string_append(&bytes, "0");
    lh_test_string_append(&bytes, "a");
    const lh_memory_view_t view = text_view_of(&bytes);

    lh_test_check(test, lh_xpt_text_is_printable(&view));
}

lh_void
xpt_text_is_printable_accepts_an_empty_cell(lh_test_t *test)
{
    lh_memory_view_t view;
    lh_memory_view_init_empty(&view);

    lh_test_check(test, lh_xpt_text_is_printable(&view));
}

lh_void
xpt_text_is_printable_refuses_a_byte_below_space_or_above_tilde(lh_test_t *test)
{
    const lh_test_string_t below = lh_test_string_from_bytes("\x1F", 1);
    const lh_test_string_t del = lh_test_string_from_bytes("\x7F", 1);
    const lh_test_string_t high = lh_test_string_from_bytes("\x80", 1);
    const lh_test_string_t nul = lh_test_string_from_bytes("\x00", 1);
    const lh_memory_view_t below_view = text_view_of(&below);
    const lh_memory_view_t del_view = text_view_of(&del);
    const lh_memory_view_t high_view = text_view_of(&high);
    const lh_memory_view_t nul_view = text_view_of(&nul);

    lh_test_check(test, !lh_xpt_text_is_printable(&below_view));
    lh_test_check(test, !lh_xpt_text_is_printable(&del_view));
    lh_test_check(test, !lh_xpt_text_is_printable(&high_view));
    lh_test_check(test, !lh_xpt_text_is_printable(&nul_view));
}

lh_void
xpt_text_is_printable_finds_one_bad_byte_anywhere_in_a_long_cell(lh_test_t *test)
{
    lh_test_string_t bytes = lh_test_string_from_char('x', 96);
    lh_memory_view_t view = text_view_of(&bytes);
    lh_test_check(test, lh_xpt_text_is_printable(&view));

    bytes.data[1] = '\x1F';
    view = text_view_of(&bytes);
    lh_test_check(test, !lh_xpt_text_is_printable(&view));

    bytes.data[1] = 'x';
    bytes.data[70] = '\x7F';
    view = text_view_of(&bytes);
    lh_test_check(test, !lh_xpt_text_is_printable(&view));

    bytes.data[70] = 'x';
    bytes.data[95] = '\x00';
    view = text_view_of(&bytes);
    lh_test_check(test, !lh_xpt_text_is_printable(&view));
}

lh_void
xpt_text_is_printable_refuses_a_null_view(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_xpt_text_is_printable(lh_null));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(xpt_text_is_printable, accepts_the_whole_printable_range),
    lh_test_entry_of(xpt_text_is_printable, accepts_an_empty_cell),
    lh_test_entry_of(xpt_text_is_printable, refuses_a_byte_below_space_or_above_tilde),
    lh_test_entry_of(xpt_text_is_printable, finds_one_bad_byte_anywhere_in_a_long_cell),
    lh_test_entry_of(xpt_text_is_printable, refuses_a_null_view),
};

const lh_test_list_t lh_core_xpt_text_tests = lh_test_list_initializer(entries);
