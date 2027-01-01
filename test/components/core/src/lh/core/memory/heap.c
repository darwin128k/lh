#include <stdint.h>
#include <string.h>

#include <lh/core/array.h>
#include <lh/core/memory/allocator/initializer.h>
#include <lh/core/memory/heap.h>
#include <lh/core/memory/heap/node.h>
#include <lh/core/memory/sized/allocator.h>
#include <lh/core/runtime/allocator.h>
#include <lh/core/size/limits.h>
#include <lh/test/buffer.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

#define BUFFER_SIZE 8192U

struct memory_heap_test
{
    _Alignas(LH_MEMORY_HEAP_BLOCK_ALIGN) lh_byte_t buffer[BUFFER_SIZE];
    lh_memory_heap_t heap;
};

typedef struct memory_heap_test memory_heap_test_t;

lh_void
memory_heap_test_init(memory_heap_test_t *self)
{
    const memory_heap_test_t zero = {0};

    *self = zero;
    lh_memory_heap_init(&self->heap, self->buffer, sizeof(self->buffer));
}

lh_void
memory_heap_block_align_request_rounds_up_and_guards_overflow(lh_test_t *test)
{
    lh_usize_t out = 0U;

    lh_test_require(test, lh_memory_heap_block_try_align_request(0U, &out));
    lh_test_check_eq(test, out, LH_MEMORY_HEAP_BLOCK_MIN_SIZE);

    lh_test_require(test, lh_memory_heap_block_try_align_request(1U, &out));
    lh_test_check_eq(test, out, LH_MEMORY_HEAP_BLOCK_MIN_SIZE);

    lh_test_require(test, lh_memory_heap_block_try_align_request(
                              LH_MEMORY_HEAP_BLOCK_MIN_PAYLOAD_SIZE + 1U, &out));
    lh_test_check_eq(test, out, LH_MEMORY_HEAP_BLOCK_MIN_SIZE + LH_MEMORY_HEAP_BLOCK_ALIGN);

    lh_test_check(test, !lh_memory_heap_block_try_align_request(LH_USIZE_T_MAX, &out));
}

lh_void
memory_heap_init_rejects_null_zero_and_undersized_buffers(lh_test_t *test)
{
    _Alignas(LH_MEMORY_HEAP_BLOCK_ALIGN) lh_byte_t tiny[LH_MEMORY_HEAP_MIN_BUFFER_SIZE - 1U] = {0};
    _Alignas(LH_MEMORY_HEAP_BLOCK_ALIGN) lh_byte_t exact[LH_MEMORY_HEAP_MIN_BUFFER_SIZE] = {0};
    _Alignas(LH_MEMORY_HEAP_BLOCK_ALIGN)
        lh_byte_t shifted[LH_MEMORY_HEAP_MIN_BUFFER_SIZE + 1U] = {0};
    lh_memory_heap_t heap = {0};

    lh_test_check(test, !lh_memory_heap_try_init(&heap, lh_null, 256U));
    lh_test_check(test, !lh_memory_heap_is_initialized(&heap));

    lh_test_check(test, !lh_memory_heap_try_init(&heap, tiny, 0U));
    lh_test_check(test, !lh_memory_heap_try_init(&heap, tiny, sizeof(tiny)));

    /* Unaligned start consumes up to (ALIGN - 1) bytes, leaving too little here. */
    lh_test_check(test,
                  !lh_memory_heap_try_init(&heap, shifted + 1U, LH_MEMORY_HEAP_MIN_BUFFER_SIZE));

    /* Exact aligned minimum holds one minimum block plus sentinel. */
    lh_test_require(test, lh_memory_heap_try_init(&heap, exact, sizeof(exact)));
    lh_test_check(test, lh_memory_heap_is_initialized(&heap));
    lh_test_check_eq(test, lh_memory_heap_get_total_size(&heap), LH_MEMORY_HEAP_BLOCK_MIN_SIZE);
    lh_test_check_eq(test, lh_memory_heap_get_free_size(&heap), LH_MEMORY_HEAP_BLOCK_MIN_SIZE);
    lh_test_check_eq(test, lh_memory_heap_get_used_size(&heap), 0U);

    lh_ptr p = lh_memory_heap_try_alloc(&heap, 1U);
    lh_test_require_ne(test, p, lh_null);
    lh_test_check_eq(test, lh_memory_heap_get_free_size(&heap), 0U);
    lh_test_check_eq(test, lh_memory_heap_try_alloc(&heap, 1U), lh_null);

    lh_memory_heap_dealloc(&heap, p);
    lh_test_check_eq(test, lh_memory_heap_get_free_size(&heap), LH_MEMORY_HEAP_BLOCK_MIN_SIZE);

    lh_memory_heap_deinit(&heap);
    lh_test_check(test, !lh_memory_heap_is_initialized(&heap));
    lh_test_check_eq(test, lh_memory_heap_get_total_size(&heap), 0U);
    lh_test_check_eq(test, lh_memory_heap_try_alloc(&heap, 8U), lh_null);
}

lh_void
memory_heap_init_handles_unaligned_larger_buffer(lh_test_t *test)
{
    _Alignas(LH_MEMORY_HEAP_BLOCK_ALIGN) lh_byte_t raw[1024] = {0};
    lh_memory_heap_t heap = {0};

    lh_test_require(test, lh_memory_heap_try_init(&heap, raw + 3U, sizeof(raw) - 3U));
    lh_test_check_eq(test, (uintptr_t)lh_memory_heap_get_begin(&heap) % LH_MEMORY_HEAP_BLOCK_ALIGN,
                     0U);

    lh_ptr p = lh_memory_heap_alloc(&heap, 64U);
    lh_test_check_eq(test, (uintptr_t)p % LH_MEMORY_HEAP_BLOCK_ALIGN, 0U);
    memset(p, 0xA5, 64U);
    lh_memory_heap_dealloc(&heap, p);
    lh_test_check_eq(test, lh_memory_heap_get_used_size(&heap), 0U);
}

lh_void
memory_heap_test_alloc_alignment_zero_size_and_overflow(lh_test_t *test)
{
    memory_heap_test_t self;

    memory_heap_test_init(&self);
    lh_ptr zero_blk = lh_memory_heap_try_alloc(&self.heap, 0U);
    lh_test_require_ne(test, zero_blk, lh_null);
    lh_test_check_eq(test, (uintptr_t)zero_blk % LH_MEMORY_HEAP_BLOCK_ALIGN, 0U);
    lh_test_check(test, lh_memory_heap_contains(&self.heap, zero_blk));
    lh_test_check(test, !lh_memory_heap_contains(&self.heap, self.buffer));
    lh_test_check(test, !lh_memory_heap_contains(&self.heap, lh_null));

    lh_ptr a = lh_memory_heap_alloc(&self.heap, 17U);
    lh_ptr b = lh_memory_heap_alloc(&self.heap, 255U);
    lh_test_check_eq(test, (uintptr_t)a % LH_MEMORY_HEAP_BLOCK_ALIGN, 0U);
    lh_test_check_eq(test, (uintptr_t)b % LH_MEMORY_HEAP_BLOCK_ALIGN, 0U);
    lh_test_check_eq(test, lh_memory_heap_try_alloc(&self.heap, LH_USIZE_T_MAX), lh_null);
    lh_test_check_eq(test, lh_memory_heap_try_alloc(&self.heap, BUFFER_SIZE * 2U), lh_null);

    lh_memory_heap_dealloc(&self.heap, lh_null);
    lh_memory_heap_dealloc(&self.heap, zero_blk);
    lh_memory_heap_dealloc(&self.heap, a);
    lh_memory_heap_dealloc(&self.heap, b);
    lh_test_check_eq(test, lh_memory_heap_get_free_size(&self.heap),
                     lh_memory_heap_get_total_size(&self.heap));
}

lh_void
memory_heap_test_coalesces_left_right_and_both_neighbors(lh_test_t *test)
{
    memory_heap_test_t self;

    memory_heap_test_init(&self);
    const lh_usize_t chunk = (BUFFER_SIZE / 8U);
    lh_ptr p1 = lh_memory_heap_alloc(&self.heap, chunk);
    lh_ptr p2 = lh_memory_heap_alloc(&self.heap, chunk);
    lh_ptr p3 = lh_memory_heap_alloc(&self.heap, chunk);
    /* Consume all remaining free space so no unrelated tail block satisfies chunk * 3U. */
    lh_ptr guard = lh_memory_heap_alloc(&self.heap, lh_memory_heap_get_free_size(&self.heap) -
                                                        LH_MEMORY_HEAP_BLOCK_HEADER_SIZE);
    lh_test_require_ne(test, guard, lh_null);

    /* Freeing outer neighbors then middle must bridge p1 + p2 + p3 into one block. */
    lh_memory_heap_dealloc(&self.heap, p1);
    lh_memory_heap_dealloc(&self.heap, p3);
    lh_test_check_eq(test, lh_memory_heap_try_alloc(&self.heap, chunk * 3U), lh_null);

    lh_memory_heap_dealloc(&self.heap, p2);
    lh_ptr big = lh_memory_heap_try_alloc(&self.heap, chunk * 3U);
    lh_test_require_ne(test, big, lh_null);
    lh_test_check_eq(test, big, p1);

    lh_memory_heap_dealloc(&self.heap, guard);
    lh_memory_heap_dealloc(&self.heap, big);
    lh_test_check_eq(test, lh_memory_heap_get_used_size(&self.heap), 0U);
}

lh_void
memory_heap_test_exact_fit_fallback_succeeds_without_larger_buckets(lh_test_t *test)
{
    memory_heap_test_t self;

    memory_heap_test_init(&self);
    lh_usize_t total = lh_memory_heap_get_total_size(&self.heap);
    lh_ptr p1 = lh_memory_heap_alloc(&self.heap, total - LH_MEMORY_HEAP_BLOCK_HEADER_SIZE);
    lh_test_check_eq(test, lh_memory_heap_get_free_size(&self.heap), 0U);
    lh_memory_heap_dealloc(&self.heap, p1);

    /* Partition into two blocks where only the exact size-class bucket holds a match. */
    lh_ptr left = lh_memory_heap_alloc(&self.heap, 128U);
    lh_ptr right = lh_memory_heap_alloc(&self.heap, lh_memory_heap_get_free_size(&self.heap) -
                                                        LH_MEMORY_HEAP_BLOCK_HEADER_SIZE);
    lh_test_require_ne(test, right, lh_null);
    lh_test_check_eq(test, lh_memory_heap_get_free_size(&self.heap), 0U);

    lh_memory_heap_dealloc(&self.heap, left);
    lh_ptr exact = lh_memory_heap_try_alloc(&self.heap, 128U);
    lh_test_check_eq(test, exact, left);

    lh_memory_heap_dealloc(&self.heap, exact);
    lh_memory_heap_dealloc(&self.heap, right);
    lh_test_check_eq(test, lh_memory_heap_get_used_size(&self.heap), 0U);
}

lh_void
memory_heap_test_realloc_in_place_shrink_grow_move_and_oom(lh_test_t *test)
{
    memory_heap_test_t self;

    memory_heap_test_init(&self);
    lh_test_check_eq(test, lh_memory_heap_try_realloc(&self.heap, lh_null, 0U), lh_null);

    lh_ptr p = lh_memory_heap_try_realloc(&self.heap, lh_null, 64U);
    lh_test_require_ne(test, p, lh_null);
    memset(p, 0x3C, 64U);

    lh_ptr blocker = lh_memory_heap_alloc(&self.heap, 64U);
    memset(blocker, 0x7E, 64U);

    /* Freeing blocker lets p grow in place by absorbing the adjacent free block. */
    lh_memory_heap_dealloc(&self.heap, blocker);
    lh_ptr grown_in_place = lh_memory_heap_try_realloc(&self.heap, p, 128U);
    lh_test_check_eq(test, grown_in_place, p);
    for (lh_usize_t i = 0U; i < 64U; ++i)
    {
        lh_test_check_eq(test, ((lh_byte_t *)grown_in_place)[i], 0x3C);
    }

    /* Shrink splits the tail cleanly. */
    lh_ptr shrunk = lh_memory_heap_try_realloc(&self.heap, grown_in_place, 32U);
    lh_test_check_eq(test, shrunk, grown_in_place);
    const lh_usize_t used_after_shrink = lh_memory_heap_get_used_size(&self.heap);
    lh_test_check_lt(test, used_after_shrink, 128U);

    /* Block right neighbor so growing forces relocation. */
    lh_ptr wall = lh_memory_heap_alloc(&self.heap, 64U);
    lh_test_require_ne(test, wall, lh_null);
    memset(shrunk, 0x5A, 32U);

    /* OOM keeps original block and contents untouched. */
    lh_test_check_eq(test, lh_memory_heap_try_realloc(&self.heap, shrunk, BUFFER_SIZE * 2U),
                     lh_null);
    for (lh_usize_t i = 0U; i < 32U; ++i)
    {
        lh_test_check_eq(test, ((lh_byte_t *)shrunk)[i], 0x5A);
    }

    lh_ptr moved = lh_memory_heap_try_realloc(&self.heap, shrunk, 256U);
    lh_test_require_ne(test, moved, lh_null);
    lh_test_check_ne(test, moved, shrunk);
    for (lh_usize_t i = 0U; i < 32U; ++i)
    {
        lh_test_check_eq(test, ((lh_byte_t *)moved)[i], 0x5A);
    }

    lh_test_check_eq(test, lh_memory_heap_try_realloc(&self.heap, moved, 0U), lh_null);
    lh_memory_heap_dealloc(&self.heap, wall);
    lh_test_check_eq(test, lh_memory_heap_get_used_size(&self.heap), 0U);
}

lh_void
memory_heap_test_shrinks_and_merges_tail_with_free_right_neighbor(lh_test_t *test)
{
    memory_heap_test_t self;

    memory_heap_test_init(&self);
    lh_ptr a = lh_memory_heap_alloc(&self.heap, 512U);
    lh_ptr b = lh_memory_heap_alloc(&self.heap, 512U);
    lh_ptr c = lh_memory_heap_alloc(&self.heap, 64U);
    lh_test_require_ne(test, c, lh_null);

    lh_memory_heap_dealloc(&self.heap, b);
    lh_ptr shrunk = lh_memory_heap_try_realloc(&self.heap, a, 32U);
    lh_test_check_eq(test, shrunk, a);

    /* The split tail of a and freed b must be coalesced into one contiguous free block. */
    lh_ptr big = lh_memory_heap_try_alloc(&self.heap, 900U);
    lh_test_check_ne(test, big, lh_null);

    lh_memory_heap_dealloc(&self.heap, shrunk);
    lh_memory_heap_dealloc(&self.heap, big);
    lh_memory_heap_dealloc(&self.heap, c);
    lh_test_check_eq(test, lh_memory_heap_get_used_size(&self.heap), 0U);
}

lh_void
memory_heap_test_integrates_with_allocator_array_and_sized_allocator(lh_test_t *test)
{
    memory_heap_test_t self;

    memory_heap_test_init(&self);
    lh_memory_allocator_t alloc = lh_memory_allocator_empty_initializer();
    lh_memory_heap_init_allocator(&self.heap, &alloc);

    lh_array_t arr = {0};
    lh_array_init_by(&arr, sizeof(int), &alloc);
    for (int i = 0; i < 100; ++i)
    {
        lh_array_push_back(&arr, &i);
    }
    for (int i = 0; i < 100; ++i)
    {
        lh_test_check_eq(test, *(const int *)(lh_array_get_ptr(&arr, (lh_uindex_t)i)), i);
    }
    lh_array_deinit(&arr);
    lh_test_check_eq(test, lh_memory_heap_get_used_size(&self.heap), 0U);

    lh_ptr p = lh_memory_sized_allocator_alloc(&alloc, 48U);
    lh_test_require_ne(test, p, lh_null);
    lh_test_check_eq(test, lh_memory_sized_allocator_get_size(p), 48U);
    p = lh_memory_sized_allocator_realloc(&alloc, p, 128U);
    lh_test_require_ne(test, p, lh_null);
    lh_test_check_eq(test, lh_memory_sized_allocator_get_size(p), 128U);
    lh_memory_sized_allocator_dealloc(&alloc, p);
    lh_test_check_eq(test, lh_memory_heap_get_used_size(&self.heap), 0U);
}

lh_void
memory_heap_large_handles_top_overflow_bucket_above_highest_fl_class(lh_test_t *test)
{
    /* Exceed highest first-level class threshold (~1-2 MB) to exercise top overflow bucket scan. */
    const lh_usize_t large_size = 3U * 1024U * 1024U;
    lh_test_buffer_t backing;

    lh_test_buffer_init(&backing, large_size + LH_MEMORY_HEAP_BLOCK_ALIGN, 0u);
    lh_memory_heap_t heap = {0};
    lh_memory_heap_init(&heap, backing.data, backing.size);

    lh_ptr a = lh_memory_heap_alloc(&heap, 1024U * 1024U);
    lh_ptr b = lh_memory_heap_alloc(&heap, 1536U * 1024U);
    lh_memory_heap_dealloc(&heap, a);
    lh_memory_heap_dealloc(&heap, b);

    lh_ptr big = lh_memory_heap_alloc(&heap, 2U * 1024U * 1024U);
    lh_test_require_ne(test, big, lh_null);
    lh_memory_heap_dealloc(&heap, big);
    lh_test_check_eq(test, lh_memory_heap_get_used_size(&heap), 0U);
    lh_test_buffer_deinit(&backing);
}

lh_void
memory_heap_test_checked_forms_abort_on_invalid_input_or_oom(lh_test_t *test)
{
    memory_heap_test_t self;

    memory_heap_test_init(&self);
    lh_memory_heap_t bad = {0};
    lh_test_check_death_of_assert(test, lh_memory_heap_init(&bad, lh_null, 64U));
    lh_test_check_death_of_assert(test, lh_memory_heap_alloc(&self.heap, BUFFER_SIZE * 4U));

    lh_ptr p = lh_memory_heap_alloc(&self.heap, 32U);
    lh_test_check_death_of_assert(test, lh_memory_heap_realloc(&self.heap, p, BUFFER_SIZE * 4U));
    lh_memory_heap_dealloc(&self.heap, p);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(memory_heap_block, align_request_rounds_up_and_guards_overflow),
    lh_test_entry_of(memory_heap_init, rejects_null_zero_and_undersized_buffers),
    lh_test_entry_of(memory_heap_init, handles_unaligned_larger_buffer),
    lh_test_entry_of(memory_heap_test, alloc_alignment_zero_size_and_overflow),
    lh_test_entry_of(memory_heap_test, coalesces_left_right_and_both_neighbors),
    lh_test_entry_of(memory_heap_test, exact_fit_fallback_succeeds_without_larger_buckets),
    lh_test_entry_of(memory_heap_test, realloc_in_place_shrink_grow_move_and_oom),
    lh_test_entry_of(memory_heap_test, shrinks_and_merges_tail_with_free_right_neighbor),
    lh_test_entry_of(memory_heap_test, integrates_with_allocator_array_and_sized_allocator),
    lh_test_entry_of(memory_heap_large, handles_top_overflow_bucket_above_highest_fl_class),
    lh_test_entry_of(memory_heap_test, checked_forms_abort_on_invalid_input_or_oom),
};

const lh_test_list_t lh_core_memory_heap_tests = lh_test_list_initializer(entries);
