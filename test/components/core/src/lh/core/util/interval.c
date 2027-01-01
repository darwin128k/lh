#include <lh/core/numeric/fixed/limits.h>
#include <lh/core/numeric/fixed/types.h>
#include <lh/core/util/interval.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
interval_closed_validity(lh_test_t *test)
{
    lh_test_check(test, lh_interval_closed_is_valid(5, 5));
    lh_test_check(test, lh_interval_closed_is_valid(4, 5));
    lh_test_check(test, !lh_interval_closed_is_valid(6, 5));
}

lh_void
interval_lopen_validity(lh_test_t *test)
{
    lh_test_check(test, lh_interval_lopen_is_valid(4, 5));
    lh_test_check(test, !lh_interval_lopen_is_valid(5, 5));
    lh_test_check(test, !lh_interval_lopen_is_valid(6, 5));
}

lh_void
interval_ropen_validity(lh_test_t *test)
{
    lh_test_check(test, lh_interval_ropen_is_valid(4, 5));
    lh_test_check(
        test, lh_interval_ropen_is_valid(5, 5)); // [5, 5) is the empty range - valid, not reversed
    lh_test_check(test, !lh_interval_ropen_is_valid(6, 5));
}

lh_void
interval_open_validity(lh_test_t *test)
{
    lh_test_check(test, lh_interval_open_is_valid(4, 5));
    lh_test_check(test, !lh_interval_open_is_valid(5, 5));
    lh_test_check(test, !lh_interval_open_is_valid(6, 5));
}

lh_void
interval_closed_contains_value(lh_test_t *test)
{
    lh_test_check(test, lh_interval_closed_contains_value(4, 6, 4));
    lh_test_check(test, lh_interval_closed_contains_value(4, 6, 5));
    lh_test_check(test, lh_interval_closed_contains_value(4, 6, 6));
    lh_test_check(test, !lh_interval_closed_contains_value(4, 6, 3));
    lh_test_check(test, !lh_interval_closed_contains_value(4, 6, 7));
}

lh_void
interval_lopen_contains_value(lh_test_t *test)
{
    lh_test_check(test, !lh_interval_lopen_contains_value(4, 6, 4));
    lh_test_check(test, lh_interval_lopen_contains_value(4, 6, 5));
    lh_test_check(test, lh_interval_lopen_contains_value(4, 6, 6));
    lh_test_check(test, !lh_interval_lopen_contains_value(4, 6, 3));
    lh_test_check(test, !lh_interval_lopen_contains_value(4, 6, 7));
}

lh_void
interval_ropen_contains_value(lh_test_t *test)
{
    lh_test_check(test, lh_interval_ropen_contains_value(4, 6, 4));
    lh_test_check(test, lh_interval_ropen_contains_value(4, 6, 5));
    lh_test_check(test, !lh_interval_ropen_contains_value(4, 6, 6));
    lh_test_check(test, !lh_interval_ropen_contains_value(4, 6, 3));
    lh_test_check(test, !lh_interval_ropen_contains_value(4, 6, 7));
}

lh_void
interval_open_contains_value(lh_test_t *test)
{
    lh_test_check(test, !lh_interval_open_contains_value(4, 6, 4));
    lh_test_check(test, lh_interval_open_contains_value(4, 6, 5));
    lh_test_check(test, !lh_interval_open_contains_value(4, 6, 6));
    lh_test_check(test, !lh_interval_open_contains_value(4, 6, 3));
    lh_test_check(test, !lh_interval_open_contains_value(4, 6, 7));
}

lh_void
interval_closed_contains_range(lh_test_t *test)
{
    lh_test_check(test, lh_interval_closed_contains_range(2, 8, 2, 8));
    lh_test_check(test, lh_interval_closed_contains_range(2, 8, 3, 7));
    lh_test_check(test, !lh_interval_closed_contains_range(2, 8, 1, 7));
    lh_test_check(test, !lh_interval_closed_contains_range(2, 8, 3, 9));
}

lh_void
interval_lopen_contains_range(lh_test_t *test)
{
    lh_test_check(test, lh_interval_lopen_contains_range(2, 8, 2, 8));
    lh_test_check(test, lh_interval_lopen_contains_range(2, 8, 3, 7));
    lh_test_check(test, !lh_interval_lopen_contains_range(2, 8, 1, 7));
    lh_test_check(test, !lh_interval_lopen_contains_range(2, 8, 3, 9));
}

lh_void
interval_ropen_contains_range(lh_test_t *test)
{
    lh_test_check(test, lh_interval_ropen_contains_range(2, 8, 2, 8));
    lh_test_check(test, lh_interval_ropen_contains_range(2, 8, 3, 7));
    lh_test_check(test, !lh_interval_ropen_contains_range(2, 8, 1, 7));
    lh_test_check(test, !lh_interval_ropen_contains_range(2, 8, 3, 9));
}

lh_void
interval_ropen_contains_range_by_size(lh_test_t *test)
{
    lh_test_check(test, lh_interval_ropen_contains_range_by_size(2, 8, 2, 6));
    lh_test_check(test, lh_interval_ropen_contains_range_by_size(2, 8, 3, 4));
    lh_test_check(test, !lh_interval_ropen_contains_range_by_size(2, 8, 1, 4));
    lh_test_check(test, !lh_interval_ropen_contains_range_by_size(2, 8, 3, 6));
    lh_test_check(test, !lh_interval_ropen_contains_range_by_size(2, 8, 9, 0));
}

lh_void
interval_ropen_contains_range_by_size_empty_range_up_to_the_end(lh_test_t *test)
{
    lh_test_check(test, lh_interval_ropen_contains_range_by_size(0U, 0U, 0U, 0U));
    lh_test_check(test, lh_interval_ropen_contains_range_by_size(0U, 8U, 8U, 0U));
    lh_test_check(test, !lh_interval_ropen_contains_range_by_size(0U, 8U, 8U, 1U));
}

lh_void
interval_ropen_contains_range_by_size_end_never_wraps(lh_test_t *test)
{
    const lh_u64_t max = LH_U64_T_MAX;

    lh_test_check(test, !lh_interval_ropen_contains_range_by_size(0U, 8U, 4U, max));
    lh_test_check(test, !lh_interval_ropen_contains_range_by_size(0U, 8U, max, 2U));
    lh_test_check(test, !lh_interval_ropen_contains_range_by_size(0U, 8U, max, max));
    lh_test_check(test, lh_interval_ropen_contains_range_by_size(0U, max, max - 1U, 1U));
    lh_test_check(test, !lh_interval_ropen_contains_range_by_size(0U, max, max - 1U, 2U));
}

lh_void
interval_open_contains_range(lh_test_t *test)
{
    lh_test_check(test, lh_interval_open_contains_range(2, 8, 2, 8));
    lh_test_check(test, lh_interval_open_contains_range(2, 8, 3, 7));
    lh_test_check(test, !lh_interval_open_contains_range(2, 8, 1, 7));
    lh_test_check(test, !lh_interval_open_contains_range(2, 8, 3, 9));
}

lh_void
interval_closed_overlaps_range(lh_test_t *test)
{
    lh_test_check(test, lh_interval_closed_overlaps_range(2, 6, 4, 8));
    lh_test_check(test, lh_interval_closed_overlaps_range(2, 6, 6, 9));
    lh_test_check(test, !lh_interval_closed_overlaps_range(2, 6, 7, 9));
}

lh_void
interval_lopen_overlaps_range(lh_test_t *test)
{
    lh_test_check(test, lh_interval_lopen_overlaps_range(2, 6, 4, 8));
    lh_test_check(test, !lh_interval_lopen_overlaps_range(2, 6, 6, 9));
    lh_test_check(test, !lh_interval_lopen_overlaps_range(2, 6, 7, 9));
}

lh_void
interval_ropen_overlaps_range(lh_test_t *test)
{
    lh_test_check(test, lh_interval_ropen_overlaps_range(2, 6, 4, 8));
    lh_test_check(test, !lh_interval_ropen_overlaps_range(2, 6, 6, 9));
    lh_test_check(test, !lh_interval_ropen_overlaps_range(2, 6, 7, 9));
}

lh_void
interval_open_overlaps_range(lh_test_t *test)
{
    lh_test_check(test, lh_interval_open_overlaps_range(2, 6, 4, 8));
    lh_test_check(test, !lh_interval_open_overlaps_range(2, 6, 6, 9));
    lh_test_check(test, !lh_interval_open_overlaps_range(2, 6, 7, 9));
}

lh_void
interval_closed_is_add_overflow(lh_test_t *test)
{
    lh_test_check(test, !lh_interval_closed_is_add_overflow(5, 4, 0, 10));
    lh_test_check(test, lh_interval_closed_is_add_overflow(8, 3, 0, 10));
    lh_test_check(test, lh_interval_closed_is_add_overflow(1, -2, 0, 10));
}

lh_void
interval_lopen_is_add_overflow(lh_test_t *test)
{
    lh_test_check(test, !lh_interval_lopen_is_add_overflow(5, 4, 0, 10));
    lh_test_check(test, lh_interval_lopen_is_add_overflow(8, 3, 0, 10));
    lh_test_check(test, lh_interval_lopen_is_add_overflow(1, -1, 0, 10));
}

lh_void
interval_ropen_is_add_overflow(lh_test_t *test)
{
    lh_test_check(test, !lh_interval_ropen_is_add_overflow(4, 5, 0, 10));
    lh_test_check(test, lh_interval_ropen_is_add_overflow(5, 5, 0, 10));
    lh_test_check(test, lh_interval_ropen_is_add_overflow(1, -2, 0, 10));
}

lh_void
interval_open_is_add_overflow(lh_test_t *test)
{
    lh_test_check(test, !lh_interval_open_is_add_overflow(4, 5, 0, 10));
    lh_test_check(test, lh_interval_open_is_add_overflow(5, 5, 0, 10));
    lh_test_check(test, lh_interval_open_is_add_overflow(1, -1, 0, 10));
}

lh_void
interval_closed_is_sub_overflow(lh_test_t *test)
{
    lh_test_check(test, !lh_interval_closed_is_sub_overflow(8, 3, 0, 10));
    lh_test_check(test, lh_interval_closed_is_sub_overflow(1, 3, 0, 10));
}

lh_void
interval_lopen_is_sub_overflow(lh_test_t *test)
{
    lh_test_check(test, !lh_interval_lopen_is_sub_overflow(8, 3, 0, 10));
    lh_test_check(test, lh_interval_lopen_is_sub_overflow(3, 3, 0, 10));
}

lh_void
interval_ropen_is_sub_overflow(lh_test_t *test)
{
    lh_test_check(test, !lh_interval_ropen_is_sub_overflow(8, 3, 0, 10));
    lh_test_check(test, lh_interval_ropen_is_sub_overflow(1, -9, 0, 10));
}

lh_void
interval_open_is_sub_overflow(lh_test_t *test)
{
    lh_test_check(test, !lh_interval_open_is_sub_overflow(8, 3, 0, 10));
    lh_test_check(test, lh_interval_open_is_sub_overflow(1, -9, 0, 10));
}

lh_void
interval_closed_is_mul_overflow(lh_test_t *test)
{
    lh_test_check(test, !lh_interval_closed_is_mul_overflow(2, 5, 0, 10));
    lh_test_check(test, lh_interval_closed_is_mul_overflow(2, 6, 0, 10));
}

lh_void
interval_lopen_is_mul_overflow(lh_test_t *test)
{
    lh_test_check(test, !lh_interval_lopen_is_mul_overflow(2, 5, 0, 10));
    lh_test_check(test, lh_interval_lopen_is_mul_overflow(0, 5, 0, 10));
}

lh_void
interval_ropen_is_mul_overflow(lh_test_t *test)
{
    lh_test_check(test, !lh_interval_ropen_is_mul_overflow(2, 4, 0, 10));
    lh_test_check(test, lh_interval_ropen_is_mul_overflow(2, 5, 0, 10));
}

lh_void
interval_open_is_mul_overflow(lh_test_t *test)
{
    lh_test_check(test, !lh_interval_open_is_mul_overflow(2, 4, 0, 10));
    lh_test_check(test, lh_interval_open_is_mul_overflow(1, 10, 0, 10));
}

lh_void
interval_closed_is_div_overflow(lh_test_t *test)
{
    lh_test_check(test, !lh_interval_closed_is_div_overflow(10, 2, 0, 10));
    lh_test_check(test, lh_interval_closed_is_div_overflow(10, 0, 0, 10));
}

lh_void
interval_lopen_is_div_overflow(lh_test_t *test)
{
    lh_test_check(test, !lh_interval_lopen_is_div_overflow(10, 2, 0, 10));
    lh_test_check(test, lh_interval_lopen_is_div_overflow(1, 2, 0, 10));
}

lh_void
interval_ropen_is_div_overflow(lh_test_t *test)
{
    lh_test_check(test, !lh_interval_ropen_is_div_overflow(10, 2, 0, 10));
    lh_test_check(test, lh_interval_ropen_is_div_overflow(10, 1, 0, 10));
}

lh_void
interval_open_is_div_overflow(lh_test_t *test)
{
    lh_test_check(test, !lh_interval_open_is_div_overflow(10, 2, 0, 10));
    lh_test_check(test, lh_interval_open_is_div_overflow(10, 1, 0, 10));
}

lh_void
interval_negative_ranges_contains_and_overlap(lh_test_t *test)
{
    lh_test_check(test, lh_interval_closed_contains_value(-10, -2, -6));
    lh_test_check(test, !lh_interval_open_contains_value(-10, -2, -10));
    lh_test_check(test, !lh_interval_open_contains_value(-10, -2, -2));
    lh_test_check(test, lh_interval_open_overlaps_range(-10, -2, -5, -1));
    lh_test_check(test, !lh_interval_open_overlaps_range(-10, -2, -2, 3));
}

lh_void
interval_negative_ranges_add_overflow_closed(lh_test_t *test)
{
    lh_test_check(test, !lh_interval_closed_is_add_overflow(-7, 1, -10, -2)); // -6 inside [-10, -2]
    lh_test_check(test, lh_interval_closed_is_add_overflow(-3, 2, -10, -2));  // -1 > -2
    lh_test_check(test, lh_interval_closed_is_add_overflow(-9, -2, -10, -2)); // -11 < -10
}

lh_void
interval_negative_ranges_add_overflow_open(lh_test_t *test)
{
    lh_test_check(test, !lh_interval_open_is_add_overflow(-7, 1, -10, -2)); // -6 inside (-10, -2)
    lh_test_check(test, lh_interval_open_is_add_overflow(-3, 1, -10, -2));  // -2 hits open max
    lh_test_check(test, lh_interval_open_is_add_overflow(-9, -1, -10, -2)); // -10 hits open min
}

lh_void
interval_negative_ranges_sub_overflow_closed(lh_test_t *test)
{
    lh_test_check(test, !lh_interval_closed_is_sub_overflow(-5, -2, -10, -2)); // -3 inside
    lh_test_check(test, lh_interval_closed_is_sub_overflow(-3, -2, -10, -2));  // -1 > -2
    lh_test_check(test, lh_interval_closed_is_sub_overflow(-9, 2, -10, -2));   // -11 < -10
}

lh_void
interval_negative_ranges_sub_overflow_open(lh_test_t *test)
{
    lh_test_check(test, !lh_interval_open_is_sub_overflow(-5, -2, -10, -2)); // -3 inside
    lh_test_check(test, lh_interval_open_is_sub_overflow(-4, -2, -10, -2));  // -2 hits open max
    lh_test_check(test, lh_interval_open_is_sub_overflow(-9, 1, -10, -2));   // -10 hits open min
}

lh_void
interval_negative_ranges_mul_overflow_negative_b(lh_test_t *test)
{
    lh_test_check(test, !lh_interval_closed_is_mul_overflow(-2, -2, 0, 10)); // 4 inside
    lh_test_check(test, lh_interval_closed_is_mul_overflow(-6, -2, 0, 10));  // 12 > 10
    lh_test_check(test, lh_interval_lopen_is_mul_overflow(
                            1, -1, -10, -1)); // -1 hits closed upper bound for lopen
}

lh_void
interval_negative_ranges_mul_overflow_mixed_sign_bounds(lh_test_t *test)
{
    lh_test_check(test, !lh_interval_closed_is_mul_overflow(-3, 2, -10, 10));  // -6 inside
    lh_test_check(test, !lh_interval_closed_is_mul_overflow(-3, -2, -10, 10)); // 6 inside
    lh_test_check(test, lh_interval_open_is_mul_overflow(5, -2, -10, 10));     // -10 hits open min
    lh_test_check(test, lh_interval_open_is_mul_overflow(5, 2, -10, 10));      // 10 hits open max
}

lh_void
interval_negative_ranges_div_overflow_negative_values(lh_test_t *test)
{
    lh_test_check(test, !lh_interval_closed_is_div_overflow(-10, 2, -10, -2));  // -5 inside
    lh_test_check(test, !lh_interval_closed_is_div_overflow(-10, -2, -10, 10)); // 5 inside
    lh_test_check(test, lh_interval_closed_is_div_overflow(-10, 0, -10, 10));   // division by zero
    lh_test_check(test, lh_interval_open_is_div_overflow(-4, 2, -10, -2));      // -2 hits open max
}

// Binary search tests

struct test_kv
{
    unsigned int from;
    unsigned int to;
};

typedef struct test_kv test_kv_t;
typedef struct test_kv test_kv_t;

// Simple sorted table for testing: indices 0-4 contain data
static const test_kv_t test_table[] = {
    {10U, 100U}, // index 0
    {20U, 200U}, // index 1
    {30U, 300U}, // index 2
    {40U, 400U}, // index 3
    {50U, 500U}, // index 4
};

// Closed interval [0, n] tests
lh_void
interval_closed_binary_search_found(lh_test_t *test)
{
    test_kv_t result;
    int found;

    lh_interval_closed_binary_search(unsigned int, test_table, 4, 10U, from, result, found);
    lh_test_check_eq(test, found, 1);
    lh_test_check_eq(test, result.from, 10U);
    lh_test_check_eq(test, result.to, 100U);

    lh_interval_closed_binary_search(unsigned int, test_table, 4, 30U, from, result, found);
    lh_test_check_eq(test, found, 1);
    lh_test_check_eq(test, result.from, 30U);
    lh_test_check_eq(test, result.to, 300U);

    lh_interval_closed_binary_search(unsigned int, test_table, 4, 50U, from, result, found);
    lh_test_check_eq(test, found, 1);
    lh_test_check_eq(test, result.from, 50U);
    lh_test_check_eq(test, result.to, 500U);
}

lh_void
interval_closed_binary_search_not_found(lh_test_t *test)
{
    test_kv_t result;
    int found;

    lh_interval_closed_binary_search(unsigned int, test_table, 4, 5U, from, result, found);
    lh_test_check_eq(test, found, 0);

    lh_interval_closed_binary_search(unsigned int, test_table, 4, 25U, from, result, found);
    lh_test_check_eq(test, found, 0);

    lh_interval_closed_binary_search(unsigned int, test_table, 4, 60U, from, result, found);
    lh_test_check_eq(test, found, 0);
}

lh_void
interval_closed_binary_search_edge_cases(lh_test_t *test)
{
    test_kv_t result;
    int found;

    // Single element table - found
    lh_interval_closed_binary_search(unsigned int, test_table, 0, 10U, from, result, found);
    lh_test_check_eq(test, found, 1);
    lh_test_check_eq(test, result.from, 10U);

    // Single element table - not found
    lh_interval_closed_binary_search(unsigned int, test_table, 0, 20U, from, result, found);
    lh_test_check_eq(test, found, 0);
}

// Left-open interval (0, n] tests
lh_void
interval_lopen_binary_search_found(lh_test_t *test)
{
    test_kv_t result;
    int found;

    // Indices 1-4 are valid in (0, 4]
    lh_interval_lopen_binary_search(unsigned int, test_table, 4, 20U, from, result, found);
    lh_test_check_eq(test, found, 1);
    lh_test_check_eq(test, result.from, 20U);
    lh_test_check_eq(test, result.to, 200U);

    lh_interval_lopen_binary_search(unsigned int, test_table, 4, 30U, from, result, found);
    lh_test_check_eq(test, found, 1);
    lh_test_check_eq(test, result.from, 30U);
    lh_test_check_eq(test, result.to, 300U);

    lh_interval_lopen_binary_search(unsigned int, test_table, 4, 50U, from, result, found);
    lh_test_check_eq(test, found, 1);
    lh_test_check_eq(test, result.from, 50U);
    lh_test_check_eq(test, result.to, 500U);
}

lh_void
interval_lopen_binary_search_not_found(lh_test_t *test)
{
    test_kv_t result;
    int found;

    // Index 0 is excluded in (0, 4]
    lh_interval_lopen_binary_search(unsigned int, test_table, 4, 10U, from, result, found);
    lh_test_check_eq(test, found, 0);

    lh_interval_lopen_binary_search(unsigned int, test_table, 4, 25U, from, result, found);
    lh_test_check_eq(test, found, 0);

    lh_interval_lopen_binary_search(unsigned int, test_table, 4, 60U, from, result, found);
    lh_test_check_eq(test, found, 0);
}

// Right-open interval [0, n) tests
lh_void
interval_ropen_binary_search_found(lh_test_t *test)
{
    test_kv_t result;
    int found;

    // Indices 0-4 are valid in [0, 5)
    lh_interval_ropen_binary_search(unsigned int, test_table, 5, 10U, from, result, found);
    lh_test_check_eq(test, found, 1);
    lh_test_check_eq(test, result.from, 10U);
    lh_test_check_eq(test, result.to, 100U);

    lh_interval_ropen_binary_search(unsigned int, test_table, 5, 30U, from, result, found);
    lh_test_check_eq(test, found, 1);
    lh_test_check_eq(test, result.from, 30U);
    lh_test_check_eq(test, result.to, 300U);

    lh_interval_ropen_binary_search(unsigned int, test_table, 5, 50U, from, result, found);
    lh_test_check_eq(test, found, 1);
    lh_test_check_eq(test, result.from, 50U);
    lh_test_check_eq(test, result.to, 500U);
}

lh_void
interval_ropen_binary_search_not_found(lh_test_t *test)
{
    test_kv_t result;
    int found;

    lh_interval_ropen_binary_search(unsigned int, test_table, 5, 5U, from, result, found);
    lh_test_check_eq(test, found, 0);

    lh_interval_ropen_binary_search(unsigned int, test_table, 5, 25U, from, result, found);
    lh_test_check_eq(test, found, 0);

    lh_interval_ropen_binary_search(unsigned int, test_table, 5, 60U, from, result, found);
    lh_test_check_eq(test, found, 0);
}

lh_void
interval_ropen_binary_search_edge_cases(lh_test_t *test)
{
    test_kv_t result;
    int found;

    // Empty table
    lh_interval_ropen_binary_search(unsigned int, test_table, 0, 10U, from, result, found);
    lh_test_check_eq(test, found, 0);

    // Single element table - found
    lh_interval_ropen_binary_search(unsigned int, test_table, 1, 10U, from, result, found);
    lh_test_check_eq(test, found, 1);
    lh_test_check_eq(test, result.from, 10U);

    // Single element table - not found
    lh_interval_ropen_binary_search(unsigned int, test_table, 1, 20U, from, result, found);
    lh_test_check_eq(test, found, 0);
}

// Open interval (0, n) tests
lh_void
interval_open_binary_search_found(lh_test_t *test)
{
    test_kv_t result;
    int found;

    // Indices 1-3 are valid in (0, 4)
    lh_interval_open_binary_search(unsigned int, test_table, 4, 20U, from, result, found);
    lh_test_check_eq(test, found, 1);
    lh_test_check_eq(test, result.from, 20U);
    lh_test_check_eq(test, result.to, 200U);

    lh_interval_open_binary_search(unsigned int, test_table, 4, 30U, from, result, found);
    lh_test_check_eq(test, found, 1);
    lh_test_check_eq(test, result.from, 30U);
    lh_test_check_eq(test, result.to, 300U);

    lh_interval_open_binary_search(unsigned int, test_table, 4, 40U, from, result, found);
    lh_test_check_eq(test, found, 1);
    lh_test_check_eq(test, result.from, 40U);
    lh_test_check_eq(test, result.to, 400U);
}

lh_void
interval_open_binary_search_not_found(lh_test_t *test)
{
    test_kv_t result;
    int found;

    // Indices 0 and 4 are excluded in (0, 4)
    lh_interval_open_binary_search(unsigned int, test_table, 4, 10U, from, result, found);
    lh_test_check_eq(test, found, 0);

    lh_interval_open_binary_search(unsigned int, test_table, 4, 50U, from, result, found);
    lh_test_check_eq(test, found, 0);

    lh_interval_open_binary_search(unsigned int, test_table, 4, 25U, from, result, found);
    lh_test_check_eq(test, found, 0);
}

lh_void
interval_closed_wrap_seconds(lh_test_t *test)
{
    lh_test_check_eq(test, lh_interval_closed_wrap_value(125, 0, 59), 5);
    lh_test_check_eq(test, lh_interval_closed_wrap_overflow(125, 0, 59), 2);
    lh_test_check_eq(test, lh_interval_closed_add_wrap_value(50, 20, 0, 59), 10);
    lh_test_check_eq(test, lh_interval_closed_add_wrap_overflow(50, 20, 0, 59), 1);
    lh_test_check_eq(test, lh_interval_closed_mul_wrap_value(10, 10, 0, 59), 40);
    lh_test_check_eq(test, lh_interval_closed_mul_wrap_overflow(10, 10, 0, 59), 1);
    lh_test_check_eq(test, lh_interval_closed_unsigned_sub_wrap_value(10, 20, 0, 59), 50);
    lh_test_check_eq(test, lh_interval_closed_unsigned_sub_wrap_overflow(10, 20, 0, 59), 1);
    lh_test_check_eq(test, lh_interval_closed_unsigned_sub_wrap_value(10, 125, 0, 59), 5);
    lh_test_check_eq(test, lh_interval_closed_unsigned_sub_wrap_overflow(10, 125, 0, 59), 2);
}

lh_void
interval_ropen_wrap_same_set_as_closed_seconds(lh_test_t *test)
{
    lh_test_check_eq(test, lh_interval_ropen_wrap_value(125, 0, 60), 5);
    lh_test_check_eq(test, lh_interval_ropen_wrap_overflow(125, 0, 60), 2);
}

lh_void
interval_lopen_wrap(lh_test_t *test)
{
    lh_test_check_eq(test, lh_interval_lopen_wrap_value(60, 0, 60), 60);
    lh_test_check_eq(test, lh_interval_lopen_wrap_overflow(60, 0, 60), 0);
    lh_test_check_eq(test, lh_interval_lopen_wrap_value(61, 0, 60), 1);
    lh_test_check_eq(test, lh_interval_lopen_wrap_overflow(61, 0, 60), 1);
}

lh_void
interval_open_wrap(lh_test_t *test)
{
    lh_test_check_eq(test, lh_interval_open_wrap_value(60, 0, 61), 60);
    lh_test_check_eq(test, lh_interval_open_wrap_overflow(60, 0, 61), 0);
    lh_test_check_eq(test, lh_interval_open_wrap_value(61, 0, 61), 1);
    lh_test_check_eq(test, lh_interval_open_wrap_overflow(61, 0, 61), 1);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(interval_closed, validity),
    lh_test_entry_of(interval_lopen, validity),
    lh_test_entry_of(interval_ropen, validity),
    lh_test_entry_of(interval_open, validity),
    lh_test_entry_of(interval_closed, contains_value),
    lh_test_entry_of(interval_lopen, contains_value),
    lh_test_entry_of(interval_ropen, contains_value),
    lh_test_entry_of(interval_open, contains_value),
    lh_test_entry_of(interval_closed, contains_range),
    lh_test_entry_of(interval_lopen, contains_range),
    lh_test_entry_of(interval_ropen, contains_range),
    lh_test_entry_of(interval_ropen, contains_range_by_size),
    lh_test_entry_of(interval_ropen, contains_range_by_size_empty_range_up_to_the_end),
    lh_test_entry_of(interval_ropen, contains_range_by_size_end_never_wraps),
    lh_test_entry_of(interval_open, contains_range),
    lh_test_entry_of(interval_closed, overlaps_range),
    lh_test_entry_of(interval_lopen, overlaps_range),
    lh_test_entry_of(interval_ropen, overlaps_range),
    lh_test_entry_of(interval_open, overlaps_range),
    lh_test_entry_of(interval_closed, is_add_overflow),
    lh_test_entry_of(interval_lopen, is_add_overflow),
    lh_test_entry_of(interval_ropen, is_add_overflow),
    lh_test_entry_of(interval_open, is_add_overflow),
    lh_test_entry_of(interval_closed, is_sub_overflow),
    lh_test_entry_of(interval_lopen, is_sub_overflow),
    lh_test_entry_of(interval_ropen, is_sub_overflow),
    lh_test_entry_of(interval_open, is_sub_overflow),
    lh_test_entry_of(interval_closed, is_mul_overflow),
    lh_test_entry_of(interval_lopen, is_mul_overflow),
    lh_test_entry_of(interval_ropen, is_mul_overflow),
    lh_test_entry_of(interval_open, is_mul_overflow),
    lh_test_entry_of(interval_closed, is_div_overflow),
    lh_test_entry_of(interval_lopen, is_div_overflow),
    lh_test_entry_of(interval_ropen, is_div_overflow),
    lh_test_entry_of(interval_open, is_div_overflow),
    lh_test_entry_of(interval_negative_ranges, contains_and_overlap),
    lh_test_entry_of(interval_negative_ranges, add_overflow_closed),
    lh_test_entry_of(interval_negative_ranges, add_overflow_open),
    lh_test_entry_of(interval_negative_ranges, sub_overflow_closed),
    lh_test_entry_of(interval_negative_ranges, sub_overflow_open),
    lh_test_entry_of(interval_negative_ranges, mul_overflow_negative_b),
    lh_test_entry_of(interval_negative_ranges, mul_overflow_mixed_sign_bounds),
    lh_test_entry_of(interval_negative_ranges, div_overflow_negative_values),
    lh_test_entry_of(interval_closed, binary_search_found),
    lh_test_entry_of(interval_closed, binary_search_not_found),
    lh_test_entry_of(interval_closed, binary_search_edge_cases),
    lh_test_entry_of(interval_lopen, binary_search_found),
    lh_test_entry_of(interval_lopen, binary_search_not_found),
    lh_test_entry_of(interval_ropen, binary_search_found),
    lh_test_entry_of(interval_ropen, binary_search_not_found),
    lh_test_entry_of(interval_ropen, binary_search_edge_cases),
    lh_test_entry_of(interval_open, binary_search_found),
    lh_test_entry_of(interval_open, binary_search_not_found),
    lh_test_entry_of(interval_closed, wrap_seconds),
    lh_test_entry_of(interval_ropen, wrap_same_set_as_closed_seconds),
    lh_test_entry_of(interval_lopen, wrap),
    lh_test_entry_of(interval_open, wrap),
};

const lh_test_list_t lh_core_util_interval_tests = lh_test_list_initializer(entries);
