#include <lh/core/memory/typed.h>
#include <lh/core/memory/typed/allocated.h>
#include <lh/core/size/limits.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

struct int_typed
{
    int buf[8];
    lh_memory_typed_t typed;
};

typedef struct int_typed int_typed_t;

lh_void
int_typed_init(int_typed_t *self)
{
    const int_typed_t zero = {0};

    *self = zero;

    lh_memory_typed_init(&self->typed, self->buf, 8, sizeof(int));
}

lh_void
memory_typed_fields_are_bounds_plus_type_size(lh_test_t *test)
{
    int_typed_t t;

    int_typed_init(&t);

    lh_test_check_eq(test, lh_memory_bounds_get_begin(lh_memory_typed_get_bounds_mut(&t.typed)),
                     (lh_ptr)t.buf);
    lh_test_check_eq(test, lh_memory_typed_get_size_of_bytes(&t.typed), sizeof(t.buf));
    lh_test_check_eq(test, lh_memory_typed_get_size(&t.typed), 8u);

    // The element count follows type_size: it is not stored.
    lh_memory_typed_set_type_size(&t.typed, 2 * sizeof(int));
    lh_test_check_eq(test, lh_memory_typed_get_type_size(&t.typed), 2 * sizeof(int));
    lh_test_check_eq(test, lh_memory_typed_get_size(&t.typed), 4u);

    lh_memory_typed_clear(&t.typed);
    lh_test_check_eq(test, lh_memory_typed_get_size(&t.typed), 0u);
    lh_test_check(test, lh_memory_typed_has_size(&t.typed, 0u));
    lh_test_check(test, !lh_memory_typed_has_size(&t.typed, 1u));
}

lh_void
memory_typed_has_size_checks_capacity_with_and_without_remainder(lh_test_t *test)
{
    lh_byte_t raw[11] = {0};
    lh_memory_typed_t t = {0};
    lh_memory_typed_set(&t, raw, 11u, 1u);
    lh_memory_typed_set_type_size(&t, 4u);

    lh_test_check(test, lh_memory_typed_has_size(&t, 0u));
    lh_test_check(test, lh_memory_typed_has_size(&t, 2u));
    lh_test_check(test, !lh_memory_typed_has_size(&t, 3u));
    lh_test_check(test, !lh_memory_typed_has_size(&t, LH_USIZE_T_MAX));
    lh_test_check(test, lh_memory_typed_is_valid_index(&t, 1u));
    lh_test_check(test, !lh_memory_typed_is_valid_index(&t, 2u));
    lh_test_check(test, !lh_memory_typed_is_valid_index(&t, LH_USIZE_T_MAX));
}

lh_void
memory_typed_set_value_writes_value_at_index(lh_test_t *test)
{
    int value = 42;
    int_typed_t t;

    int_typed_init(&t);
    lh_memory_typed_set_value(&t.typed, 3, &value);
    lh_test_check_eq(test, t.buf[3], 42);
}

lh_void
memory_typed_set_value_does_not_touch_neighbors(lh_test_t *test)
{
    int_typed_t t;

    int_typed_init(&t);
    for (int i = 0; i < 8; ++i)
    {
        t.buf[i] = -1;
    }
    int value = 7;
    lh_memory_typed_set_value(&t.typed, 4, &value);
    for (int i = 0; i < 8; ++i)
    {
        if (i == 4)
        {
            lh_test_check_eq(test, t.buf[i], 7);
        }
        else
        {
            lh_test_check_eq(test, t.buf[i], -1);
        }
    }
}

lh_void
memory_typed_get_value_into_reads_value_at_index(lh_test_t *test)
{
    int_typed_t t;

    int_typed_init(&t);
    t.buf[5] = 99;
    int out = 0;
    lh_memory_typed_get_value_into(&t.typed, 5, &out);
    lh_test_check_eq(test, out, 99);
}

lh_void
memory_typed_get_value_into_roundtrips_with_set_value(lh_test_t *test)
{
    int in = 12345;
    int_typed_t t;

    int_typed_init(&t);
    lh_memory_typed_set_value(&t.typed, 2, &in);
    int out = 0;
    lh_memory_typed_get_value_into(&t.typed, 2, &out);
    lh_test_check_eq(test, out, in);
}

lh_void
memory_typed_swap_values_swaps_two_elements(lh_test_t *test)
{
    int_typed_t t;

    int_typed_init(&t);
    t.buf[0] = 1;
    t.buf[1] = 2;
    int scratch;
    lh_memory_typed_swap_values(&t.typed, 0, 1, &scratch);
    lh_test_check_eq(test, t.buf[0], 2);
    lh_test_check_eq(test, t.buf[1], 1);
}

lh_void
memory_typed_swap_values_swap_with_self_is_no_op(lh_test_t *test)
{
    int_typed_t t;

    int_typed_init(&t);
    t.buf[3] = 55;
    int scratch;
    lh_memory_typed_swap_values(&t.typed, 3, 3, &scratch);
    lh_test_check_eq(test, t.buf[3], 55);
}

lh_void
memory_typed_swap_values_does_not_touch_other_elements(lh_test_t *test)
{
    int_typed_t t;

    int_typed_init(&t);
    for (int i = 0; i < 8; ++i)
    {
        t.buf[i] = i;
    }
    int scratch;
    lh_memory_typed_swap_values(&t.typed, 2, 5, &scratch);
    for (int i = 0; i < 8; ++i)
    {
        if (i == 2)
        {
            lh_test_check_eq(test, t.buf[i], 5);
        }
        else if (i == 5)
        {
            lh_test_check_eq(test, t.buf[i], 2);
        }
        else
        {
            lh_test_check_eq(test, t.buf[i], i);
        }
    }
}

lh_void
memory_typed_value_equals_true_for_matching_value(lh_test_t *test)
{
    int_typed_t t;

    int_typed_init(&t);
    t.buf[1] = 77;
    int candidate = 77;
    lh_test_check(test, lh_memory_typed_value_equals(&t.typed, 1, &candidate));
}

lh_void
memory_typed_value_equals_false_for_different_value(lh_test_t *test)
{
    int_typed_t t;

    int_typed_init(&t);
    t.buf[1] = 77;
    int candidate = 78;
    lh_test_check(test, !lh_memory_typed_value_equals(&t.typed, 1, &candidate));
}

lh_void
memory_typed_allocated_try_resize_multiplication_overflow_preserves_typed_storage(lh_test_t *test)
{
    lh_memory_typed_allocated_t block;
    lh_memory_typed_init_empty(&block, sizeof(int));
    lh_test_check(test, lh_memory_typed_allocated_try_resize(&block, 2));

    int *data = (int *)lh_memory_typed_get_begin(&block);
    data[0] = 42;
    lh_test_check(test, !lh_memory_typed_allocated_try_resize(&block, LH_USIZE_T_MAX));
    lh_test_check_eq(test, lh_memory_typed_get_begin(&block), data);
    lh_test_check_eq(test, lh_memory_typed_get_size(&block), 2u);
    lh_test_check_eq(test, data[0], 42);
    lh_test_check(test, lh_memory_typed_allocated_try_resize(&block, 0));
    lh_test_check_eq(test, lh_memory_typed_get_begin(&block), lh_null);
    lh_test_check_eq(test, lh_memory_typed_get_size(&block), 0u);
    lh_test_check_death(test, lh_memory_typed_allocated_resize(&block, LH_USIZE_T_MAX));
    lh_memory_typed_allocated_clear(&block);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(memory_typed_fields, are_bounds_plus_type_size),
    lh_test_entry_of(memory_typed_has_size, checks_capacity_with_and_without_remainder),
    lh_test_entry_of(memory_typed_set_value, writes_value_at_index),
    lh_test_entry_of(memory_typed_set_value, does_not_touch_neighbors),
    lh_test_entry_of(memory_typed_get_value_into, reads_value_at_index),
    lh_test_entry_of(memory_typed_get_value_into, roundtrips_with_set_value),
    lh_test_entry_of(memory_typed_swap_values, swaps_two_elements),
    lh_test_entry_of(memory_typed_swap_values, swap_with_self_is_no_op),
    lh_test_entry_of(memory_typed_swap_values, does_not_touch_other_elements),
    lh_test_entry_of(memory_typed_value_equals, true_for_matching_value),
    lh_test_entry_of(memory_typed_value_equals, false_for_different_value),
    lh_test_entry_of(memory_typed_allocated_try_resize,
                     multiplication_overflow_preserves_typed_storage),
};

const lh_test_list_t lh_core_memory_typed_tests = lh_test_list_initializer(entries);
