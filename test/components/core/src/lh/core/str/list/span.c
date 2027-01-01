#include <lh/core/str/list/span.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
str_list_span_stores_offset_and_size(lh_test_t *test)
{
    lh_str_list_span_t span;
    lh_str_list_span_init(&span, 7, 3);
    lh_test_check_eq(test, lh_str_list_span_get_offset(&span), 7u);
    lh_test_check_eq(test, lh_str_list_span_get_size(&span), 3u);
    lh_str_list_span_set_offset(&span, 9);
    lh_str_list_span_set_size(&span, 0);
    lh_test_check_eq(test, lh_str_list_span_get_offset(&span), 9u);
    lh_test_check_eq(test, lh_str_list_span_get_size(&span), 0u);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_list_span, stores_offset_and_size),
};

const lh_test_list_t lh_core_str_list_span_tests = lh_test_list_initializer(entries);
