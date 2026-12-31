#include <lh/core/runtime/allocator.h>
#include <lh/core/size/limits.h>
#include <functional>
#include <memory>
#include <gtest/gtest.h>

#include <lh/core/array.h>
#include <lh/expect/death.h>

#include <algorithm>
#include <cstdlib>
#include <initializer_list>
#include <vector>

namespace
{

struct IntVector
{
    lh_array_t v{};

    IntVector()
    {
        lh_array_init(&v, sizeof(int));
    }

    ~IntVector()
    {
        lh_array_deinit(&v);
    }

    void
    push(int value)
    {
        lh_array_push_back(&v, &value);
    }

    int
    at(lh_uindex_t index) const
    {
        return *static_cast<const int *>(lh_array_get_ptr(&v, index));
    }
};

TEST(array_size, set_and_measured_in_bytes)
{
    IntVector a;
    a.push(1);
    a.push(2);
    a.push(3);
    EXPECT_EQ(lh_array_get_size_of_bytes(&a.v), 3 * sizeof(int));

    lh_array_set_size(&a.v, 2);
    EXPECT_EQ(lh_array_get_size(&a.v), 2u);
    EXPECT_EQ(lh_array_get_size_of_bytes(&a.v), 2 * sizeof(int));
    EXPECT_EQ(lh_array_get_end(&a.v),
              static_cast<lh_ptr>(static_cast<int *>(lh_array_get_begin(&a.v)) + 2));
}

TEST(array_push_back, appends_from_empty_and_grows)
{
    IntVector iv;
    EXPECT_EQ(lh_array_get_size(&iv.v), 0u);

    for (int i = 0; i < 100; ++i)
    {
        iv.push(i);
    }

    ASSERT_EQ(lh_array_get_size(&iv.v), 100u);
    for (int i = 0; i < 100; ++i)
    {
        EXPECT_EQ(iv.at(static_cast<lh_uindex_t>(i)), i);
    }
}

TEST(array_push_back, fast_path_within_reserved_capacity_matches_growth_path)
{
    IntVector iv;
    lh_array_reserve(&iv.v, 8);
    const lh_usize_t capacity_before = lh_array_get_capacity(&iv.v);

    for (int i = 0; i < 8; ++i)
    {
        iv.push(i);
    }

    // No reallocation should have happened: capacity is unchanged, size matches pushes.
    EXPECT_EQ(lh_array_get_capacity(&iv.v), capacity_before);
    ASSERT_EQ(lh_array_get_size(&iv.v), 8u);
    for (int i = 0; i < 8; ++i)
    {
        EXPECT_EQ(iv.at(static_cast<lh_uindex_t>(i)), i);
    }
}

TEST(array_push_back, crossing_reserved_capacity_falls_back_and_still_grows)
{
    IntVector iv;
    lh_array_reserve(&iv.v, 4);

    for (int i = 0; i < 4; ++i)
    {
        iv.push(i); // fast path: room already reserved
    }
    iv.push(4); // must fall back to the growing path: capacity was exactly full

    ASSERT_EQ(lh_array_get_size(&iv.v), 5u);
    EXPECT_GE(lh_array_get_capacity(&iv.v), 5u);
    for (int i = 0; i <= 4; ++i)
    {
        EXPECT_EQ(iv.at(static_cast<lh_uindex_t>(i)), i);
    }
}

TEST(array_assign, copies_elements)
{
    IntVector a;

    a.push(1);
    a.push(2);
    IntVector b;
    b.push(9);
    lh_array_assign(&b.v, &a.v);
    ASSERT_EQ(lh_array_get_size(&b.v), 2u);
    EXPECT_EQ(b.at(0), 1);
    EXPECT_EQ(b.at(1), 2);
    lh_array_assign(&a.v, &a.v);
    ASSERT_EQ(lh_array_get_size(&a.v), 2u);
}

std::vector<int>
contents(const IntVector &iv)
{
    std::vector<int> out;
    for (lh_uindex_t i = 0; i < lh_array_get_size(&iv.v); ++i)
    {
        out.push_back(iv.at(i));
    }
    return out;
}

void
fill_with(IntVector &iv, std::initializer_list<int> values)
{
    for (int value : values)
    {
        iv.push(value);
    }
}

lh_int_t
cmp_int(const lh_ptr a, const lh_ptr b, lh_ptr)
{
    const int x = *static_cast<const int *>(a);
    const int y = *static_cast<const int *>(b);
    return (x > y) - (x < y);
}

TEST(array_erase_of, removes_a_range_and_keeps_order)
{
    IntVector iv;
    fill_with(iv, {0, 1, 2, 3, 4, 5});
    lh_array_erase_of(&iv.v, 1, 3);
    EXPECT_EQ(contents(iv), (std::vector<int>{0, 4, 5}));
    lh_array_erase_of(&iv.v, 1, 2); // the tail
    EXPECT_EQ(contents(iv), (std::vector<int>{0}));
    lh_array_erase_of(&iv.v, 1, 0); // empty range at the end
    EXPECT_EQ(contents(iv), (std::vector<int>{0}));

    int removed = 0;
    lh_array_erase(&iv.v, 0, &removed);
    EXPECT_EQ(removed, 0);
    EXPECT_TRUE(lh_array_is_empty(&iv.v));
}

TEST(array_append, copies_other_and_leaves_it_untouched)
{
    IntVector a;
    fill_with(a, {1, 2});
    IntVector b;
    fill_with(b, {3, 4, 5});
    lh_array_append(&a.v, &b.v);
    EXPECT_EQ(contents(a), (std::vector<int>{1, 2, 3, 4, 5}));
    EXPECT_EQ(contents(b), (std::vector<int>{3, 4, 5}));
}

TEST(array_append, to_itself_doubles_even_when_growing)
{
    IntVector a;
    fill_with(a, {1, 2, 3});
    lh_array_reserve(&a.v, 3); // full: appending must reallocate first
    lh_array_append(&a.v, &a.v);
    EXPECT_EQ(contents(a), (std::vector<int>{1, 2, 3, 1, 2, 3}));
}

TEST(array_merge, into_empty_takes_the_block)
{
    IntVector b;
    fill_with(b, {7, 8, 9});
    const lh_ptr block = lh_array_get_data(&b.v);
    IntVector a;
    lh_array_merge(&a.v, &b.v);
    EXPECT_EQ(contents(a), (std::vector<int>{7, 8, 9}));
    EXPECT_EQ(lh_array_get_data(&a.v), block);
    EXPECT_TRUE(lh_array_is_empty(&b.v));
    EXPECT_EQ(lh_array_get_capacity(&b.v), 0u);
    b.push(1); // still usable
    EXPECT_EQ(contents(b), (std::vector<int>{1}));
}

TEST(array_merge, into_non_empty_appends_and_drains)
{
    IntVector a;
    fill_with(a, {1});
    IntVector b;
    fill_with(b, {2, 3});
    lh_array_merge(&a.v, &b.v);
    EXPECT_EQ(contents(a), (std::vector<int>{1, 2, 3}));
    EXPECT_TRUE(lh_array_is_empty(&b.v));
    lh_array_merge(&a.v, &a.v); // self: no-op
    EXPECT_EQ(contents(a), (std::vector<int>{1, 2, 3}));
}

TEST(array_index_of, finds_first_whole_element_only)
{
    IntVector iv;
    // 0x100 then 0: bytes "00 01 00 00 | 00 00 00 00" on little-endian
    // contain 0x00000001's bytes at a misaligned offset, which must not match.
    fill_with(iv, {0x100, 0, 5, 1, 5});
    int five = 5;
    int one = 1;
    int missing = 42;
    EXPECT_EQ(lh_array_index_of(&iv.v, &five), 2u);
    EXPECT_EQ(lh_array_index_of(&iv.v, &one), 3u);
    EXPECT_EQ(lh_array_index_of(&iv.v, &missing), LH_ARRAY_INVALID);
    EXPECT_TRUE(lh_array_contains(&iv.v, &one));
    EXPECT_FALSE(lh_array_contains(&iv.v, &missing));

    IntVector empty;
    EXPECT_EQ(lh_array_index_of(&empty.v, &one), LH_ARRAY_INVALID);
}

TEST(array_fill, sets_every_element)
{
    IntVector iv;
    lh_array_resize(&iv.v, 5);
    int value = -3;
    lh_array_fill(&iv.v, &value);
    EXPECT_EQ(contents(iv), (std::vector<int>(5, -3)));
}

TEST(array_reverse, odd_even_and_tiny)
{
    IntVector odd;
    fill_with(odd, {1, 2, 3, 4, 5});
    lh_array_reverse(&odd.v);
    EXPECT_EQ(contents(odd), (std::vector<int>{5, 4, 3, 2, 1}));

    IntVector even;
    fill_with(even, {1, 2, 3, 4});
    lh_array_reverse(&even.v);
    EXPECT_EQ(contents(even), (std::vector<int>{4, 3, 2, 1}));

    IntVector one;
    fill_with(one, {9});
    lh_array_reverse(&one.v);
    EXPECT_EQ(contents(one), (std::vector<int>{9}));
}

TEST(array_sort, sorts_many_values)
{
    std::vector<int> expected;
    unsigned state = 12345u;
    IntVector iv;
    for (int i = 0; i < 1000; ++i)
    {
        state = state * 1103515245u + 12345u;
        const int value = static_cast<int>((state >> 16) % 100u) - 50;
        iv.push(value);
        expected.push_back(value);
    }
    std::sort(expected.begin(), expected.end());
    lh_array_sort(&iv.v, cmp_int, nullptr);
    EXPECT_EQ(contents(iv), expected);
}

struct Pair
{
    int key;
    int order;
};

lh_int_t
cmp_pair_key(const lh_ptr a, const lh_ptr b, lh_ptr)
{
    return static_cast<const Pair *>(a)->key - static_cast<const Pair *>(b)->key;
}

TEST(array_sort, is_stable)
{
    lh_array_t v;
    lh_array_init(&v, sizeof(Pair));
    const Pair input[] = {{2, 0}, {1, 1}, {2, 2}, {1, 3}, {0, 4}, {2, 5}, {1, 6}};
    lh_array_push_back_of(&v, input, 7);
    lh_array_sort(&v, cmp_pair_key, nullptr);

    const Pair expected[] = {{0, 4}, {1, 1}, {1, 3}, {1, 6}, {2, 0}, {2, 2}, {2, 5}};
    for (lh_uindex_t i = 0; i < 7; ++i)
    {
        const Pair *p = static_cast<const Pair *>(lh_array_get_ptr(&v, i));
        EXPECT_EQ(p->key, expected[i].key);
        EXPECT_EQ(p->order, expected[i].order);
    }
    lh_array_deinit(&v);
}

TEST(array_unique, after_sort_leaves_distinct_values)
{
    IntVector iv;
    fill_with(iv, {3, 1, 3, 2, 1, 1, 3});
    lh_array_sort(&iv.v, cmp_int, nullptr);
    lh_array_unique(&iv.v, cmp_int, nullptr);
    EXPECT_EQ(contents(iv), (std::vector<int>{1, 2, 3}));
}

lh_bool_t
is_even(const lh_ptr value, lh_ptr context)
{
    ++*static_cast<int *>(context);
    return *static_cast<const int *>(value) % 2 == 0;
}

TEST(array_filter, keeps_matching_in_order)
{
    IntVector iv;
    fill_with(iv, {1, 2, 3, 4, 6, 7, 8});
    int calls = 0;
    lh_array_filter(&iv.v, is_even, &calls);
    EXPECT_EQ(contents(iv), (std::vector<int>{2, 4, 6, 8}));
    EXPECT_EQ(calls, 7);
}

} // namespace

TEST(array_try_reserve, failure_and_size_overflow_leave_array_intact)
{
    lh_array_t array;
    lh_array_init(&array, sizeof(int));
    auto cleanup = std::unique_ptr<lh_array_t, decltype(&lh_array_deinit)>(&array, lh_array_deinit);
    int value = 42;
    lh_array_push_back(&array, &value);
    const auto capacity = lh_array_get_capacity(&array);
    const auto begin = lh_array_get_begin(&array);
    EXPECT_FALSE(lh_array_try_reserve(&array, LH_USIZE_T_MAX));
    EXPECT_EQ(lh_array_get_capacity(&array), capacity);
    EXPECT_EQ(lh_array_get_begin(&array), begin);
    EXPECT_EQ(lh_array_get_size(&array), 1u);
    EXPECT_EQ(*static_cast<int *>(lh_array_get_ptr(&array, 0)), 42);
    lh_memory_allocator_t saved;
    lh_memory_allocator_assign(&saved, lh_runtime_allocator_get());
    auto restore =
        std::unique_ptr<lh_memory_allocator_t, std::function<void(lh_memory_allocator_t *)>>(
            &saved,
            [](auto *allocator) { lh_memory_allocator_assign(lh_runtime_allocator_get_mut(), allocator); });
    lh_memory_allocator_set_alloc_cb(lh_runtime_allocator_get_mut(), nullptr);
    EXPECT_TRUE(lh_array_try_reserve(&array, capacity));
    EXPECT_FALSE(lh_array_try_reserve(&array, capacity + 1));
    EXPECT_EQ(lh_array_get_capacity(&array), capacity);
    EXPECT_EQ(lh_array_get_begin(&array), begin);
    EXPECT_EQ(*static_cast<int *>(lh_array_get_ptr(&array, 0)), 42);
}

namespace
{

/* An allocator that counts what goes through it, over malloc. */
struct counting
{
    int allocs = 0;
    int reallocs = 0;
    int frees = 0;
    lh_memory_allocator_t allocator{};

    static lh_ptr
    alloc(lh_self_ptr self, lh_usize_t size)
    {
        ++static_cast<counting *>(self)->allocs;
        return std::malloc(size);
    }

    static lh_ptr
    realloc(lh_self_ptr self, lh_ptr ptr, lh_usize_t, lh_usize_t new_size)
    {
        ++static_cast<counting *>(self)->reallocs;
        return std::realloc(ptr, new_size);
    }

    static lh_void
    dealloc(lh_self_ptr self, lh_ptr ptr)
    {
        ++static_cast<counting *>(self)->frees;
        std::free(ptr);
    }

    counting()
    {
        lh_memory_allocator_init(&allocator, &counting::alloc, &counting::dealloc);
        lh_memory_allocator_set_realloc_cb(&allocator, &counting::realloc);
        lh_memory_allocator_set_context(&allocator, this);
    }

    int
    taken() const
    {
        return allocs + reallocs;
    }
};

int
compare_ints(const lh_ptr a, const lh_ptr b, lh_ptr)
{
    const int x = *static_cast<const int *>(a);
    const int y = *static_cast<const int *>(b);
    return (x > y) - (x < y);
}

} // namespace

TEST(array_init, uses_the_runtime_allocator)
{
    lh_array_t array;
    lh_array_init(&array, sizeof(int));

    EXPECT_EQ(lh_array_get_allocator_mut(&array), lh_runtime_allocator_get_mut());
    lh_array_deinit(&array);
}

TEST(array_init_by, grows_and_frees_through_the_given_allocator)
{
    counting heap;
    lh_array_t array;
    lh_array_init_by(&array, sizeof(int), &heap.allocator);

    EXPECT_EQ(lh_array_get_allocator_mut(&array), &heap.allocator);
    EXPECT_EQ(heap.taken(), 0);
    for (int i = 0; i < 100; ++i)
    {
        lh_array_push_back(&array, &i);
    }
    EXPECT_GT(heap.taken(), 0);
    EXPECT_EQ(*static_cast<int *>(lh_array_get_ptr(&array, 99)), 99);
    lh_array_deinit(&array);
    EXPECT_EQ(heap.frees, 1);
}

TEST(array_init_by, sorts_with_scratch_from_the_given_allocator)
{
    counting heap;
    lh_array_t array;
    lh_array_init_by(&array, sizeof(int), &heap.allocator);
    for (int value : {5, 3, 9, 1})
    {
        lh_array_push_back(&array, &value);
    }
    const int before = heap.taken();
    const int freed = heap.frees;

    lh_array_sort(&array, compare_ints, lh_null);
    EXPECT_EQ(heap.taken(), before + 1);
    EXPECT_EQ(heap.frees, freed + 1);
    EXPECT_EQ(*static_cast<int *>(lh_array_get_ptr(&array, 0)), 1);
    EXPECT_EQ(*static_cast<int *>(lh_array_get_ptr(&array, 3)), 9);
    lh_array_deinit(&array);
}

TEST(array_init_by, merge_across_allocators_copies_instead_of_taking_the_block)
{
    counting mine;
    lh_array_t self;
    lh_array_init_by(&self, sizeof(int), &mine.allocator);
    lh_array_t other;
    counting theirs;
    lh_array_init_by(&other, sizeof(int), &theirs.allocator);
    for (int value : {1, 2, 3})
    {
        lh_array_push_back(&other, &value);
    }

    lh_array_merge(&self, &other);
    EXPECT_EQ(lh_array_get_size(&self), 3U);
    EXPECT_TRUE(lh_array_is_empty(&other));
    EXPECT_GT(mine.taken(), 0);
    lh_array_deinit(&self);
    lh_array_deinit(&other);
    EXPECT_EQ(mine.frees, 1);
    EXPECT_EQ(theirs.frees, 1);
}

TEST(array_init_by, merge_within_one_allocator_takes_the_block)
{
    counting heap;
    lh_array_t self;
    lh_array_init_by(&self, sizeof(int), &heap.allocator);
    lh_array_t other;
    lh_array_init_by(&other, sizeof(int), &heap.allocator);
    for (int value : {1, 2, 3})
    {
        lh_array_push_back(&other, &value);
    }
    const lh_ptr block = lh_array_get_begin(&other);
    const int taken = heap.taken();

    lh_array_merge(&self, &other);
    EXPECT_EQ(lh_array_get_begin(&self), block);
    EXPECT_EQ(heap.taken(), taken);
    lh_array_deinit(&self);
    lh_array_deinit(&other);
}

namespace
{

lh_ptr
refuse_alloc(lh_self_ptr, lh_usize_t)
{
    return nullptr;
}

lh_void
refuse_dealloc(lh_self_ptr, lh_ptr)
{
}

} // namespace

TEST(array_try_insert_of, a_refused_growth_leaves_the_array_intact)
{
    lh_memory_allocator_t refusing;
    lh_memory_allocator_init(&refusing, &refuse_alloc, &refuse_dealloc);
    lh_array_t array;
    lh_array_init_by(&array, sizeof(int), &refusing);
    const int values[] = {1, 2, 3};

    EXPECT_TRUE(lh_array_try_insert_of(&array, 0, values, 0));
    EXPECT_FALSE(lh_array_try_insert_of(&array, 0, values, 3));
    EXPECT_FALSE(lh_array_try_push_back_of(&array, values, 3));
    EXPECT_EQ(lh_array_get_size(&array), 0u);
    EXPECT_EQ(lh_array_get_capacity(&array), 0u);
    LH_EXPECT_CHECK_DEATH(lh_array_insert_of(&array, 0, values, 3));
    lh_array_deinit(&array);
}

TEST(array_try_push_back_of, appends_in_order)
{
    lh_array_t array;
    lh_array_init(&array, sizeof(int));
    const int values[] = {1, 2, 3};

    EXPECT_TRUE(lh_array_try_push_back_of(&array, values, 1));
    EXPECT_TRUE(lh_array_try_push_back_of(&array, values + 1, 2));
    ASSERT_EQ(lh_array_get_size(&array), 3u);
    for (int i = 0; i < 3; ++i)
    {
        const auto *value =
            static_cast<int *>(lh_array_get_ptr(&array, static_cast<lh_uindex_t>(i)));
        EXPECT_EQ(*value, i + 1);
    }
    lh_array_deinit(&array);
}
