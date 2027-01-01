#include <lh/test/items.h>

#include <lh/core/cast/static.h>

lh_bool_t
lh_test_items_check_at(lh_test_t *test, const lh_void *left, lh_usize_t left_count,
                       const lh_void *right, lh_usize_t right_count, lh_usize_t item_size,
                       lh_str_cptr file, lh_uint_t line, lh_str_cptr expression)
{
    const lh_byte_t *left_item = left;
    const lh_byte_t *right_item = right;
    const lh_usize_t places_count = test->places_count;

    for (lh_usize_t i = 0u; i < left_count && i < right_count; ++i)
    {
        lh_bool_t holds;

        lh_test_at(test, i);
        holds = lh_test_compare_at(
            test, lh_test_relation_eq, lh_test_value_from_bytes(left_item, item_size),
            lh_test_value_from_bytes(right_item, item_size), file, line, expression);
        /* Only the place named here: the caller's own stay. */
        test->places_count = places_count;
        if (!holds)
        {
            return lh_bool_false;
        }
        left_item += item_size;
        right_item += item_size;
    }
    return lh_test_compare_at(test, lh_test_relation_eq, lh_test_value_from_uint(left_count),
                              lh_test_value_from_uint(right_count), file, line, expression);
}
