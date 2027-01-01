/**
 * @file items.c
 * @brief Rows of numbers that are the same; broken.c has those that are not.
 */

#include <lh/test/items.h>
#include <lh/test/list.h>

lh_void
test_items_rows_of_any_type_are_compared(lh_test_t *test)
{
    const int numbers[] = {1, -2, 3};
    const lh_byte_t bytes[] = {0U, 255U};

    lh_test_check_items_eq(test, numbers, 3U, int, 1, -2, 3);
    lh_test_check_items_eq(test, bytes, 2U, lh_byte_t, 0U, 255U);
}

/* The index it names itself does not stay, and the caller's place does. */
lh_void
test_items_leave_the_places_of_the_caller(lh_test_t *test)
{
    const int numbers[] = {1, 2};
    const lh_usize_t round = 5U;

    lh_test_at(test, round);
    lh_test_check_items_eq(test, numbers, 2U, int, 1, 2);
    lh_test_require_eq(test, test->places_count, 1U);
    lh_test_check_text_eq(test, lh_test_place_get_label(&test->places[0]), "round");
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(test_items, rows_of_any_type_are_compared),
    lh_test_entry_of(test_items, leave_the_places_of_the_caller),
};

const lh_test_list_t lh_test_items_tests = lh_test_list_initializer(entries);
