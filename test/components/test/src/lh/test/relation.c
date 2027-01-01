/**
 * @file relation.c
 * @brief The six relations on a smaller, an equal and a greater left side.
 */

#include <lh/test/list.h>
#include <lh/test/relation.h>
#include <lh/test/string.h>

lh_test_string_t
test_relation_holding(lh_test_value_t left, lh_test_value_t right)
{
    static const lh_test_relation_t relations[] = {lh_test_relation_eq, lh_test_relation_ne,
                                                   lh_test_relation_lt, lh_test_relation_le,
                                                   lh_test_relation_gt, lh_test_relation_ge};
    lh_test_string_t result = lh_test_string_from(lh_null);

    for (lh_usize_t i = 0U; i < sizeof(relations) / sizeof(relations[0]); ++i)
    {
        lh_test_string_append_char(&result,
                                   lh_test_relation_holds(relations[i], &left, &right) ? '1' : '0');
    }
    return result;
}

lh_void
test_relation_each_holds_where_its_operator_does(lh_test_t *test)
{
    const lh_test_value_t two = lh_test_value_from_sint(2);

    /* In the order == != < <= > >=. */
    lh_test_check_string_eq(test, test_relation_holding(lh_test_value_from_sint(1), two), "011100");
    lh_test_check_string_eq(test, test_relation_holding(lh_test_value_from_sint(2), two), "100101");
    lh_test_check_string_eq(test, test_relation_holding(lh_test_value_from_sint(3), two), "010011");
}

lh_void
test_relation_none_holds_between_different_families(lh_test_t *test)
{
    lh_test_check_string_eq(
        test, test_relation_holding(lh_test_value_from_uint(0), lh_test_value_from_ptr(lh_null)),
        "000000");
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(test_relation, each_holds_where_its_operator_does),
    lh_test_entry_of(test_relation, none_holds_between_different_families),
};

const lh_test_list_t lh_test_relation_tests = lh_test_list_initializer(entries);
