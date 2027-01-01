#include <lh/core/draw/backend.h>
#include <lh/core/draw/canvas.h>
#include <lh/core/draw/machine.h>
#include <lh/core/draw/mask.h>
#include <lh/core/draw/target.h>
#include <lh/core/draw/target/backend.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_math_rect_t
blit_mask_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t width,
               lh_math_scalar_t height)
{
    lh_math_rect_t value;
    lh_math_rect_init(&value, x, y, width, height);
    return value;
}

lh_bool_t
blit_mask_rects_equal(lh_math_rect_t a, lh_math_rect_t b)
{
    return lh_math_rect_eq(&a, &b);
}

struct recorded_blit_mask
{
    const lh_draw_mask_t *mask;
    lh_math_rect_t src;
    lh_math_rect_t dst;
    lh_u32_t color;
};

typedef struct recorded_blit_mask recorded_blit_mask_t;

struct mask_spy
{
    struct recorded_blit_mask calls[8];
    lh_usize_t count;
};

typedef struct mask_spy mask_spy_t;

lh_void
spy_fill_rect(lh_ptr context, const lh_math_rect_t *r, lh_u32_t color)
{
    (lh_void) context;
    (lh_void) r;
    (lh_void) color;
}

lh_void
spy_blit_mask(lh_ptr context, const lh_draw_mask_t *mask, const lh_math_rect_t *src,
              const lh_math_rect_t *dst, lh_u32_t color)
{
    struct mask_spy *spy = (struct mask_spy *)context;
    struct recorded_blit_mask *call = &spy->calls[spy->count++];

    call->mask = mask;
    call->src = *src;
    call->dst = *dst;
    call->color = color;
}

lh_void
draw_blit_mask_mask_keeps_its_members(lh_test_t *test)
{
    const lh_byte_t pixels[] = {0U, 128U, 255U, 64U};
    lh_draw_mask_t mask;
    lh_draw_mask_init(&mask, pixels, 2U, 2U, 2U);
    lh_test_check_eq(test, lh_draw_mask_get_pixels(&mask), pixels);
    lh_test_check_eq(test, lh_draw_mask_get_width(&mask), 2U);
    lh_test_check_eq(test, lh_draw_mask_get_height(&mask), 2U);
    lh_test_check_eq(test, lh_draw_mask_get_stride(&mask), 2U);
}

lh_void
draw_blit_mask_command_packs_and_unpacks_little_endian(lh_test_t *test)
{
    const lh_math_rect_t area = blit_mask_rect(0x0102, 0x0304, 5, 6);
    lh_draw_command_t packed_cmd;
    lh_draw_command_init_blit_mask(&packed_cmd, &area, 0x11223344U, 0x0506U);
    lh_test_check_eq(test, lh_draw_command_get_packed_size(&packed_cmd), 15U);

    lh_byte_t wire[LH_DRAW_COMMAND_MAX_PACKED_SIZE] = {0};
    lh_draw_command_pack(&packed_cmd, wire);
    lh_test_check_eq(test, wire[0], (lh_byte_t)lh_draw_command_kind_blit_mask);
    lh_test_check_eq(test, wire[1], 0x02U);
    lh_test_check_eq(test, wire[2], 0x01U);
    lh_test_check_eq(test, wire[9], 0x44U);
    lh_test_check_eq(test, wire[12], 0x11U);
    lh_test_check_eq(test, wire[13], 0x06U);
    lh_test_check_eq(test, wire[14], 0x05U);

    lh_draw_command_t unpacked;
    lh_test_require(test, lh_draw_command_try_unpack(&unpacked, wire, sizeof(wire)));
    lh_test_check_eq(test, lh_draw_command_get_kind(&unpacked), lh_draw_command_kind_blit_mask);
    lh_test_check(test, blit_mask_rects_equal(*lh_draw_command_get_rect(&unpacked), area));
    lh_test_check_eq(test, lh_draw_command_get_color(&unpacked), 0x11223344U);
    lh_test_check_eq(test, lh_draw_command_get_image_index(&unpacked), 0x0506U);
}

lh_void
draw_blit_mask_canvas_records_one_blit_mask(lh_test_t *test)
{
    lh_array_t target;
    lh_draw_canvas_t canvas;
    lh_array_init(&target, 1U);
    lh_draw_canvas_init(&canvas, &target);
    const lh_math_rect_t area = blit_mask_rect(1, 2, 3, 4);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_blit_mask(&canvas, &area, 0xAABBCCDDU, 7U);
    lh_draw_canvas_end_chunk(&canvas);
    lh_test_check_eq(test, lh_array_get_size(&target), LH_DRAW_CHUNK_HEADER_PACKED_SIZE + 15U);
    lh_array_deinit(&target);
}

lh_void
draw_blit_mask_machine_clips_source_and_refuses_out_of_range_index(lh_test_t *test)
{
    lh_array_t list;
    lh_draw_canvas_t canvas;
    lh_array_init(&list, 1U);
    lh_draw_canvas_init(&canvas, &list);

    const lh_math_rect_t area = blit_mask_rect(2, 3, 4, 4);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_blit_mask(&canvas, &area, 0xFF0000FFU, 0U);
    lh_draw_canvas_end_chunk(&canvas);

    const lh_byte_t raw[16] = {0};
    lh_draw_mask_t mask;
    lh_draw_mask_init(&mask, raw, 4U, 4U, 4U);

    struct mask_spy spy;
    spy.count = 0U;
    lh_draw_backend_t backend;
    lh_draw_backend_init(&backend);
    lh_draw_backend_set_fill_rect(&backend, spy_fill_rect);
    lh_draw_backend_set_blit_mask(&backend, spy_blit_mask);

    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &spy);

    const lh_math_rect_t damage = blit_mask_rect(4, 4, 2, 3);
    lh_test_require(test, lh_draw_machine_try_play_with_masks(
                              &machine, (const lh_byte_t *)lh_array_get_data(&list),
                              lh_array_get_size(&list), &damage, &mask, 1U));
    lh_test_require_eq(test, spy.count, 1U);
    lh_test_check_eq(test, spy.calls[0].mask, &mask);
    lh_test_check(test, blit_mask_rects_equal(spy.calls[0].src, blit_mask_rect(2, 1, 2, 3)));
    lh_test_check(test, blit_mask_rects_equal(spy.calls[0].dst, blit_mask_rect(4, 4, 2, 3)));
    lh_test_check_eq(test, spy.calls[0].color, 0xFF0000FFU);

    lh_test_check(test, !lh_draw_machine_try_play_with_masks(
                            &machine, (const lh_byte_t *)lh_array_get_data(&list),
                            lh_array_get_size(&list), &damage, lh_null, 0U));

    lh_array_deinit(&list);
}

lh_void
draw_blit_mask_null_slot_plays_and_skips_mask(lh_test_t *test)
{
    lh_array_t list;
    lh_draw_canvas_t canvas;
    lh_array_init(&list, 1U);
    lh_draw_canvas_init(&canvas, &list);

    const lh_math_rect_t area = blit_mask_rect(0, 0, 2, 2);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_blit_mask(&canvas, &area, 0xFFFFFFFFU, 0U);
    lh_draw_canvas_end_chunk(&canvas);

    const lh_byte_t raw[4] = {255U, 255U, 255U, 255U};
    lh_draw_mask_t mask;
    lh_draw_mask_init(&mask, raw, 2U, 2U, 2U);

    lh_draw_backend_t backend;
    lh_draw_backend_init(&backend);
    lh_draw_backend_set_fill_rect(&backend, spy_fill_rect);

    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, lh_null);

    const lh_math_rect_t damage = blit_mask_rect(0, 0, 2, 2);
    lh_test_check(test, lh_draw_machine_try_play_with_masks(
                            &machine, (const lh_byte_t *)lh_array_get_data(&list),
                            lh_array_get_size(&list), &damage, &mask, 1U));

    lh_array_deinit(&list);
}

lh_u32_t
blit_mask_pixel_at(lh_byte_t *pixels, lh_u32_t x, lh_u32_t y)
{
    return lh_draw_color_unpack(pixels + (y * 4U + x) * LH_DRAW_COLOR_PACKED_SIZE);
}

lh_void
draw_blit_mask_target_composites_coverage_and_clips(lh_test_t *test)
{
    lh_byte_t pixels[4U * 4U * LH_DRAW_COLOR_PACKED_SIZE] = {0};
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels, 4U, 4U, 4U * LH_DRAW_COLOR_PACKED_SIZE);
    const lh_math_rect_t damage = blit_mask_rect(0, 0, 4, 4);
    lh_draw_target_fill_rect(&target, &damage, 0x000000FFU);

    const lh_byte_t mask_bytes[4] = {0U, 255U, 128U, 255U};
    lh_draw_mask_t mask;
    lh_draw_mask_init(&mask, mask_bytes, 2U, 2U, 2U);

    lh_array_t list;
    lh_draw_canvas_t canvas;
    lh_array_init(&list, 1U);
    lh_draw_canvas_init(&canvas, &list);

    const lh_math_rect_t area = blit_mask_rect(1, 1, 2, 2);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_blit_mask(&canvas, &area, 0xFF0000FFU, 0U);
    lh_draw_canvas_end_chunk(&canvas);

    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);

    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);

    lh_test_require(test, lh_draw_machine_try_play_with_masks(
                              &machine, (const lh_byte_t *)lh_array_get_data(&list),
                              lh_array_get_size(&list), &damage, &mask, 1U));

    /* (1,1) has coverage 0 -> untouched black. */
    lh_test_check_eq(test, blit_mask_pixel_at(pixels, 1U, 1U), 0x000000FFU);
    /* (2,1) has coverage 255 -> opaque red. */
    lh_test_check_eq(test, blit_mask_pixel_at(pixels, 2U, 1U), 0xFF0000FFU);
    /* (1,2) has coverage 128 over black -> blended red. */
    lh_test_check_eq(test, blit_mask_pixel_at(pixels, 1U, 2U),
                     lh_draw_color_blend_over(0x000000FFU, 0xFF000080U));
    /* (2,2) has coverage 255 -> opaque red. */
    lh_test_check_eq(test, blit_mask_pixel_at(pixels, 2U, 2U), 0xFF0000FFU);

    lh_array_deinit(&list);
}

lh_void
draw_blit_mask_coverage_and_tint_alpha_preserve_straight_rgb(lh_test_t *test)
{
    const lh_byte_t coverage[] = {128U};
    lh_draw_mask_t mask;
    lh_draw_mask_init(&mask, coverage, 1U, 1U, 1U);
    lh_byte_t pixels[4] = {0U, 0U, 0U, 0U};
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels, 1U, 1U, 4U);
    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    const lh_math_rect_t one = blit_mask_rect(0, 0, 1, 1);
    lh_draw_backend_blit_mask(&backend, &target, &mask, &one, &one, 0x00FF0080U);
    lh_test_check_eq(test, lh_draw_target_get_color(&target, 0, 0), 0x00FF0040U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_blit_mask, mask_keeps_its_members),
    lh_test_entry_of(draw_blit_mask, command_packs_and_unpacks_little_endian),
    lh_test_entry_of(draw_blit_mask, canvas_records_one_blit_mask),
    lh_test_entry_of(draw_blit_mask, machine_clips_source_and_refuses_out_of_range_index),
    lh_test_entry_of(draw_blit_mask, null_slot_plays_and_skips_mask),
    lh_test_entry_of(draw_blit_mask, target_composites_coverage_and_clips),
    lh_test_entry_of(draw_blit_mask, coverage_and_tint_alpha_preserve_straight_rgb),
};

const lh_test_list_t lh_core_draw_blit_mask_tests = lh_test_list_initializer(entries);
