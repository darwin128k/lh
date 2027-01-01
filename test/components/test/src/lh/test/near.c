/**
 * @file near.c
 * @brief Floating-point checks that hold at the edge.
 */

#include <float.h>
#include <math.h>

#include <lh/test/list.h>
#include <lh/test/near.h>

lh_void
test_near_floats_are_equal_within_four_steps(lh_test_t *test)
{
    const lh_float_t smallest = nextafterf(0.0f, 1.0f);

    lh_test_check_float_eq(test, 1.0f, 1.0f + 4.0f * FLT_EPSILON);
    lh_test_check_float_eq(test, 0.0f, -0.0f);
    /* One step to zero, one away from it. */
    lh_test_check_float_eq(test, -smallest, smallest);
}

lh_void
test_near_includes_its_distance(lh_test_t *test)
{
    lh_test_check_near(test, 1.0, 1.5, 0.5);
    lh_test_check_near(test, 1.5, 1.0, 0.5);
    lh_test_check_near(test, HUGE_VAL, HUGE_VAL, 0.0);
}

lh_void
test_near_reals_follow_their_operators(lh_test_t *test)
{
    lh_test_check_real_eq(test, 0.5, 0.5);
    lh_test_check_real_ne(test, 0.5, 0.25);
    lh_test_check_real_lt(test, 0.25, 0.5);
    lh_test_check_real_le(test, 0.5, 0.5);
    lh_test_check_real_gt(test, 0.5, 0.25);
    lh_test_check_real_ge(test, 0.5, 0.5);
}

lh_void
test_near_a_place_is_shown_in_thousandths(lh_test_t *test)
{
    lh_test_check_eq(test, lh_test_near_get_thousandths(1.5), 1500);
    lh_test_check_eq(test, lh_test_near_get_thousandths(-0.25), -250);
    lh_test_check_eq(test, lh_test_near_get_thousandths(HUGE_VAL), 1000000000000000000LL);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(test_near, floats_are_equal_within_four_steps),
    lh_test_entry_of(test_near, includes_its_distance),
    lh_test_entry_of(test_near, reals_follow_their_operators),
    lh_test_entry_of(test_near, a_place_is_shown_in_thousandths),
};

const lh_test_list_t lh_test_near_tests = lh_test_list_initializer(entries);
