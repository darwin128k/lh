#include <math.h>

#include <lh/core/math/slice.h>
#include <lh/core/math/slice/initializer.h>
#include <lh/core/null.h>
#include <lh/core/util/addr.h>
#include <lh/test/near.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

static const lh_float_t data[] = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f};

lh_math_slice_t
slice_of(const lh_float_t *at, lh_usize_t count)
{
    lh_math_slice_t s;

    lh_math_slice_init(lh_addr_of(s), at, count);
    return s;
}

lh_void
math_slice_init_bounds_are_the_first_and_the_last_element(lh_test_t *test)
{
    const lh_math_slice_t s = slice_of(data, 5U);

    lh_test_check_eq(test, lh_math_slice_get_begin(lh_addr_of(s)), data);
    lh_test_check_eq(test, lh_math_slice_get_end(lh_addr_of(s)), data + 4);
    lh_test_check_eq(test, lh_math_slice_get_size(lh_addr_of(s)), 5U);
    lh_test_check(test, !lh_math_slice_is_empty(lh_addr_of(s)));
    lh_test_check(test, lh_math_slice_is_valid(lh_addr_of(s)));
}

lh_void
math_slice_one_element_is_a_closed_slice_of_size_one(lh_test_t *test)
{
    const lh_math_slice_t s = slice_of(data + 2, 1U);

    lh_test_check_eq(test, lh_math_slice_get_begin(lh_addr_of(s)),
                     lh_math_slice_get_end(lh_addr_of(s)));
    lh_test_check_real_eq(test, lh_math_slice_get_size(lh_addr_of(s)), 1U);
    lh_test_check_real_eq(test, lh_math_slice_get_at(lh_addr_of(s), 0U), 3.0f);
}

lh_void
math_slice_empty_by_init_empty_by_zero_count_and_by_null(lh_test_t *test)
{
    lh_math_slice_t e;

    lh_math_slice_init_empty(lh_addr_of(e));
    const lh_math_slice_t ss[] = {e, slice_of(data, 0U), slice_of(lh_null, 3U)};

    for (lh_usize_t i_s = 0; i_s < sizeof(ss) / sizeof(ss[0]); ++i_s)
    {
        const lh_math_slice_t *s = &ss[i_s];

        lh_test_check(test, lh_math_slice_is_empty(lh_addr_of((*s))));
        lh_test_check(test, lh_math_slice_is_valid(lh_addr_of((*s))));
        lh_test_check_eq(test, lh_math_slice_get_size(lh_addr_of((*s))), 0U);
        lh_test_check_eq(test, lh_math_slice_get_begin(lh_addr_of((*s))), lh_null);
        lh_test_check_eq(test, lh_math_slice_get_end(lh_addr_of((*s))), lh_null);
        lh_test_check(test, !lh_math_slice_is_valid_index(lh_addr_of((*s)), 0U));
    }
}

lh_void
math_slice_set_and_validity(lh_test_t *test)
{
    lh_math_slice_t s;

    lh_math_slice_set(lh_addr_of(s), data + 1, data + 3);
    lh_test_check(test, lh_math_slice_is_valid(lh_addr_of(s)));
    lh_test_check_eq(test, lh_math_slice_get_size(lh_addr_of(s)), 3U);
    lh_math_slice_set(lh_addr_of(s), data + 3, data + 1);
    lh_test_check(test, !lh_math_slice_is_valid(lh_addr_of(s)));
    lh_math_slice_set(lh_addr_of(s), data, lh_null);
    lh_test_check(test, !lh_math_slice_is_valid(lh_addr_of(s)));
    lh_test_check(test, !lh_math_slice_is_empty(lh_addr_of(s)));
}

lh_void
math_slice_init_by_other_names_the_same_elements(lh_test_t *test)
{
    const lh_math_slice_t a = slice_of(data, 5U);
    lh_math_slice_t b;

    lh_math_slice_init_by_other(lh_addr_of(b), lh_addr_of(a));
    lh_test_check_eq(test, lh_math_slice_get_begin(lh_addr_of(b)), data);
    lh_test_check_eq(test, lh_math_slice_get_end(lh_addr_of(b)), data + 4);
}

lh_void
math_slice_get_at_and_index_bounds(lh_test_t *test)
{
    const lh_math_slice_t s = slice_of(data, 5U);

    lh_test_check_real_eq(test, lh_math_slice_get_at(lh_addr_of(s), 0U), 1.0f);
    lh_test_check_real_eq(test, lh_math_slice_get_at(lh_addr_of(s), 4U), 5.0f);
    lh_test_check(test, lh_math_slice_is_valid_index(lh_addr_of(s), 4U));
    lh_test_check(test, !lh_math_slice_is_valid_index(lh_addr_of(s), 5U));
}

lh_void
math_slice_sub_take_and_drop_share_the_data(lh_test_t *test)
{
    const lh_math_slice_t s = slice_of(data, 5U);
    lh_math_slice_t sub;

    lh_math_slice_get_sub(lh_addr_of(s), 1U, 3U, &sub);
    lh_math_slice_t first;

    lh_math_slice_take_first(lh_addr_of(s), 2U, &first);
    lh_math_slice_t last;

    lh_math_slice_take_last(lh_addr_of(s), 2U, &last);
    lh_math_slice_t dropped_first;

    lh_math_slice_drop_first(lh_addr_of(s), 2U, &dropped_first);
    lh_math_slice_t dropped_last;

    lh_math_slice_drop_last(lh_addr_of(s), 2U, &dropped_last);

    lh_test_check_eq(test, lh_math_slice_get_begin(lh_addr_of(sub)), data + 1);
    lh_test_check_eq(test, lh_math_slice_get_size(lh_addr_of(sub)), 3U);
    lh_test_check_eq(test, lh_math_slice_get_begin(lh_addr_of(first)), data);
    lh_test_check_eq(test, lh_math_slice_get_end(lh_addr_of(first)), data + 1);
    lh_test_check_eq(test, lh_math_slice_get_begin(lh_addr_of(last)), data + 3);
    lh_test_check_eq(test, lh_math_slice_get_end(lh_addr_of(last)), data + 4);
    lh_test_check_eq(test, lh_math_slice_get_begin(lh_addr_of(dropped_first)), data + 2);
    lh_test_check_eq(test, lh_math_slice_get_size(lh_addr_of(dropped_first)), 3U);
    lh_test_check_eq(test, lh_math_slice_get_begin(lh_addr_of(dropped_last)), data);
    lh_test_check_eq(test, lh_math_slice_get_size(lh_addr_of(dropped_last)), 3U);
}

lh_void
math_slice_taking_or_dropping_everything_or_nothing(lh_test_t *test)
{
    const lh_math_slice_t s = slice_of(data, 5U);
    lh_math_slice_t none;

    lh_math_slice_take_first(lh_addr_of(s), 0U, &none);
    lh_math_slice_t all;

    lh_math_slice_take_last(lh_addr_of(s), 5U, &all);
    lh_math_slice_t gone;

    lh_math_slice_drop_first(lh_addr_of(s), 5U, &gone);
    lh_math_slice_t kept;

    lh_math_slice_drop_last(lh_addr_of(s), 0U, &kept);

    lh_test_check(test, lh_math_slice_is_empty(lh_addr_of(none)));
    lh_test_check(test, lh_math_slice_equals(lh_addr_of(all), lh_addr_of(s)));
    lh_test_check(test, lh_math_slice_is_empty(lh_addr_of(gone)));
    lh_test_check(test, lh_math_slice_equals(lh_addr_of(kept), lh_addr_of(s)));
    lh_math_slice_t empty;
    lh_math_slice_init_empty(lh_addr_of(empty));
    lh_test_check(test, lh_math_slice_is_empty(lh_addr_of(empty)));
    lh_math_slice_t still;

    lh_math_slice_take_first(lh_addr_of(empty), 0U, &still);
    lh_test_check(test, lh_math_slice_is_empty(lh_addr_of(still)));
}

lh_void
math_slice_equals_compares_sizes_and_elements(lh_test_t *test)
{
    const lh_float_t other[] = {1.0f, 2.0f, 3.0f};
    const lh_float_t differs[] = {1.0f, 2.5f, 3.0f};
    const lh_float_t zeros[] = {0.0f};
    const lh_float_t negative_zeros[] = {-0.0f};
    const lh_float_t nan[] = {NAN};
    const lh_math_slice_t s = slice_of(data, 3U);

    lh_math_slice_t a = slice_of(other, 3U);
    lh_test_check(test, lh_math_slice_equals(lh_addr_of(s), lh_addr_of(a)));
    a = slice_of(differs, 3U);
    lh_test_check(test, !lh_math_slice_equals(lh_addr_of(s), lh_addr_of(a)));
    a = slice_of(other, 2U);
    lh_test_check(test, !lh_math_slice_equals(lh_addr_of(s), lh_addr_of(a)));
    a = slice_of(zeros, 1U);
    lh_math_slice_t b = slice_of(negative_zeros, 1U);
    lh_test_check(test, lh_math_slice_equals(lh_addr_of(a), lh_addr_of(b)));
    a = slice_of(nan, 1U);
    lh_test_check(test, !lh_math_slice_equals(lh_addr_of(a), lh_addr_of(a)));
    lh_math_slice_init_empty(lh_addr_of(a));
    lh_math_slice_init_empty(lh_addr_of(b));
    lh_test_check(test, lh_math_slice_equals(lh_addr_of(a), lh_addr_of(b)));
}

lh_void
math_slice_sum_and_dot(lh_test_t *test)
{
    const lh_math_slice_t s = slice_of(data, 5U);
    lh_math_slice_t head;

    lh_math_slice_take_first(lh_addr_of(s), 3U, &head);
    lh_math_slice_t tail;

    lh_math_slice_take_last(lh_addr_of(s), 3U, &tail);
    const lh_float_t negative_zeros[] = {-0.0f, -0.0f};
    const lh_math_slice_t nz = slice_of(negative_zeros, 2U);

    lh_test_check_real_eq(test, lh_math_slice_sum(lh_addr_of(s)), 15.0f);
    lh_test_check_real_eq(test, lh_math_slice_dot(lh_addr_of(head), lh_addr_of(tail)),
                          1.0f * 3.0f + 2.0f * 4.0f + 3.0f * 5.0f);
    /* -0 + -0 is -0, as written by hand. */
    lh_test_check(test, signbit(lh_math_slice_sum(lh_addr_of(nz))));
    lh_math_slice_t empty;
    lh_math_slice_init_empty(lh_addr_of(empty));
    lh_test_check_real_eq(test, lh_math_slice_sum(lh_addr_of(empty)), 0.0f);
    lh_test_check_real_eq(test, lh_math_slice_dot(lh_addr_of(empty), lh_addr_of(empty)), 0.0f);
}

lh_void
math_slice_death_get_at_past_the_end(lh_test_t *test)
{
    const lh_math_slice_t s = slice_of(data, 5U);
    lh_math_slice_t empty;

    lh_math_slice_init_empty(lh_addr_of(empty));
    lh_test_check_death_of_assert(test, lh_math_slice_get_at(lh_addr_of(s), 5U));
    lh_test_check_death_of_assert(test, lh_math_slice_get_at(lh_addr_of(empty), 0U));
}

lh_void
math_slice_death_sub_past_the_end(lh_test_t *test)
{
    const lh_math_slice_t s = slice_of(data, 5U);

    lh_math_slice_t get_sub;

    lh_test_check_death_of_assert(test, lh_math_slice_get_sub(lh_addr_of(s), 4U, 2U, &get_sub));
    lh_math_slice_t take_first;

    lh_test_check_death_of_assert(test, lh_math_slice_take_first(lh_addr_of(s), 6U, &take_first));
    lh_math_slice_t take_last;

    lh_test_check_death_of_assert(test, lh_math_slice_take_last(lh_addr_of(s), 6U, &take_last));
    lh_math_slice_t drop_first;

    lh_test_check_death_of_assert(test, lh_math_slice_drop_first(lh_addr_of(s), 6U, &drop_first));
    lh_math_slice_t drop_last;

    lh_test_check_death_of_assert(test, lh_math_slice_drop_last(lh_addr_of(s), 6U, &drop_last));
}

lh_void
math_slice_death_size_of_a_reversed_slice_and_dot_of_different_sizes(lh_test_t *test)
{
    const lh_math_slice_t a = slice_of(data, 2U);
    const lh_math_slice_t b = slice_of(data, 3U);

    lh_math_slice_t reversed;
    lh_math_slice_set(lh_addr_of(reversed), data + 3, data + 1);
    lh_test_check_death_of_assert(test, lh_math_slice_get_size(lh_addr_of(reversed)));
    lh_test_check_death_of_assert(test, lh_math_slice_dot(lh_addr_of(a), lh_addr_of(b)));
}

lh_void
math_slice_initializer_takes_first_and_last_element(lh_test_t *test)
{
    static const lh_float_t data[3] = {1.0f, 2.0f, 3.0f};
    const lh_math_slice_t slice = lh_math_slice_initializer(&data[0], &data[2]);

    lh_test_check_eq(test, slice.first, &data[0]);
    lh_test_check_eq(test, slice.second, &data[2]);
}

lh_void
math_slice_empty_initializer_has_both_bounds_null(lh_test_t *test)
{
    const lh_math_slice_t slice = lh_math_slice_empty_initializer();

    lh_test_check_eq(test, slice.first, lh_null);
    lh_test_check_eq(test, slice.second, lh_null);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(math_slice, init_bounds_are_the_first_and_the_last_element),
    lh_test_entry_of(math_slice, one_element_is_a_closed_slice_of_size_one),
    lh_test_entry_of(math_slice, empty_by_init_empty_by_zero_count_and_by_null),
    lh_test_entry_of(math_slice, set_and_validity),
    lh_test_entry_of(math_slice, init_by_other_names_the_same_elements),
    lh_test_entry_of(math_slice, get_at_and_index_bounds),
    lh_test_entry_of(math_slice, sub_take_and_drop_share_the_data),
    lh_test_entry_of(math_slice, taking_or_dropping_everything_or_nothing),
    lh_test_entry_of(math_slice, equals_compares_sizes_and_elements),
    lh_test_entry_of(math_slice, sum_and_dot),
    lh_test_entry_of(math_slice_death, get_at_past_the_end),
    lh_test_entry_of(math_slice_death, sub_past_the_end),
    lh_test_entry_of(math_slice_death, size_of_a_reversed_slice_and_dot_of_different_sizes),
    lh_test_entry_of(math_slice_initializer, takes_first_and_last_element),
    lh_test_entry_of(math_slice_empty_initializer, has_both_bounds_null),
};

const lh_test_list_t lh_core_math_slice_tests = lh_test_list_initializer(entries);
