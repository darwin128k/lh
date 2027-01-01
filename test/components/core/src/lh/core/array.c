#include <stdlib.h>

#include <lh/core/array.h>
#include <lh/core/runtime/allocator.h>
#include <lh/core/size/limits.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/items.h>
#include <lh/test/list.h>

struct int_vector
{
    lh_array_t v;
};

typedef struct int_vector int_vector_t;

lh_void
int_vector_push(int_vector_t *self, int value)
{
    lh_array_push_back(&self->v, &value);
}

int
int_vector_at(const int_vector_t *self, lh_uindex_t index)
{
    return *(const int *)lh_array_get_ptr(&self->v, index);
}

lh_void
int_vector_init(int_vector_t *self)
{
    const int_vector_t zero = {0};

    *self = zero;

    lh_array_init(&self->v, sizeof(int));
}

lh_void
int_vector_deinit(int_vector_t *self)
{
    lh_array_deinit(&self->v);
}

lh_void
array_size_set_and_measured_in_bytes(lh_test_t *test)
{
    int_vector_t a;

    int_vector_init(&a);
    int_vector_push(&a, 1);
    int_vector_push(&a, 2);
    int_vector_push(&a, 3);
    lh_test_check_eq(test, lh_array_get_size_of_bytes(&a.v), 3 * sizeof(int));

    lh_array_set_size(&a.v, 2);
    lh_test_check_eq(test, lh_array_get_size(&a.v), 2u);
    lh_test_check_eq(test, lh_array_get_size_of_bytes(&a.v), 2 * sizeof(int));
    lh_test_check_eq(test, lh_array_get_end(&a.v), (lh_ptr)((int *)lh_array_get_begin(&a.v) + 2));
    int_vector_deinit(&a);
}

lh_void
array_push_back_appends_from_empty_and_grows(lh_test_t *test)
{
    int_vector_t iv;

    int_vector_init(&iv);
    lh_test_check_eq(test, lh_array_get_size(&iv.v), 0u);

    for (int i = 0; i < 100; ++i)
    {
        int_vector_push(&iv, i);
    }

    lh_test_require_eq(test, lh_array_get_size(&iv.v), 100u);
    for (int i = 0; i < 100; ++i)
    {
        lh_test_check_eq(test, int_vector_at(&iv, (lh_uindex_t)i), i);
    }
    int_vector_deinit(&iv);
}

lh_void
array_push_back_fast_path_within_reserved_capacity_matches_growth_path(lh_test_t *test)
{
    int_vector_t iv;

    int_vector_init(&iv);
    lh_array_reserve(&iv.v, 8);
    const lh_usize_t capacity_before = lh_array_get_capacity(&iv.v);

    for (int i = 0; i < 8; ++i)
    {
        int_vector_push(&iv, i);
    }

    // No reallocation should have happened: capacity is unchanged, size matches pushes.
    lh_test_check_eq(test, lh_array_get_capacity(&iv.v), capacity_before);
    lh_test_require_eq(test, lh_array_get_size(&iv.v), 8u);
    for (int i = 0; i < 8; ++i)
    {
        lh_test_check_eq(test, int_vector_at(&iv, (lh_uindex_t)i), i);
    }
    int_vector_deinit(&iv);
}

lh_void
array_push_back_crossing_reserved_capacity_falls_back_and_still_grows(lh_test_t *test)
{
    int_vector_t iv;

    int_vector_init(&iv);
    lh_array_reserve(&iv.v, 4);

    for (int i = 0; i < 4; ++i)
    {
        int_vector_push(&iv, i); // fast path: room already reserved
    }
    int_vector_push(&iv, 4); // must fall back to the growing path: capacity was exactly full

    lh_test_require_eq(test, lh_array_get_size(&iv.v), 5u);
    lh_test_check_ge(test, lh_array_get_capacity(&iv.v), 5u);
    for (int i = 0; i <= 4; ++i)
    {
        lh_test_check_eq(test, int_vector_at(&iv, (lh_uindex_t)i), i);
    }
    int_vector_deinit(&iv);
}

lh_void
array_assign_copies_elements(lh_test_t *test)
{
    int_vector_t a;

    int_vector_init(&a);

    int_vector_push(&a, 1);
    int_vector_push(&a, 2);
    int_vector_t b;

    int_vector_init(&b);
    int_vector_push(&b, 9);
    lh_array_assign(&b.v, &a.v);
    lh_test_require_eq(test, lh_array_get_size(&b.v), 2u);
    lh_test_check_eq(test, int_vector_at(&b, 0), 1);
    lh_test_check_eq(test, int_vector_at(&b, 1), 2);
    lh_array_assign(&a.v, &a.v);
    lh_test_require_eq(test, lh_array_get_size(&a.v), 2u);
    int_vector_deinit(&a);
    int_vector_deinit(&b);
}

lh_int_t
cmp_int(const lh_ptr a, const lh_ptr b, lh_ptr unused)
{
    (lh_void) unused;
    const int x = *(const int *)a;
    const int y = *(const int *)b;
    return (x > y) - (x < y);
}

lh_void
array_erase_of_removes_a_range_and_keeps_order(lh_test_t *test)
{
    int_vector_t iv;

    int_vector_init(&iv);
    {
        const int values[] = {0, 1, 2, 3, 4, 5};

        lh_array_push_back_of(&iv.v, values, sizeof(values) / sizeof(values[0]));
    }
    lh_array_erase_of(&iv.v, 1, 3);
    lh_test_check_items_eq(test, lh_array_get_begin(&iv.v), lh_array_get_size(&iv.v), int, 0, 4, 5);
    lh_array_erase_of(&iv.v, 1, 2); // the tail
    lh_test_check_items_eq(test, lh_array_get_begin(&iv.v), lh_array_get_size(&iv.v), int, 0);
    lh_array_erase_of(&iv.v, 1, 0); // empty range at the end
    lh_test_check_items_eq(test, lh_array_get_begin(&iv.v), lh_array_get_size(&iv.v), int, 0);

    int removed = 0;
    lh_array_erase(&iv.v, 0, &removed);
    lh_test_check_eq(test, removed, 0);
    lh_test_check(test, lh_array_is_empty(&iv.v));
    int_vector_deinit(&iv);
}

lh_void
array_append_copies_other_and_leaves_it_untouched(lh_test_t *test)
{
    int_vector_t a;

    int_vector_init(&a);
    {
        const int values[] = {1, 2};

        lh_array_push_back_of(&a.v, values, sizeof(values) / sizeof(values[0]));
    }
    int_vector_t b;

    int_vector_init(&b);
    {
        const int values[] = {3, 4, 5};

        lh_array_push_back_of(&b.v, values, sizeof(values) / sizeof(values[0]));
    }
    lh_array_append(&a.v, &b.v);
    lh_test_check_items_eq(test, lh_array_get_begin(&a.v), lh_array_get_size(&a.v), int, 1, 2, 3, 4,
                           5);
    lh_test_check_items_eq(test, lh_array_get_begin(&b.v), lh_array_get_size(&b.v), int, 3, 4, 5);
    int_vector_deinit(&a);
    int_vector_deinit(&b);
}

lh_void
array_append_to_itself_doubles_even_when_growing(lh_test_t *test)
{
    int_vector_t a;

    int_vector_init(&a);
    {
        const int values[] = {1, 2, 3};

        lh_array_push_back_of(&a.v, values, sizeof(values) / sizeof(values[0]));
    }
    lh_array_reserve(&a.v, 3); // full: appending must reallocate first
    lh_array_append(&a.v, &a.v);
    lh_test_check_items_eq(test, lh_array_get_begin(&a.v), lh_array_get_size(&a.v), int, 1, 2, 3, 1,
                           2, 3);
    int_vector_deinit(&a);
}

lh_void
array_merge_into_empty_takes_the_block(lh_test_t *test)
{
    int_vector_t b;

    int_vector_init(&b);
    {
        const int values[] = {7, 8, 9};

        lh_array_push_back_of(&b.v, values, sizeof(values) / sizeof(values[0]));
    }
    const lh_ptr block = lh_array_get_data(&b.v);
    int_vector_t a;

    int_vector_init(&a);
    lh_array_merge(&a.v, &b.v);
    lh_test_check_items_eq(test, lh_array_get_begin(&a.v), lh_array_get_size(&a.v), int, 7, 8, 9);
    lh_test_check_eq(test, lh_array_get_data(&a.v), block);
    lh_test_check(test, lh_array_is_empty(&b.v));
    lh_test_check_eq(test, lh_array_get_capacity(&b.v), 0u);
    int_vector_push(&b, 1); // still usable
    lh_test_check_items_eq(test, lh_array_get_begin(&b.v), lh_array_get_size(&b.v), int, 1);
    int_vector_deinit(&b);
    int_vector_deinit(&a);
}

lh_void
array_merge_into_non_empty_appends_and_drains(lh_test_t *test)
{
    int_vector_t a;

    int_vector_init(&a);
    {
        const int values[] = {1};

        lh_array_push_back_of(&a.v, values, sizeof(values) / sizeof(values[0]));
    }
    int_vector_t b;

    int_vector_init(&b);
    {
        const int values[] = {2, 3};

        lh_array_push_back_of(&b.v, values, sizeof(values) / sizeof(values[0]));
    }
    lh_array_merge(&a.v, &b.v);
    lh_test_check_items_eq(test, lh_array_get_begin(&a.v), lh_array_get_size(&a.v), int, 1, 2, 3);
    lh_test_check(test, lh_array_is_empty(&b.v));
    lh_array_merge(&a.v, &a.v); // self: no-op
    lh_test_check_items_eq(test, lh_array_get_begin(&a.v), lh_array_get_size(&a.v), int, 1, 2, 3);
    int_vector_deinit(&a);
    int_vector_deinit(&b);
}

lh_void
array_index_of_finds_first_whole_element_only(lh_test_t *test)
{
    int_vector_t iv;

    int_vector_init(&iv);
    // 0x100 then 0: bytes "00 01 00 00 | 00 00 00 00" on little-endian
    // contain 0x00000001's bytes at a misaligned offset, which must not match.
    {
        const int values[] = {0x100, 0, 5, 1, 5};

        lh_array_push_back_of(&iv.v, values, sizeof(values) / sizeof(values[0]));
    }
    int five = 5;
    int one = 1;
    int missing = 42;
    lh_test_check_eq(test, lh_array_index_of(&iv.v, &five), 2u);
    lh_test_check_eq(test, lh_array_index_of(&iv.v, &one), 3u);
    lh_test_check_eq(test, lh_array_index_of(&iv.v, &missing), LH_ARRAY_INVALID);
    lh_test_check(test, lh_array_contains(&iv.v, &one));
    lh_test_check(test, !lh_array_contains(&iv.v, &missing));

    int_vector_t empty;

    int_vector_init(&empty);
    lh_test_check_eq(test, lh_array_index_of(&empty.v, &one), LH_ARRAY_INVALID);
    int_vector_deinit(&iv);
    int_vector_deinit(&empty);
}

lh_void
array_fill_sets_every_element(lh_test_t *test)
{
    int_vector_t iv;

    int_vector_init(&iv);
    lh_array_resize(&iv.v, 5);
    int value = -3;
    lh_array_fill(&iv.v, &value);
    lh_test_check_items_eq(test, lh_array_get_begin(&iv.v), lh_array_get_size(&iv.v), int, -3, -3,
                           -3, -3, -3);
    int_vector_deinit(&iv);
}

lh_void
array_reverse_odd_even_and_tiny(lh_test_t *test)
{
    int_vector_t odd;

    int_vector_init(&odd);
    {
        const int values[] = {1, 2, 3, 4, 5};

        lh_array_push_back_of(&odd.v, values, sizeof(values) / sizeof(values[0]));
    }
    lh_array_reverse(&odd.v);
    lh_test_check_items_eq(test, lh_array_get_begin(&odd.v), lh_array_get_size(&odd.v), int, 5, 4,
                           3, 2, 1);

    int_vector_t even;

    int_vector_init(&even);
    {
        const int values[] = {1, 2, 3, 4};

        lh_array_push_back_of(&even.v, values, sizeof(values) / sizeof(values[0]));
    }
    lh_array_reverse(&even.v);
    lh_test_check_items_eq(test, lh_array_get_begin(&even.v), lh_array_get_size(&even.v), int, 4, 3,
                           2, 1);

    int_vector_t one;

    int_vector_init(&one);
    {
        const int values[] = {9};

        lh_array_push_back_of(&one.v, values, sizeof(values) / sizeof(values[0]));
    }
    lh_array_reverse(&one.v);
    lh_test_check_items_eq(test, lh_array_get_begin(&one.v), lh_array_get_size(&one.v), int, 9);
    int_vector_deinit(&odd);
    int_vector_deinit(&even);
    int_vector_deinit(&one);
}

lh_void
array_sort_sorts_many_values(lh_test_t *test)
{
    int expected[1000];
    int count = 0;
    unsigned state = 12345u;
    int_vector_t iv;

    int_vector_init(&iv);
    for (int i = 0; i < 1000; ++i)
    {
        state = state * 1103515245u + 12345u;
        const int value = (int)((state >> 16) % 100u) - 50;
        int at = count++;

        int_vector_push(&iv, value);
        for (; at > 0 && expected[at - 1] > value; --at)
        {
            expected[at] = expected[at - 1];
        }
        expected[at] = value;
    }
    lh_array_sort(&iv.v, cmp_int, lh_null);
    lh_test_require_eq(test, lh_array_get_size(&iv.v), 1000u);
    lh_test_check_bytes_eq(test, lh_array_get_begin(&iv.v), expected, sizeof(expected));
    int_vector_deinit(&iv);
}

struct pair
{
    int key;
    int order;
};

typedef struct pair pair_t;

lh_int_t
cmp_pair_key(const lh_ptr a, const lh_ptr b, lh_ptr unused)
{
    (lh_void) unused;
    return ((const pair_t *)a)->key - ((const pair_t *)b)->key;
}

lh_void
array_sort_is_stable(lh_test_t *test)
{
    lh_array_t v;
    lh_array_init(&v, sizeof(pair_t));
    const pair_t input[] = {{2, 0}, {1, 1}, {2, 2}, {1, 3}, {0, 4}, {2, 5}, {1, 6}};
    lh_array_push_back_of(&v, input, 7);
    lh_array_sort(&v, cmp_pair_key, lh_null);

    const pair_t expected[] = {{0, 4}, {1, 1}, {1, 3}, {1, 6}, {2, 0}, {2, 2}, {2, 5}};
    for (lh_uindex_t i = 0; i < 7; ++i)
    {
        const pair_t *p = (const pair_t *)lh_array_get_ptr(&v, i);
        lh_test_check_eq(test, p->key, expected[i].key);
        lh_test_check_eq(test, p->order, expected[i].order);
    }
    lh_array_deinit(&v);
}

lh_void
array_unique_after_sort_leaves_distinct_values(lh_test_t *test)
{
    int_vector_t iv;

    int_vector_init(&iv);
    {
        const int values[] = {3, 1, 3, 2, 1, 1, 3};

        lh_array_push_back_of(&iv.v, values, sizeof(values) / sizeof(values[0]));
    }
    lh_array_sort(&iv.v, cmp_int, lh_null);
    lh_array_unique(&iv.v, cmp_int, lh_null);
    lh_test_check_items_eq(test, lh_array_get_begin(&iv.v), lh_array_get_size(&iv.v), int, 1, 2, 3);
    int_vector_deinit(&iv);
}

lh_bool_t
is_even(const lh_ptr value, lh_ptr context)
{
    ++*(int *)context;
    return *(const int *)value % 2 == 0;
}

lh_void
array_filter_keeps_matching_in_order(lh_test_t *test)
{
    int_vector_t iv;

    int_vector_init(&iv);
    {
        const int values[] = {1, 2, 3, 4, 6, 7, 8};

        lh_array_push_back_of(&iv.v, values, sizeof(values) / sizeof(values[0]));
    }
    int calls = 0;
    lh_array_filter(&iv.v, is_even, &calls);
    lh_test_check_items_eq(test, lh_array_get_begin(&iv.v), lh_array_get_size(&iv.v), int, 2, 4, 6,
                           8);
    lh_test_check_eq(test, calls, 7);
    int_vector_deinit(&iv);
}

lh_void
array_try_reserve_failure_and_size_overflow_leave_array_intact(lh_test_t *test)
{
    lh_array_t array;
    lh_array_init(&array, sizeof(int));
    int value = 42;
    lh_array_push_back(&array, &value);
    const lh_usize_t capacity = lh_array_get_capacity(&array);
    const lh_ptr begin = lh_array_get_begin(&array);
    lh_test_check(test, !lh_array_try_reserve(&array, LH_USIZE_T_MAX));
    lh_test_check_eq(test, lh_array_get_capacity(&array), capacity);
    lh_test_check_eq(test, lh_array_get_begin(&array), begin);
    lh_test_check_eq(test, lh_array_get_size(&array), 1u);
    lh_test_check_eq(test, *(int *)lh_array_get_ptr(&array, 0), 42);
    lh_memory_allocator_t saved;
    lh_memory_allocator_assign(&saved, lh_runtime_allocator_get());
    lh_memory_allocator_set_alloc_cb(lh_runtime_allocator_get_mut(), lh_null);
    lh_test_check(test, lh_array_try_reserve(&array, capacity));
    lh_test_check(test, !lh_array_try_reserve(&array, capacity + 1));
    lh_test_check_eq(test, lh_array_get_capacity(&array), capacity);
    lh_test_check_eq(test, lh_array_get_begin(&array), begin);
    lh_test_check_eq(test, *(int *)lh_array_get_ptr(&array, 0), 42);
    lh_memory_allocator_assign(lh_runtime_allocator_get_mut(), &saved);
    lh_array_deinit(&array);
}

/* An allocator that counts what goes through it, over malloc. */
struct counting
{
    int allocs;
    int reallocs;
    int frees;
    lh_memory_allocator_t allocator;
};

typedef struct counting counting_t;

lh_ptr
counting_alloc(lh_self_ptr self, lh_usize_t size)
{
    ++((counting_t *)self)->allocs;
    return malloc(size);
}

lh_ptr
counting_realloc(lh_self_ptr self, lh_ptr ptr, lh_usize_t unused, lh_usize_t new_size)
{
    (lh_void) unused;
    ++((counting_t *)self)->reallocs;
    return realloc(ptr, new_size);
}

lh_void
counting_dealloc(lh_self_ptr self, lh_ptr ptr)
{
    ++((counting_t *)self)->frees;
    free(ptr);
}

int
counting_taken(const counting_t *self)
{
    return self->allocs + self->reallocs;
}

lh_void
counting_init(counting_t *self)
{
    const counting_t zero = {0};

    *self = zero;

    lh_memory_allocator_init(&self->allocator, counting_alloc, counting_dealloc);
    lh_memory_allocator_set_realloc_cb(&self->allocator, counting_realloc);
    lh_memory_allocator_set_context(&self->allocator, self);
}

int
compare_ints(const lh_ptr a, const lh_ptr b, lh_ptr unused)
{
    (lh_void) unused;
    const int x = *(const int *)a;
    const int y = *(const int *)b;
    return (x > y) - (x < y);
}

lh_void
array_init_uses_the_runtime_allocator(lh_test_t *test)
{
    lh_array_t array;
    lh_array_init(&array, sizeof(int));

    lh_test_check_eq(test, lh_array_get_allocator_mut(&array), lh_runtime_allocator_get_mut());
    lh_array_deinit(&array);
}

lh_void
array_init_by_grows_and_frees_through_the_given_allocator(lh_test_t *test)
{
    counting_t heap;

    counting_init(&heap);
    lh_array_t array;
    lh_array_init_by(&array, sizeof(int), &heap.allocator);

    lh_test_check_eq(test, lh_array_get_allocator_mut(&array), &heap.allocator);
    lh_test_check_eq(test, counting_taken(&heap), 0);
    for (int i = 0; i < 100; ++i)
    {
        lh_array_push_back(&array, &i);
    }
    lh_test_check_gt(test, counting_taken(&heap), 0);
    lh_test_check_eq(test, *(int *)lh_array_get_ptr(&array, 99), 99);
    lh_array_deinit(&array);
    lh_test_check_eq(test, heap.frees, 1);
}

lh_void
array_init_by_sorts_with_scratch_from_the_given_allocator(lh_test_t *test)
{
    counting_t heap;

    counting_init(&heap);
    lh_array_t array;
    lh_array_init_by(&array, sizeof(int), &heap.allocator);
    const int values[] = {5, 3, 9, 1};

    for (lh_usize_t i_value = 0; i_value < sizeof(values) / sizeof(values[0]); ++i_value)
    {
        const int value = values[i_value];

        lh_array_push_back(&array, &value);
    }
    const int before = counting_taken(&heap);
    const int freed = heap.frees;

    lh_array_sort(&array, compare_ints, lh_null);
    lh_test_check_eq(test, counting_taken(&heap), before + 1);
    lh_test_check_eq(test, heap.frees, freed + 1);
    lh_test_check_eq(test, *(int *)lh_array_get_ptr(&array, 0), 1);
    lh_test_check_eq(test, *(int *)lh_array_get_ptr(&array, 3), 9);
    lh_array_deinit(&array);
}

lh_void
array_init_by_merge_across_allocators_copies_instead_of_taking_the_block(lh_test_t *test)
{
    counting_t mine;

    counting_init(&mine);
    lh_array_t self;
    lh_array_init_by(&self, sizeof(int), &mine.allocator);
    lh_array_t other;
    counting_t theirs;

    counting_init(&theirs);
    lh_array_init_by(&other, sizeof(int), &theirs.allocator);
    const int values[] = {1, 2, 3};

    for (lh_usize_t i_value = 0; i_value < sizeof(values) / sizeof(values[0]); ++i_value)
    {
        const int value = values[i_value];

        lh_array_push_back(&other, &value);
    }

    lh_array_merge(&self, &other);
    lh_test_check_eq(test, lh_array_get_size(&self), 3U);
    lh_test_check(test, lh_array_is_empty(&other));
    lh_test_check_gt(test, counting_taken(&mine), 0);
    lh_array_deinit(&self);
    lh_array_deinit(&other);
    lh_test_check_eq(test, mine.frees, 1);
    lh_test_check_eq(test, theirs.frees, 1);
}

lh_void
array_init_by_merge_within_one_allocator_takes_the_block(lh_test_t *test)
{
    counting_t heap;

    counting_init(&heap);
    lh_array_t self;
    lh_array_init_by(&self, sizeof(int), &heap.allocator);
    lh_array_t other;
    lh_array_init_by(&other, sizeof(int), &heap.allocator);
    const int values[] = {1, 2, 3};

    for (lh_usize_t i_value = 0; i_value < sizeof(values) / sizeof(values[0]); ++i_value)
    {
        const int value = values[i_value];

        lh_array_push_back(&other, &value);
    }
    const lh_ptr block = lh_array_get_begin(&other);
    const int taken = counting_taken(&heap);

    lh_array_merge(&self, &other);
    lh_test_check_eq(test, lh_array_get_begin(&self), block);
    lh_test_check_eq(test, counting_taken(&heap), taken);
    lh_array_deinit(&self);
    lh_array_deinit(&other);
}

lh_ptr
refuse_alloc(lh_self_ptr unused, lh_usize_t unused_2)
{
    (lh_void) unused;
    (lh_void) unused_2;
    return lh_null;
}

lh_void
refuse_dealloc(lh_self_ptr unused, lh_ptr unused_2)
{
    (lh_void) unused;
    (lh_void) unused_2;
}

lh_void
array_try_insert_of_a_refused_growth_leaves_the_array_intact(lh_test_t *test)
{
    lh_memory_allocator_t refusing;
    lh_memory_allocator_init(&refusing, &refuse_alloc, &refuse_dealloc);
    lh_array_t array;
    lh_array_init_by(&array, sizeof(int), &refusing);
    const int values[] = {1, 2, 3};

    lh_test_check(test, lh_array_try_insert_of(&array, 0, values, 0));
    lh_test_check(test, !lh_array_try_insert_of(&array, 0, values, 3));
    lh_test_check(test, !lh_array_try_push_back_of(&array, values, 3));
    lh_test_check_eq(test, lh_array_get_size(&array), 0u);
    lh_test_check_eq(test, lh_array_get_capacity(&array), 0u);
    lh_test_check_death(test, lh_array_insert_of(&array, 0, values, 3));
    lh_array_deinit(&array);
}

lh_void
array_try_push_back_of_appends_in_order(lh_test_t *test)
{
    lh_array_t array;
    lh_array_init(&array, sizeof(int));
    const int values[] = {1, 2, 3};

    lh_test_check(test, lh_array_try_push_back_of(&array, values, 1));
    lh_test_check(test, lh_array_try_push_back_of(&array, values + 1, 2));
    lh_test_require_eq(test, lh_array_get_size(&array), 3u);
    for (int i = 0; i < 3; ++i)
    {
        const int *value = (int *)(lh_array_get_ptr(&array, (lh_uindex_t)i));
        lh_test_check_eq(test, *value, i + 1);
    }
    lh_array_deinit(&array);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(array_size, set_and_measured_in_bytes),
    lh_test_entry_of(array_push_back, appends_from_empty_and_grows),
    lh_test_entry_of(array_push_back, fast_path_within_reserved_capacity_matches_growth_path),
    lh_test_entry_of(array_push_back, crossing_reserved_capacity_falls_back_and_still_grows),
    lh_test_entry_of(array_assign, copies_elements),
    lh_test_entry_of(array_erase_of, removes_a_range_and_keeps_order),
    lh_test_entry_of(array_append, copies_other_and_leaves_it_untouched),
    lh_test_entry_of(array_append, to_itself_doubles_even_when_growing),
    lh_test_entry_of(array_merge, into_empty_takes_the_block),
    lh_test_entry_of(array_merge, into_non_empty_appends_and_drains),
    lh_test_entry_of(array_index_of, finds_first_whole_element_only),
    lh_test_entry_of(array_fill, sets_every_element),
    lh_test_entry_of(array_reverse, odd_even_and_tiny),
    lh_test_entry_of(array_sort, sorts_many_values),
    lh_test_entry_of(array_sort, is_stable),
    lh_test_entry_of(array_unique, after_sort_leaves_distinct_values),
    lh_test_entry_of(array_filter, keeps_matching_in_order),
    lh_test_entry_of(array_try_reserve, failure_and_size_overflow_leave_array_intact),
    lh_test_entry_of(array_init, uses_the_runtime_allocator),
    lh_test_entry_of(array_init_by, grows_and_frees_through_the_given_allocator),
    lh_test_entry_of(array_init_by, sorts_with_scratch_from_the_given_allocator),
    lh_test_entry_of(array_init_by, merge_across_allocators_copies_instead_of_taking_the_block),
    lh_test_entry_of(array_init_by, merge_within_one_allocator_takes_the_block),
    lh_test_entry_of(array_try_insert_of, a_refused_growth_leaves_the_array_intact),
    lh_test_entry_of(array_try_push_back_of, appends_in_order),
};

const lh_test_list_t lh_core_array_tests = lh_test_list_initializer(entries);
