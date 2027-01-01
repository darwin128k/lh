#include <lh/core/str/split/once.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_test_string_t
once_text(const lh_str_view_t *v)
{
    return lh_test_string_from_bytes(lh_str_view_get_data(v), lh_str_view_get_size(v));
}

lh_void
str_view_split_once_cuts_at_first_delim_only(lh_test_t *test)
{
    const lh_str_view_t v = lh_str_view_lit("a=b=c");
    lh_str_view_t head;
    lh_str_view_t tail;

    lh_test_require(test, lh_str_view_split_once(&v, '=', &head, &tail));
    lh_test_check_string_eq(test, once_text(&head), "a");
    lh_test_check_string_eq(test, once_text(&tail), "b=c");
}

lh_void
str_view_split_once_delim_at_edges_gives_empty_sides(lh_test_t *test)
{
    const lh_str_view_t leading = lh_str_view_lit("=v");
    const lh_str_view_t trailing = lh_str_view_lit("k=");
    const lh_str_view_t only = lh_str_view_lit("=");
    lh_str_view_t head;
    lh_str_view_t tail;

    lh_test_require(test, lh_str_view_split_once(&leading, '=', &head, &tail));
    lh_test_check(test, lh_str_view_is_empty(lh_addr_of(head)));
    lh_test_check_eq(test, lh_str_view_get_data(lh_addr_of(head)),
                     lh_str_view_get_data(lh_addr_of(leading)));
    lh_test_check_string_eq(test, once_text(&tail), "v");

    lh_test_require(test, lh_str_view_split_once(&trailing, '=', &head, &tail));
    lh_test_check_string_eq(test, once_text(&head), "k");
    lh_test_check(test, lh_str_view_is_empty(lh_addr_of(tail)));
    lh_test_check_eq(test, lh_str_view_get_data(lh_addr_of(tail)),
                     lh_str_view_get_end(lh_addr_of(trailing)));

    lh_test_require(test, lh_str_view_split_once(&only, '=', &head, &tail));
    lh_test_check(test, lh_str_view_is_empty(&head));
    lh_test_check(test, lh_str_view_is_empty(&tail));
}

lh_void
str_view_split_once_no_delim_leaves_outputs_untouched(lh_test_t *test)
{
    const lh_str_view_t v = lh_str_view_lit("abc");
    const lh_str_view_t empty = lh_str_view_empty();
    const lh_str_view_t marker = lh_str_view_lit("marker");
    lh_str_view_t head = marker;
    lh_str_view_t tail = marker;

    lh_test_check(test, !lh_str_view_split_once(&v, '=', &head, &tail));
    lh_test_check(test, !lh_str_view_split_once(&empty, '=', &head, &tail));
    lh_test_check_string_eq(test, once_text(&head), "marker");
    lh_test_check_string_eq(test, once_text(&tail), "marker");
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_view_split_once, cuts_at_first_delim_only),
    lh_test_entry_of(str_view_split_once, delim_at_edges_gives_empty_sides),
    lh_test_entry_of(str_view_split_once, no_delim_leaves_outputs_untouched),
};

const lh_test_list_t lh_core_str_split_once_tests = lh_test_list_initializer(entries);
