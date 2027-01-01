#include <lh/test/cpp.h>

#include <lh/core/array.h>
#include <lh/core/memory/allocator/initializer.h>
#include <lh/core/memory/heap.h>
#include <lh/core/memory/heap/node.h>
#include <lh/core/memory/sized/allocator.h>
#include <lh/core/runtime/allocator.h>
#include <lh/core/size/limits.h>
#include <lh/expect/death.h>

#include <cstdint>
#include <cstring>
#include <vector>

namespace
{

class MemoryHeapTest : public lh::test::test_case
{
  protected:
    static constexpr lh_usize_t kBufferSize = 8192U;

    void
    set_up() override
    {
        lh_memory_heap_init(&heap, buffer, sizeof(buffer));
    }

    alignas(LH_MEMORY_HEAP_BLOCK_ALIGN) lh_byte_t buffer[kBufferSize]{};
    lh_memory_heap_t heap{};
};

TEST(memory_heap_block, align_request_rounds_up_and_guards_overflow)
{
    lh_usize_t out = 0U;

    ASSERT_TRUE(lh_memory_heap_block_try_align_request(0U, &out));
    EXPECT_EQ(out, LH_MEMORY_HEAP_BLOCK_MIN_SIZE);

    ASSERT_TRUE(lh_memory_heap_block_try_align_request(1U, &out));
    EXPECT_EQ(out, LH_MEMORY_HEAP_BLOCK_MIN_SIZE);

    ASSERT_TRUE(
        lh_memory_heap_block_try_align_request(LH_MEMORY_HEAP_BLOCK_MIN_PAYLOAD_SIZE + 1U, &out));
    EXPECT_EQ(out, LH_MEMORY_HEAP_BLOCK_MIN_SIZE + LH_MEMORY_HEAP_BLOCK_ALIGN);

    EXPECT_FALSE(lh_memory_heap_block_try_align_request(LH_USIZE_T_MAX, &out));
}

TEST(memory_heap_init, rejects_null_zero_and_undersized_buffers)
{
    alignas(LH_MEMORY_HEAP_BLOCK_ALIGN) lh_byte_t tiny[LH_MEMORY_HEAP_MIN_BUFFER_SIZE - 1U]{};
    alignas(LH_MEMORY_HEAP_BLOCK_ALIGN) lh_byte_t exact[LH_MEMORY_HEAP_MIN_BUFFER_SIZE]{};
    alignas(LH_MEMORY_HEAP_BLOCK_ALIGN) lh_byte_t shifted[LH_MEMORY_HEAP_MIN_BUFFER_SIZE + 1U]{};
    lh_memory_heap_t heap{};

    EXPECT_FALSE(lh_memory_heap_try_init(&heap, lh_null, 256U));
    EXPECT_FALSE(lh_memory_heap_is_initialized(&heap));

    EXPECT_FALSE(lh_memory_heap_try_init(&heap, tiny, 0U));
    EXPECT_FALSE(lh_memory_heap_try_init(&heap, tiny, sizeof(tiny)));

    /* Unaligned start consumes up to (ALIGN - 1) bytes, leaving too little here. */
    EXPECT_FALSE(lh_memory_heap_try_init(&heap, shifted + 1U, LH_MEMORY_HEAP_MIN_BUFFER_SIZE));

    /* Exact aligned minimum holds one minimum block plus sentinel. */
    ASSERT_TRUE(lh_memory_heap_try_init(&heap, exact, sizeof(exact)));
    EXPECT_TRUE(lh_memory_heap_is_initialized(&heap));
    EXPECT_EQ(lh_memory_heap_get_total_size(&heap), LH_MEMORY_HEAP_BLOCK_MIN_SIZE);
    EXPECT_EQ(lh_memory_heap_get_free_size(&heap), LH_MEMORY_HEAP_BLOCK_MIN_SIZE);
    EXPECT_EQ(lh_memory_heap_get_used_size(&heap), 0U);

    lh_ptr p = lh_memory_heap_try_alloc(&heap, 1U);
    ASSERT_NE(p, nullptr);
    EXPECT_EQ(lh_memory_heap_get_free_size(&heap), 0U);
    EXPECT_EQ(lh_memory_heap_try_alloc(&heap, 1U), nullptr);

    lh_memory_heap_dealloc(&heap, p);
    EXPECT_EQ(lh_memory_heap_get_free_size(&heap), LH_MEMORY_HEAP_BLOCK_MIN_SIZE);

    lh_memory_heap_deinit(&heap);
    EXPECT_FALSE(lh_memory_heap_is_initialized(&heap));
    EXPECT_EQ(lh_memory_heap_get_total_size(&heap), 0U);
    EXPECT_EQ(lh_memory_heap_try_alloc(&heap, 8U), nullptr);
}

TEST(memory_heap_init, handles_unaligned_larger_buffer)
{
    alignas(LH_MEMORY_HEAP_BLOCK_ALIGN) lh_byte_t raw[1024]{};
    lh_memory_heap_t heap{};

    ASSERT_TRUE(lh_memory_heap_try_init(&heap, raw + 3U, sizeof(raw) - 3U));
    EXPECT_EQ(reinterpret_cast<std::uintptr_t>(lh_memory_heap_get_begin(&heap)) %
                  LH_MEMORY_HEAP_BLOCK_ALIGN,
              0U);

    lh_ptr p = lh_memory_heap_alloc(&heap, 64U);
    EXPECT_EQ(reinterpret_cast<std::uintptr_t>(p) % LH_MEMORY_HEAP_BLOCK_ALIGN, 0U);
    std::memset(p, 0xA5, 64U);
    lh_memory_heap_dealloc(&heap, p);
    EXPECT_EQ(lh_memory_heap_get_used_size(&heap), 0U);
}

TEST_F(MemoryHeapTest, alloc_alignment_zero_size_and_overflow)
{
    lh_ptr zero_blk = lh_memory_heap_try_alloc(&heap, 0U);
    ASSERT_NE(zero_blk, nullptr);
    EXPECT_EQ(reinterpret_cast<std::uintptr_t>(zero_blk) % LH_MEMORY_HEAP_BLOCK_ALIGN, 0U);
    EXPECT_TRUE(lh_memory_heap_contains(&heap, zero_blk));
    EXPECT_FALSE(lh_memory_heap_contains(&heap, buffer));
    EXPECT_FALSE(lh_memory_heap_contains(&heap, lh_null));

    lh_ptr a = lh_memory_heap_alloc(&heap, 17U);
    lh_ptr b = lh_memory_heap_alloc(&heap, 255U);
    EXPECT_EQ(reinterpret_cast<std::uintptr_t>(a) % LH_MEMORY_HEAP_BLOCK_ALIGN, 0U);
    EXPECT_EQ(reinterpret_cast<std::uintptr_t>(b) % LH_MEMORY_HEAP_BLOCK_ALIGN, 0U);
    EXPECT_EQ(lh_memory_heap_try_alloc(&heap, LH_USIZE_T_MAX), nullptr);
    EXPECT_EQ(lh_memory_heap_try_alloc(&heap, kBufferSize * 2U), nullptr);

    lh_memory_heap_dealloc(&heap, lh_null);
    lh_memory_heap_dealloc(&heap, zero_blk);
    lh_memory_heap_dealloc(&heap, a);
    lh_memory_heap_dealloc(&heap, b);
    EXPECT_EQ(lh_memory_heap_get_free_size(&heap), lh_memory_heap_get_total_size(&heap));
}

TEST_F(MemoryHeapTest, coalesces_left_right_and_both_neighbors)
{
    const lh_usize_t chunk = (kBufferSize / 8U);
    lh_ptr p1 = lh_memory_heap_alloc(&heap, chunk);
    lh_ptr p2 = lh_memory_heap_alloc(&heap, chunk);
    lh_ptr p3 = lh_memory_heap_alloc(&heap, chunk);
    /* Consume all remaining free space so no unrelated tail block satisfies chunk * 3U. */
    lh_ptr guard = lh_memory_heap_alloc(&heap, lh_memory_heap_get_free_size(&heap) -
                                                   LH_MEMORY_HEAP_BLOCK_HEADER_SIZE);
    ASSERT_NE(guard, nullptr);

    /* Freeing outer neighbors then middle must bridge p1 + p2 + p3 into one block. */
    lh_memory_heap_dealloc(&heap, p1);
    lh_memory_heap_dealloc(&heap, p3);
    EXPECT_EQ(lh_memory_heap_try_alloc(&heap, chunk * 3U), nullptr);

    lh_memory_heap_dealloc(&heap, p2);
    lh_ptr big = lh_memory_heap_try_alloc(&heap, chunk * 3U);
    ASSERT_NE(big, nullptr);
    EXPECT_EQ(big, p1);

    lh_memory_heap_dealloc(&heap, guard);
    lh_memory_heap_dealloc(&heap, big);
    EXPECT_EQ(lh_memory_heap_get_used_size(&heap), 0U);
}

TEST_F(MemoryHeapTest, exact_fit_fallback_succeeds_without_larger_buckets)
{
    lh_usize_t total = lh_memory_heap_get_total_size(&heap);
    lh_ptr p1 = lh_memory_heap_alloc(&heap, total - LH_MEMORY_HEAP_BLOCK_HEADER_SIZE);
    EXPECT_EQ(lh_memory_heap_get_free_size(&heap), 0U);
    lh_memory_heap_dealloc(&heap, p1);

    /* Partition into two blocks where only the exact size-class bucket holds a match. */
    lh_ptr left = lh_memory_heap_alloc(&heap, 128U);
    lh_ptr right = lh_memory_heap_alloc(&heap, lh_memory_heap_get_free_size(&heap) -
                                                   LH_MEMORY_HEAP_BLOCK_HEADER_SIZE);
    ASSERT_NE(right, nullptr);
    EXPECT_EQ(lh_memory_heap_get_free_size(&heap), 0U);

    lh_memory_heap_dealloc(&heap, left);
    lh_ptr exact = lh_memory_heap_try_alloc(&heap, 128U);
    EXPECT_EQ(exact, left);

    lh_memory_heap_dealloc(&heap, exact);
    lh_memory_heap_dealloc(&heap, right);
    EXPECT_EQ(lh_memory_heap_get_used_size(&heap), 0U);
}

TEST_F(MemoryHeapTest, realloc_in_place_shrink_grow_move_and_oom)
{
    EXPECT_EQ(lh_memory_heap_try_realloc(&heap, lh_null, 0U), nullptr);

    lh_ptr p = lh_memory_heap_try_realloc(&heap, lh_null, 64U);
    ASSERT_NE(p, nullptr);
    std::memset(p, 0x3C, 64U);

    lh_ptr blocker = lh_memory_heap_alloc(&heap, 64U);
    std::memset(blocker, 0x7E, 64U);

    /* Freeing blocker lets p grow in place by absorbing the adjacent free block. */
    lh_memory_heap_dealloc(&heap, blocker);
    lh_ptr grown_in_place = lh_memory_heap_try_realloc(&heap, p, 128U);
    EXPECT_EQ(grown_in_place, p);
    for (lh_usize_t i = 0U; i < 64U; ++i)
    {
        EXPECT_EQ(static_cast<lh_byte_t *>(grown_in_place)[i], 0x3C);
    }

    /* Shrink splits the tail cleanly. */
    lh_ptr shrunk = lh_memory_heap_try_realloc(&heap, grown_in_place, 32U);
    EXPECT_EQ(shrunk, grown_in_place);
    const lh_usize_t used_after_shrink = lh_memory_heap_get_used_size(&heap);
    EXPECT_LT(used_after_shrink, 128U);

    /* Block right neighbor so growing forces relocation. */
    lh_ptr wall = lh_memory_heap_alloc(&heap, 64U);
    ASSERT_NE(wall, nullptr);
    std::memset(shrunk, 0x5A, 32U);

    /* OOM keeps original block and contents untouched. */
    EXPECT_EQ(lh_memory_heap_try_realloc(&heap, shrunk, kBufferSize * 2U), nullptr);
    for (lh_usize_t i = 0U; i < 32U; ++i)
    {
        EXPECT_EQ(static_cast<lh_byte_t *>(shrunk)[i], 0x5A);
    }

    lh_ptr moved = lh_memory_heap_try_realloc(&heap, shrunk, 256U);
    ASSERT_NE(moved, nullptr);
    EXPECT_NE(moved, shrunk);
    for (lh_usize_t i = 0U; i < 32U; ++i)
    {
        EXPECT_EQ(static_cast<lh_byte_t *>(moved)[i], 0x5A);
    }

    EXPECT_EQ(lh_memory_heap_try_realloc(&heap, moved, 0U), nullptr);
    lh_memory_heap_dealloc(&heap, wall);
    EXPECT_EQ(lh_memory_heap_get_used_size(&heap), 0U);
}

TEST_F(MemoryHeapTest, shrinks_and_merges_tail_with_free_right_neighbor)
{
    lh_ptr a = lh_memory_heap_alloc(&heap, 512U);
    lh_ptr b = lh_memory_heap_alloc(&heap, 512U);
    lh_ptr c = lh_memory_heap_alloc(&heap, 64U);
    ASSERT_NE(c, nullptr);

    lh_memory_heap_dealloc(&heap, b);
    lh_ptr shrunk = lh_memory_heap_try_realloc(&heap, a, 32U);
    EXPECT_EQ(shrunk, a);

    /* The split tail of a and freed b must be coalesced into one contiguous free block. */
    lh_ptr big = lh_memory_heap_try_alloc(&heap, 900U);
    EXPECT_NE(big, nullptr);

    lh_memory_heap_dealloc(&heap, shrunk);
    lh_memory_heap_dealloc(&heap, big);
    lh_memory_heap_dealloc(&heap, c);
    EXPECT_EQ(lh_memory_heap_get_used_size(&heap), 0U);
}

TEST_F(MemoryHeapTest, integrates_with_allocator_array_and_sized_allocator)
{
    lh_memory_allocator_t alloc = lh_memory_allocator_empty_initializer();
    lh_memory_heap_init_allocator(&heap, &alloc);

    lh_array_t arr{};
    lh_array_init_by(&arr, sizeof(int), &alloc);
    for (int i = 0; i < 100; ++i)
    {
        lh_array_push_back(&arr, &i);
    }
    for (int i = 0; i < 100; ++i)
    {
        EXPECT_EQ(*static_cast<const int *>(lh_array_get_ptr(&arr, static_cast<lh_uindex_t>(i))),
                  i);
    }
    lh_array_deinit(&arr);
    EXPECT_EQ(lh_memory_heap_get_used_size(&heap), 0U);

    lh_ptr p = lh_memory_sized_allocator_alloc(&alloc, 48U);
    ASSERT_NE(p, nullptr);
    EXPECT_EQ(lh_memory_sized_allocator_get_size(p), 48U);
    p = lh_memory_sized_allocator_realloc(&alloc, p, 128U);
    ASSERT_NE(p, nullptr);
    EXPECT_EQ(lh_memory_sized_allocator_get_size(p), 128U);
    lh_memory_sized_allocator_dealloc(&alloc, p);
    EXPECT_EQ(lh_memory_heap_get_used_size(&heap), 0U);
}

TEST(memory_heap_large, handles_top_overflow_bucket_above_highest_fl_class)
{
    /* Exceed highest first-level class threshold (~1-2 MB) to exercise top overflow bucket scan. */
    const lh_usize_t large_size = 3U * 1024U * 1024U;
    std::vector<lh_byte_t> backing(large_size + LH_MEMORY_HEAP_BLOCK_ALIGN);
    lh_memory_heap_t heap{};
    lh_memory_heap_init(&heap, backing.data(), backing.size());

    lh_ptr a = lh_memory_heap_alloc(&heap, 1024U * 1024U);
    lh_ptr b = lh_memory_heap_alloc(&heap, 1536U * 1024U);
    lh_memory_heap_dealloc(&heap, a);
    lh_memory_heap_dealloc(&heap, b);

    lh_ptr big = lh_memory_heap_alloc(&heap, 2U * 1024U * 1024U);
    ASSERT_NE(big, nullptr);
    lh_memory_heap_dealloc(&heap, big);
    EXPECT_EQ(lh_memory_heap_get_used_size(&heap), 0U);
}

#if LH_TEST_EXPECT_DEATH_ENABLED

TEST_F(MemoryHeapTest, checked_forms_abort_on_invalid_input_or_oom)
{
    lh_memory_heap_t bad{};
    LH_EXPECT_DEATH(lh_memory_heap_init(&bad, lh_null, 64U));
    LH_EXPECT_DEATH(lh_memory_heap_alloc(&heap, kBufferSize * 4U));

    lh_ptr p = lh_memory_heap_alloc(&heap, 32U);
    LH_EXPECT_DEATH(lh_memory_heap_realloc(&heap, p, kBufferSize * 4U));
    lh_memory_heap_dealloc(&heap, p);
}

#endif /* LH_TEST_EXPECT_DEATH_ENABLED */

} // namespace
