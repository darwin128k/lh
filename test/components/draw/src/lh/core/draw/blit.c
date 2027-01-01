#include <string.h>

#include <lh/core/draw/backend.h>
#include <lh/core/draw/canvas.h>
#include <lh/core/draw/image.h>
#include <lh/core/draw/machine.h>
#include <lh/core/draw/target.h>
#include <lh/core/draw/target/backend.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_math_rect_t
blit_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t width, lh_math_scalar_t height)
{
    lh_math_rect_t value;
    lh_math_rect_init(&value, x, y, width, height);
    return value;
}

lh_bool_t
blit_rects_equal(lh_math_rect_t a, lh_math_rect_t b)
{
    return lh_math_rect_eq(&a, &b);
}

lh_void
draw_blit_image_keeps_its_members(lh_test_t *test)
{
    const lh_byte_t pixels[] = {1U, 2U, 3U, 4U};
    lh_draw_image_t image;
    lh_draw_image_init(&image, pixels, 1U, 1U, 4U);
    lh_test_check(test, lh_draw_image_get_pixels(&image) == pixels);
    lh_test_check_eq(test, lh_draw_image_get_width(&image), 1U);
    lh_test_check_eq(test, lh_draw_image_get_height(&image), 1U);
    lh_test_check_eq(test, lh_draw_image_get_stride(&image), 4U);
}

lh_void
draw_blit_canvas_records_one_blit(lh_test_t *test)
{
    lh_array_t target;
    lh_draw_canvas_t canvas;
    lh_array_init(&target, 1U);
    lh_draw_canvas_init(&canvas, &target);
    const lh_math_rect_t area = blit_rect(0, 0, 3, 4);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_blit(&canvas, &area, 7U);
    lh_draw_canvas_end_chunk(&canvas);
    lh_test_check_eq(test, lh_array_get_size(&target), LH_DRAW_CHUNK_HEADER_PACKED_SIZE + 11U);
    lh_array_deinit(&target);
}

lh_void
draw_blit_command_rect_starts_little_endian(lh_test_t *test)
{
    const lh_math_rect_t area = blit_rect(0x0102, 0, 1, 1);
    lh_draw_command_t command;
    lh_draw_command_init_blit(&command, &area, 0x1234U);
    lh_test_block_t stored = lh_test_block_from_byte(0u, lh_draw_command_get_packed_size(&command));
    lh_draw_command_pack(&command, stored.data);
    lh_test_require_ge(test, stored.size, 3U);
    lh_test_check_eq(test, stored.data[1], 0x02U);
    lh_test_check_eq(test, stored.data[2], 0x01U);
}

struct blit_record
{
    int calls;
    lh_math_rect_t src;
    lh_math_rect_t dst;
};

typedef struct blit_record blit_record_t;

lh_void
record_blit(lh_ptr context, const lh_draw_image_t *image, const lh_math_rect_t *src,
            const lh_math_rect_t *dst)
{
    (lh_void) image;
    blit_record_t *record = (blit_record_t *)context;
    ++record->calls;
    record->src = *src;
    record->dst = *dst;
}

lh_void
ignore_fill(lh_ptr context, const lh_math_rect_t *blit_rect, lh_u32_t color)
{
    (lh_void) context;
    (lh_void) blit_rect;
    (lh_void) color;
}

/* A list with one blit of `where` from image 0, in a chunk of its own. */
lh_test_block_t
one_blit(const lh_math_rect_t where, lh_u16_t index)
{
    lh_array_t list;
    lh_array_init(&list, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &list);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_blit(&canvas, &where, index);
    lh_draw_canvas_end_chunk(&canvas);
    const lh_byte_t *begin = (const lh_byte_t *)lh_array_get_begin(&list);
    lh_test_block_t out = lh_test_block_from(begin, lh_array_get_size(&list));
    lh_array_deinit(&list);
    return out;
}

lh_draw_backend_t
recording_backend(blit_record_t *record)
{
    lh_draw_backend_t backend;
    lh_draw_backend_init(&backend);
    lh_draw_backend_set_fill_rect(&backend, ignore_fill);
    lh_draw_backend_set_blit(&backend, record_blit);
    (lh_void) record;
    return backend;
}

static const lh_byte_t image_pixels[4 * 2 * 4] = {0};

lh_void
draw_blit_target_composites_and_clips_rgba_images(lh_test_t *test)
{
    const lh_byte_t image_pixels[] = {0xFFU, 0x00U, 0x00U, 0xFFU, 0x00U, 0x00U, 0x00U, 0x00U,
                                      0x00U, 0x00U, 0xFFU, 0x80U, 0x00U, 0xFFU, 0x00U, 0xFFU};
    lh_draw_image_t image;
    lh_draw_image_init(&image, image_pixels, 2U, 2U, 8U);
    lh_byte_t pixels[100U];

    memset(pixels, 0xFFU, sizeof(pixels));
    for (lh_math_scalar_t y = 0; y < 4; ++y)
    {
        for (lh_math_scalar_t x = 0; x < 4; ++x)
        {
            lh_draw_color_pack(0x000000FFU, pixels + (y * 4 + x) * 4);
        }
    }
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels, 4, 4, 16U);
    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    const lh_math_rect_t whole = blit_rect(0, 0, 2, 2);
    const lh_math_rect_t placed = blit_rect(1, 1, 2, 2);
    lh_draw_backend_blit(&backend, &target, &image, &whole, &placed);
    lh_test_check_eq(test, lh_draw_target_get_color(&target, 1, 1), 0xFF0000FFU);
    lh_test_check_eq(test, lh_draw_target_get_color(&target, 2, 1), 0x000000FFU);
    lh_test_check_eq(test, lh_draw_target_get_color(&target, 1, 2),
                     lh_draw_color_blend_over(0x000000FFU, 0x0000FF80U));
    lh_test_check_eq(test, lh_draw_target_get_color(&target, 2, 2), 0x00FF00FFU);

    const lh_math_rect_t damage_src = blit_rect(1, 0, 1, 2);
    const lh_math_rect_t damage_dst = blit_rect(2, 1, 1, 2);
    lh_draw_backend_blit(&backend, &target, &image, &damage_src, &damage_dst);
    lh_test_check_eq(test, lh_draw_target_get_color(&target, 2, 1), 0x000000FFU);
    lh_test_check_eq(test, lh_draw_target_get_color(&target, 2, 2), 0x00FF00FFU);

    memset(pixels, 0xA5U, sizeof(pixels));
    lh_draw_target_init(&target, pixels + 4U + 4U * 4U, 4, 4, 16U);
    const lh_math_rect_t clipped_src = blit_rect(0, 0, 2, 2);
    const lh_math_rect_t clipped_dst = blit_rect(-1, -1, 2, 2);
    lh_draw_backend_blit(&backend, &target, &image, &clipped_src, &clipped_dst);
    /* Only the last pixel of the image lands on the target; nothing around it changes. */
    lh_test_check_eq(test, lh_draw_target_get_color(&target, 0, 0), 0x00FF00FFU);
    lh_test_check_eq(test, lh_draw_target_get_color(&target, 1, 0), 0xA5A5A5A5U);
    lh_test_check_eq(test, lh_draw_target_get_color(&target, 0, 1), 0xA5A5A5A5U);
    lh_test_check_eq(test, lh_draw_target_get_color(&target, 1, 1), 0xA5A5A5A5U);
    for (lh_usize_t i = 0U; i < 20U; ++i)
    {
        lh_test_check_eq(test, pixels[i], 0xA5U);
    }
}

lh_void
draw_blit_machine_calls_the_blit_slot_with_the_placed_rect(lh_test_t *test)
{
    const lh_math_rect_t where = blit_rect(2, 3, 4, 2);
    const lh_test_block_t list = one_blit(where, 0U);
    lh_draw_image_t image;
    lh_draw_image_init(&image, image_pixels, 4, 2, 4 * 4);
    blit_record_t record = {0, blit_rect(0, 0, 0, 0), blit_rect(0, 0, 0, 0)};
    lh_draw_backend_t backend = recording_backend(&record);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &record);

    const lh_math_rect_t screen = blit_rect(0, 0, 32, 32);
    lh_test_require(test, lh_draw_machine_try_play_with_images(&machine, list.data, list.size,
                                                               &screen, &image, 1U));
    lh_test_check_eq(test, record.calls, 1);
    lh_test_check(test, blit_rects_equal(record.dst, where));
    lh_test_check(test, blit_rects_equal(record.src, blit_rect(0, 0, 4, 2)));
}

lh_void
draw_blit_machine_refuses_a_blit_without_its_image(lh_test_t *test)
{
    const lh_test_block_t list = one_blit(blit_rect(2, 3, 4, 2), 0U);
    blit_record_t record = {0, blit_rect(0, 0, 0, 0), blit_rect(0, 0, 0, 0)};
    lh_draw_backend_t backend = recording_backend(&record);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &record);

    const lh_math_rect_t screen = blit_rect(0, 0, 32, 32);
    lh_test_check(test, !lh_draw_machine_try_play(&machine, list.data, list.size, &screen));
    lh_test_check_eq(test, record.calls, 0);
}

lh_void
draw_blit_a_null_blit_slot_plays_and_does_nothing(lh_test_t *test)
{
    const lh_test_block_t list = one_blit(blit_rect(2, 3, 4, 2), 0U);
    lh_draw_image_t image;
    lh_draw_image_init(&image, image_pixels, 4, 2, 4 * 4);
    lh_draw_backend_t backend;
    lh_draw_backend_init(&backend);
    lh_draw_backend_set_fill_rect(&backend, ignore_fill);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, lh_null);

    const lh_math_rect_t screen = blit_rect(0, 0, 32, 32);
    lh_test_check(test, lh_draw_machine_try_play_with_images(&machine, list.data, list.size,
                                                             &screen, &image, 1U));
}

lh_void
draw_blit_damage_cuts_the_destination_and_the_matching_source(lh_test_t *test)
{
    const lh_math_rect_t where = blit_rect(2, 3, 4, 2);
    const lh_test_block_t list = one_blit(where, 0U);
    lh_draw_image_t image;
    lh_draw_image_init(&image, image_pixels, 4, 2, 4 * 4);
    blit_record_t record = {0, blit_rect(0, 0, 0, 0), blit_rect(0, 0, 0, 0)};
    lh_draw_backend_t backend = recording_backend(&record);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &record);

    /* Right half of the destination: x 4..5 of the blit (its last two columns). */
    const lh_math_rect_t damage = blit_rect(4, 0, 32, 32);
    lh_test_require(test, lh_draw_machine_try_play_with_images(&machine, list.data, list.size,
                                                               &damage, &image, 1U));
    lh_test_check_eq(test, record.calls, 1);
    lh_test_check(test, blit_rects_equal(record.dst, blit_rect(4, 3, 2, 2)));
    lh_test_check(test, blit_rects_equal(record.src, blit_rect(2, 0, 2, 2)));
}

lh_void
draw_blit_a_translate_moves_the_destination(lh_test_t *test)
{
    lh_array_t list;
    lh_array_init(&list, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &list);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_translate(&canvas, 10, 5);
    lh_draw_canvas_end_chunk(&canvas);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    const lh_math_rect_t where = blit_rect(2, 3, 4, 2);
    lh_draw_canvas_blit(&canvas, &where, 0U);
    lh_draw_canvas_end_chunk(&canvas);
    const lh_byte_t *begin = (const lh_byte_t *)lh_array_get_begin(&list);
    const lh_test_block_t played = lh_test_block_from(begin, lh_array_get_size(&list));
    lh_array_deinit(&list);

    lh_draw_image_t image;
    lh_draw_image_init(&image, image_pixels, 4, 2, 4 * 4);
    blit_record_t record = {0, blit_rect(0, 0, 0, 0), blit_rect(0, 0, 0, 0)};
    lh_draw_backend_t backend = recording_backend(&record);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &record);

    const lh_math_rect_t screen = blit_rect(0, 0, 32, 32);
    lh_test_require(test, lh_draw_machine_try_play_with_images(&machine, played.data, played.size,
                                                               &screen, &image, 1U));
    lh_test_check_eq(test, record.calls, 1);
    lh_test_check(test, blit_rects_equal(record.dst, blit_rect(12, 8, 4, 2)));
}

lh_void
draw_blit_straight_alpha_image_over_transparent_target(lh_test_t *test)
{
    const lh_byte_t source[] = {255U, 0U, 0U, 128U};
    lh_draw_image_t image;
    lh_draw_image_init(&image, source, 1U, 1U, 4U);
    lh_byte_t pixels[4] = {0U, 0U, 255U, 0U};
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels, 1U, 1U, 4U);
    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    const lh_math_rect_t one = blit_rect(0, 0, 1, 1);
    lh_draw_backend_blit(&backend, &target, &image, &one, &one);
    lh_test_check_eq(test, lh_draw_target_get_color(&target, 0, 0), 0xFF000080U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_blit, image_keeps_its_members),
    lh_test_entry_of(draw_blit, canvas_records_one_blit),
    lh_test_entry_of(draw_blit, command_rect_starts_little_endian),
    lh_test_entry_of(draw_blit, target_composites_and_clips_rgba_images),
    lh_test_entry_of(draw_blit, machine_calls_the_blit_slot_with_the_placed_rect),
    lh_test_entry_of(draw_blit, machine_refuses_a_blit_without_its_image),
    lh_test_entry_of(draw_blit, a_null_blit_slot_plays_and_does_nothing),
    lh_test_entry_of(draw_blit, damage_cuts_the_destination_and_the_matching_source),
    lh_test_entry_of(draw_blit, a_translate_moves_the_destination),
    lh_test_entry_of(draw_blit, straight_alpha_image_over_transparent_target),
};

const lh_test_list_t lh_core_draw_blit_tests = lh_test_list_initializer(entries);
