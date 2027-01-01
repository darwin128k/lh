/**
 * @file arena.c
 * @brief The arena under a display list.
 */

#include <lh/core/array.h>
#include <lh/core/draw/canvas.h>
#include <lh/core/memory/arena.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
memory_arena_backs_draw_canvas_without_os_malloc(lh_test_t *test)
{
    _Alignas(8) lh_byte_t buffer[512];
    lh_memory_arena_t arena;
    lh_memory_arena_init(&arena, buffer, sizeof(buffer));

    lh_memory_allocator_t alloc;
    lh_memory_arena_init_allocator(&arena, &alloc);

    lh_array_t list;
    lh_array_init_by(&list, 1U, &alloc);

    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &list);

    lh_math_rect_t rect;
    lh_math_rect_init(&rect, 0, 0, 20, 20);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    for (int i = 0; i < 10; ++i)
    {
        lh_draw_canvas_fill_rect(&canvas, &rect, 0xFF0000FFU);
    }
    lh_draw_canvas_end_chunk(&canvas);

    lh_test_check_gt(test, lh_array_get_size(&list), 0U);
    lh_test_check_le(test, lh_memory_arena_get_offset(&arena), sizeof(buffer));

    lh_array_deinit(&list);
    lh_test_check_eq(test, lh_memory_arena_get_offset(&arena), 0U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(memory_arena, backs_draw_canvas_without_os_malloc),
};

const lh_test_list_t lh_core_memory_arena_tests = lh_test_list_initializer(entries);
