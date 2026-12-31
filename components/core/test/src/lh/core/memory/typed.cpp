#include <lh/expect/death.h>
#include <lh/core/memory/typed/allocated.h>
#include <lh/core/size/limits.h>
#include <memory>
#include <gtest/gtest.h>

#include <lh/core/memory/typed.h>

namespace
{

struct IntTyped
{
    int buf[8]{};
    lh_memory_typed_t typed{};

    IntTyped()
    {
        lh_memory_typed_init(&typed, buf, 8, sizeof(int));
    }
};

TEST(memory_typed_fields, are_bounds_plus_type_size)
{
    IntTyped t;

    EXPECT_EQ(lh_memory_bounds_get_begin(lh_memory_typed_get_bounds_mut(&t.typed)),
              static_cast<lh_ptr>(t.buf));
    EXPECT_EQ(lh_memory_typed_get_size_of_bytes(&t.typed), sizeof(t.buf));
    EXPECT_EQ(lh_memory_typed_get_size(&t.typed), 8u);

    // The element count follows type_size: it is not stored.
    lh_memory_typed_set_type_size(&t.typed, 2 * sizeof(int));
    EXPECT_EQ(lh_memory_typed_get_type_size(&t.typed), 2 * sizeof(int));
    EXPECT_EQ(lh_memory_typed_get_size(&t.typed), 4u);

    lh_memory_typed_clear(&t.typed);
    EXPECT_EQ(lh_memory_typed_get_size(&t.typed), 0u);
    EXPECT_TRUE(lh_memory_typed_has_size(&t.typed, 0u));
    EXPECT_FALSE(lh_memory_typed_has_size(&t.typed, 1u));
}

TEST(memory_typed_has_size, checks_capacity_with_and_without_remainder)
{
    lh_byte_t raw[11]{};
    lh_memory_typed_t t{};
    lh_memory_typed_set(&t, raw, 11u, 1u);
    lh_memory_typed_set_type_size(&t, 4u);

    EXPECT_TRUE(lh_memory_typed_has_size(&t, 0u));
    EXPECT_TRUE(lh_memory_typed_has_size(&t, 2u));
    EXPECT_FALSE(lh_memory_typed_has_size(&t, 3u));
    EXPECT_FALSE(lh_memory_typed_has_size(&t, LH_USIZE_T_MAX));
    EXPECT_TRUE(lh_memory_typed_is_valid_index(&t, 1u));
    EXPECT_FALSE(lh_memory_typed_is_valid_index(&t, 2u));
    EXPECT_FALSE(lh_memory_typed_is_valid_index(&t, LH_USIZE_T_MAX));
}

TEST(memory_typed_set_value, writes_value_at_index)
{
    int value = 42;
    IntTyped t;
    lh_memory_typed_set_value(&t.typed, 3, &value);
    EXPECT_EQ(t.buf[3], 42);
}

TEST(memory_typed_set_value, does_not_touch_neighbors)
{
    IntTyped t;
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
            EXPECT_EQ(t.buf[i], 7);
        }
        else
        {
            EXPECT_EQ(t.buf[i], -1);
        }
    }
}

TEST(memory_typed_get_value_into, reads_value_at_index)
{
    IntTyped t;
    t.buf[5] = 99;
    int out = 0;
    lh_memory_typed_get_value_into(&t.typed, 5, &out);
    EXPECT_EQ(out, 99);
}

TEST(memory_typed_get_value_into, roundtrips_with_set_value)
{
    int in = 12345;
    IntTyped t;
    lh_memory_typed_set_value(&t.typed, 2, &in);
    int out = 0;
    lh_memory_typed_get_value_into(&t.typed, 2, &out);
    EXPECT_EQ(out, in);
}

TEST(memory_typed_swap_values, swaps_two_elements)
{
    IntTyped t;
    t.buf[0] = 1;
    t.buf[1] = 2;
    int scratch;
    lh_memory_typed_swap_values(&t.typed, 0, 1, &scratch);
    EXPECT_EQ(t.buf[0], 2);
    EXPECT_EQ(t.buf[1], 1);
}

TEST(memory_typed_swap_values, swap_with_self_is_no_op)
{
    IntTyped t;
    t.buf[3] = 55;
    int scratch;
    lh_memory_typed_swap_values(&t.typed, 3, 3, &scratch);
    EXPECT_EQ(t.buf[3], 55);
}

TEST(memory_typed_swap_values, does_not_touch_other_elements)
{
    IntTyped t;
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
            EXPECT_EQ(t.buf[i], 5);
        }
        else if (i == 5)
        {
            EXPECT_EQ(t.buf[i], 2);
        }
        else
        {
            EXPECT_EQ(t.buf[i], i);
        }
    }
}

TEST(memory_typed_value_equals, true_for_matching_value)
{
    IntTyped t;
    t.buf[1] = 77;
    int candidate = 77;
    EXPECT_TRUE(lh_memory_typed_value_equals(&t.typed, 1, &candidate));
}

TEST(memory_typed_value_equals, false_for_different_value)
{
    IntTyped t;
    t.buf[1] = 77;
    int candidate = 78;
    EXPECT_FALSE(lh_memory_typed_value_equals(&t.typed, 1, &candidate));
}

} // namespace

TEST(memory_typed_allocated_try_resize, multiplication_overflow_preserves_typed_storage)
{
    lh_memory_typed_allocated_t block;
    lh_memory_typed_init_empty(&block, sizeof(int));
    EXPECT_TRUE(lh_memory_typed_allocated_try_resize(&block, 2));
    auto cleanup =
        std::unique_ptr<lh_memory_typed_allocated_t, decltype(&lh_memory_typed_allocated_clear)>(
            &block, lh_memory_typed_allocated_clear);
    auto *data = static_cast<int *>(lh_memory_typed_get_begin(&block));
    data[0] = 42;
    EXPECT_FALSE(lh_memory_typed_allocated_try_resize(&block, LH_USIZE_T_MAX));
    EXPECT_EQ(lh_memory_typed_get_begin(&block), data);
    EXPECT_EQ(lh_memory_typed_get_size(&block), 2u);
    EXPECT_EQ(data[0], 42);
    EXPECT_TRUE(lh_memory_typed_allocated_try_resize(&block, 0));
    EXPECT_EQ(lh_memory_typed_get_begin(&block), nullptr);
    EXPECT_EQ(lh_memory_typed_get_size(&block), 0u);
    LH_EXPECT_CHECK_DEATH(lh_memory_typed_allocated_resize(&block, LH_USIZE_T_MAX));
}
