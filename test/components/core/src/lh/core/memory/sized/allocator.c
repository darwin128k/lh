#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <lh/core/memory/allocator/initializer.h>
#include <lh/core/memory/sized/allocator.h>
#include <lh/core/size/limits.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

/* The allocator's state: records what the sized functions ask of its callbacks. */
struct recording_heap
{
    int allocs;
    int deallocs;
    lh_usize_t last_alloc_size;
    lh_ptr last_alloc_block;
    lh_ptr last_dealloc_block;
};

typedef struct recording_heap recording_heap_t;

LH_COMPILER_EXTERN_C_BEGIN

lh_ptr
recording_alloc(lh_self_ptr self, lh_usize_t size)
{
    recording_heap_t *heap = (recording_heap_t *)self;
    ++heap->allocs;
    heap->last_alloc_size = size;
    heap->last_alloc_block = malloc((size_t)size);
    return heap->last_alloc_block;
}

lh_void
recording_dealloc(lh_self_ptr self, lh_ptr ptr)
{
    recording_heap_t *heap = (recording_heap_t *)self;
    ++heap->deallocs;
    heap->last_dealloc_block = ptr;
    free(ptr);
}

LH_COMPILER_EXTERN_C_END

struct sized_allocator
{
    recording_heap_t heap;
    lh_memory_sized_allocator_t sized;
};

typedef struct sized_allocator sized_allocator_t;

lh_void
sized_allocator_init(sized_allocator_t *self)
{
    const sized_allocator_t zero = {0};

    *self = zero;
    self->heap = (recording_heap_t){0};
    lh_memory_allocator_init(&self->sized, recording_alloc, recording_dealloc);
    lh_memory_allocator_set_context(&self->sized, &self->heap);
}

lh_void
memory_sized_allocator_bricks_map_data_and_block_both_ways(lh_test_t *test)
{
    _Alignas(16) lh_byte_t block[LH_MEMORY_SIZED_ALLOCATOR_HEADER_SIZE + 8] = {0};

    lh_ptr data = lh_memory_sized_allocator_get_data(block);
    lh_test_check_eq(test, (lh_byte_t *)data, block + LH_MEMORY_SIZED_ALLOCATOR_HEADER_SIZE);
    lh_test_check_eq(test, lh_memory_sized_allocator_get_block(data), (lh_ptr)block);

    lh_memory_sized_allocator_set_size(data, 8);
    lh_test_check_eq(test, lh_memory_sized_allocator_get_size(data), 8u);
    lh_test_check_eq(test, lh_memory_sized_allocator_get_block_size(8),
                     8u + LH_MEMORY_SIZED_ALLOCATOR_HEADER_SIZE);
}

lh_void
sized_allocator_remembers_the_size(lh_test_t *test)
{
    sized_allocator_t self;

    sized_allocator_init(&self);
    lh_ptr p = lh_memory_sized_allocator_alloc(&self.sized, 100);
    lh_test_require_ne(test, p, lh_null);
    lh_test_check_eq(test, lh_memory_sized_allocator_get_size(p), 100u);
    lh_memory_sized_allocator_dealloc(&self.sized, p);
}

lh_void
sized_allocator_asks_callbacks_for_size_plus_header_and_returns_data_past_it(lh_test_t *test)
{
    sized_allocator_t self;

    sized_allocator_init(&self);
    lh_ptr p = lh_memory_sized_allocator_alloc(&self.sized, 40);
    lh_test_check_eq(test, self.heap.allocs, 1);
    lh_test_check_eq(test, self.heap.last_alloc_size, 40u + LH_MEMORY_SIZED_ALLOCATOR_HEADER_SIZE);
    lh_test_check_eq(test, (lh_byte_t *)p,
                     (lh_byte_t *)self.heap.last_alloc_block +
                         LH_MEMORY_SIZED_ALLOCATOR_HEADER_SIZE);

    lh_memory_sized_allocator_dealloc(&self.sized, p);
    lh_test_check_eq(test, self.heap.deallocs, 1);
    lh_test_check_eq(test, self.heap.last_dealloc_block,
                     self.heap.last_alloc_block); // the callback gets back its own block
}

lh_void
sized_allocator_keeps_the_callbacks_alignment(lh_test_t *test)
{
    sized_allocator_t self;

    sized_allocator_init(&self);
    // The header is a multiple of 16, so data is as aligned as the callback's block.
    const lh_usize_t ns[] = {1u, 7u, 16u, 33u};

    for (lh_usize_t i_n = 0; i_n < sizeof(ns) / sizeof(ns[0]); ++i_n)
    {
        const lh_usize_t n = ns[i_n];

        lh_ptr p = lh_memory_sized_allocator_alloc(&self.sized, n);
        const uintptr_t block = (uintptr_t)self.heap.last_alloc_block;
        const uintptr_t data = (uintptr_t)p;
        lh_test_at(test, n);
        lh_test_check_eq(test, data % 16u, block % 16u);
        lh_memory_sized_allocator_dealloc(&self.sized, p);
    }
}

lh_void
sized_allocator_zero_size_block_is_valid(lh_test_t *test)
{
    sized_allocator_t self;

    sized_allocator_init(&self);
    lh_ptr p = lh_memory_sized_allocator_alloc(&self.sized, 0);
    lh_test_require_ne(test, p, lh_null);
    lh_test_check_eq(test, lh_memory_sized_allocator_get_size(p), 0u);
    lh_memory_sized_allocator_dealloc(&self.sized, p);
    lh_test_check_eq(test, self.heap.deallocs, 1);
}

lh_void
sized_allocator_dealloc_null_is_a_no_op(lh_test_t *test)
{
    sized_allocator_t self;

    sized_allocator_init(&self);
    lh_memory_sized_allocator_dealloc(&self.sized, lh_null);
    lh_test_check_eq(test, self.heap.deallocs, 0);
}

lh_void
sized_allocator_realloc_needs_no_old_size_and_keeps_the_data(lh_test_t *test)
{
    sized_allocator_t self;

    sized_allocator_init(&self);
    lh_ptr p = lh_memory_sized_allocator_alloc(&self.sized, 4);
    memcpy(p, "abcd", 4);

    p = lh_memory_sized_allocator_realloc(&self.sized, p, 64);
    lh_test_require_ne(test, p, lh_null);
    lh_test_check_eq(test, lh_memory_sized_allocator_get_size(p), 64u);
    lh_test_check_eq(test, memcmp(p, "abcd", 4), 0);

    p = lh_memory_sized_allocator_realloc(&self.sized, p, 2);
    lh_test_check_eq(test, lh_memory_sized_allocator_get_size(p), 2u);
    lh_test_check_eq(test, memcmp(p, "ab", 2), 0);

    lh_memory_sized_allocator_dealloc(&self.sized, p);
    lh_test_check_eq(test, self.heap.allocs,
                     self.heap.deallocs); // every block the callbacks handed out came back
}

lh_void
sized_allocator_realloc_null_allocates_and_zero_frees(lh_test_t *test)
{
    sized_allocator_t self;

    sized_allocator_init(&self);
    lh_ptr p = lh_memory_sized_allocator_realloc(&self.sized, lh_null, 8);
    lh_test_require_ne(test, p, lh_null);
    lh_test_check_eq(test, lh_memory_sized_allocator_get_size(p), 8u);

    lh_test_check_eq(test, lh_memory_sized_allocator_realloc(&self.sized, p, 0), lh_null);
    lh_test_check_eq(test, self.heap.allocs, self.heap.deallocs);
}

lh_void
sized_allocator_overflowing_size_fails(lh_test_t *test)
{
    sized_allocator_t self;

    sized_allocator_init(&self);
    lh_test_check_death_of_assert(test,
                                  lh_memory_sized_allocator_alloc(&self.sized, LH_USIZE_T_MAX));
}

lh_void
sized_allocator_death_null_arguments(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_memory_sized_allocator_alloc(lh_null, 8));
    lh_test_check_death_of_assert(test, lh_memory_sized_allocator_get_size(lh_null));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(memory_sized_allocator_bricks, map_data_and_block_both_ways),
    lh_test_entry_of(sized_allocator, remembers_the_size),
    lh_test_entry_of(sized_allocator, asks_callbacks_for_size_plus_header_and_returns_data_past_it),
    lh_test_entry_of(sized_allocator, keeps_the_callbacks_alignment),
    lh_test_entry_of(sized_allocator, zero_size_block_is_valid),
    lh_test_entry_of(sized_allocator, dealloc_null_is_a_no_op),
    lh_test_entry_of(sized_allocator, realloc_needs_no_old_size_and_keeps_the_data),
    lh_test_entry_of(sized_allocator, realloc_null_allocates_and_zero_frees),
    lh_test_entry_of(sized_allocator, overflowing_size_fails),
    lh_test_entry_of(sized_allocator_death, null_arguments),
};

const lh_test_list_t lh_core_memory_sized_allocator_tests = lh_test_list_initializer(entries);
