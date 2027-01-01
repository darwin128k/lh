#include <lh/core/draw/backend.h>
#include <lh/core/draw/canvas.h>
#include <lh/core/draw/machine.h>
#include <lh/core/draw/target.h>
#include <lh/core/draw/target/backend.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_math_rect_t
fill_round_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, x, y, w, h);
    return r;
}

lh_void
draw_fill_round_packs_and_unpacks_little_endian(lh_test_t *test)
{
    const lh_math_rect_t area = fill_round_rect(1, 2, 20, 10);
    lh_draw_command_t cmd;
    lh_draw_command_init_fill_round(&cmd, &area, 4U, 0x11223344U);
    lh_test_check_eq(test, lh_draw_command_get_packed_size(&cmd), 15U);

    lh_byte_t wire[LH_DRAW_COMMAND_MAX_PACKED_SIZE] = {0};
    lh_draw_command_pack(&cmd, wire);
    lh_test_check_eq(test, wire[0], (lh_byte_t)lh_draw_command_kind_fill_round);
    lh_test_check_eq(test, wire[13], 4U);
    lh_test_check_eq(test, wire[14], 0U);

    lh_draw_command_t unpacked;
    lh_test_require(test, lh_draw_command_try_unpack(&unpacked, wire, sizeof(wire)));
    lh_test_check_eq(test, lh_draw_command_get_kind(&unpacked), lh_draw_command_kind_fill_round);
    lh_test_check_eq(test, lh_draw_command_get_radius(&unpacked), 4U);
    lh_test_check_eq(test, lh_draw_command_get_color(&unpacked), 0x11223344U);
}

lh_u32_t
fill_round_pixel_at(lh_byte_t *pixels, lh_u32_t x, lh_u32_t y)
{
    return lh_draw_color_unpack(pixels + (y * 12U + x) * LH_DRAW_COLOR_PACKED_SIZE);
}

lh_void
draw_fill_round_target_cuts_corners_and_keeps_interior_and_damage_clip(lh_test_t *test)
{
    lh_byte_t pixels[12U * 12U * LH_DRAW_COLOR_PACKED_SIZE] = {0};
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels, 12U, 12U, 12U * LH_DRAW_COLOR_PACKED_SIZE);
    const lh_math_rect_t full = fill_round_rect(0, 0, 12, 12);
    lh_draw_target_fill_rect(&target, &full, 0x000000FFU);

    lh_array_t list;
    lh_draw_canvas_t canvas;
    lh_array_init(&list, 1U);
    lh_draw_canvas_init(&canvas, &list);

    const lh_math_rect_t box = fill_round_rect(1, 1, 10, 10);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_fill_round(&canvas, &box, 4U, 0xFF0000FFU);
    lh_draw_canvas_end_chunk(&canvas);

    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);

    lh_test_require(test,
                    lh_draw_machine_try_play(&machine, (const lh_byte_t *)lh_array_get_data(&list),
                                             lh_array_get_size(&list), &full));

    /* Outer corners of box (1,1), (10,1), (1,10), (10,10) stay black. */
    lh_test_check_eq(test, fill_round_pixel_at(pixels, 1U, 1U), 0x000000FFU);
    lh_test_check_eq(test, fill_round_pixel_at(pixels, 10U, 1U), 0x000000FFU);
    lh_test_check_eq(test, fill_round_pixel_at(pixels, 1U, 10U), 0x000000FFU);
    lh_test_check_eq(test, fill_round_pixel_at(pixels, 10U, 10U), 0x000000FFU);
    /* Center and top/bottom edge midpoints are red. */
    lh_test_check_eq(test, fill_round_pixel_at(pixels, 5U, 5U), 0xFF0000FFU);
    lh_test_check_eq(test, fill_round_pixel_at(pixels, 5U, 1U), 0xFF0000FFU);
    lh_test_check_eq(test, fill_round_pixel_at(pixels, 5U, 10U), 0xFF0000FFU);

    lh_array_deinit(&list);
}

lh_void
draw_fill_round_null_slot_falls_back_to_fill_rect(lh_test_t *test)
{
    lh_byte_t pixels[8U * 8U * LH_DRAW_COLOR_PACKED_SIZE] = {0};
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels, 8U, 8U, 8U * LH_DRAW_COLOR_PACKED_SIZE);

    lh_array_t list;
    lh_draw_canvas_t canvas;
    lh_array_init(&list, 1U);
    lh_draw_canvas_init(&canvas, &list);

    const lh_math_rect_t box = fill_round_rect(1, 1, 6, 6);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_fill_round(&canvas, &box, 3U, 0x00FF00FFU);
    lh_draw_canvas_end_chunk(&canvas);

    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    lh_draw_backend_set_fill_round(&backend, lh_null);

    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);
    const lh_math_rect_t full = fill_round_rect(0, 0, 8, 8);
    lh_test_require(test,
                    lh_draw_machine_try_play(&machine, (const lh_byte_t *)lh_array_get_data(&list),
                                             lh_array_get_size(&list), &full));

    /* Fallback draws sharp corner at (1,1). */
    lh_test_check_eq(test,
                     lh_draw_color_unpack(pixels + (1U * 8U + 1U) * LH_DRAW_COLOR_PACKED_SIZE),
                     0x00FF00FFU);

    lh_array_deinit(&list);
}

lh_u32_t
red_at(lh_byte_t *pixels, lh_u32_t x, lh_u32_t y)
{
    return lh_draw_color_unpack(pixels + (y * 12U + x) * LH_DRAW_COLOR_PACKED_SIZE) >> 24U;
}

lh_void
draw_fill_round_aa_slot_blends_corner_edge_pixels_smoothly(lh_test_t *test)
{
    lh_byte_t pixels[12U * 12U * LH_DRAW_COLOR_PACKED_SIZE] = {0};
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels, 12U, 12U, 12U * LH_DRAW_COLOR_PACKED_SIZE);
    const lh_math_rect_t full = fill_round_rect(0, 0, 12, 12);
    lh_draw_target_fill_rect(&target, &full, 0x000000FFU);

    lh_array_t list;
    lh_draw_canvas_t canvas;
    lh_array_init(&list, 1U);
    lh_draw_canvas_init(&canvas, &list);

    const lh_math_rect_t box = fill_round_rect(1, 1, 10, 10);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_fill_round(&canvas, &box, 4U, 0xFF0000FFU);
    lh_draw_canvas_end_chunk(&canvas);

    lh_draw_backend_t backend;
    lh_draw_target_backend_init_aa(&backend);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);

    lh_test_require(test,
                    lh_draw_machine_try_play(&machine, (const lh_byte_t *)lh_array_get_data(&list),
                                             lh_array_get_size(&list), &full));

    /* Far outer corner stays black, center is full red, corner arc has partial AA coverage. */
    lh_test_check_eq(test, red_at(pixels, 1U, 1U), 0U);
    lh_test_check_eq(test, red_at(pixels, 5U, 5U), 255U);
    lh_test_check_gt(test, red_at(pixels, 2U, 2U), 0U);
    lh_test_check_lt(test, red_at(pixels, 2U, 2U), 255U);

    lh_array_deinit(&list);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_fill_round, packs_and_unpacks_little_endian),
    lh_test_entry_of(draw_fill_round, target_cuts_corners_and_keeps_interior_and_damage_clip),
    lh_test_entry_of(draw_fill_round, null_slot_falls_back_to_fill_rect),
    lh_test_entry_of(draw_fill_round, aa_slot_blends_corner_edge_pixels_smoothly),
};

const lh_test_list_t lh_core_draw_fill_round_tests = lh_test_list_initializer(entries);
