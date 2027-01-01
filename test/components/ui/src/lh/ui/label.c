#include <lh/core/draw/machine.h>
#include <lh/core/draw/target.h>
#include <lh/core/draw/target/backend.h>
#include <lh/core/str/ptr.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/ui/label.h>

lh_void
ui_label_paints_nothing_when_font_null_or_text_empty(lh_test_t *test)
{
    lh_array_t list;
    lh_draw_canvas_t canvas;
    lh_array_init(&list, 1U);
    lh_draw_canvas_init(&canvas, &list);

    lh_math_rect_t rect;
    lh_math_rect_init(&rect, 0, 0, 40, 16);

    lh_str_view_t text;
    const char *raw = "A";
    lh_str_view_init_by_size(&text, raw, lh_str_ptr_len(raw));

    lh_ui_label_t label;
    lh_ui_label_init(&label, &rect, lh_null, text, 0xFFFFFFFFU);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_ui_label_paint(&label, &canvas);
    lh_draw_canvas_end_chunk(&canvas);

    lh_test_check_eq(test, lh_array_get_size(&list), LH_DRAW_CHUNK_HEADER_PACKED_SIZE);
    lh_array_deinit(&list);
}

lh_u32_t
label_pixel_at(lh_byte_t *pixels, lh_u32_t x, lh_u32_t y)
{
    return lh_draw_color_unpack(pixels + (y * 10U + x) * LH_DRAW_COLOR_PACKED_SIZE);
}

lh_void
ui_label_paints_glyphs_into_target_at_baseline(lh_test_t *test)
{
    /* Two 2x2 glyphs: 'A' (full) and 'B' (checker). */
    const lh_byte_t px_a[4] = {255U, 255U, 255U, 255U};
    const lh_byte_t px_b[4] = {255U, 0U, 0U, 255U};

    lh_draw_mask_t masks[2];
    lh_draw_mask_init(&masks[0], px_a, 2U, 2U, 2U);
    lh_draw_mask_init(&masks[1], px_b, 2U, 2U, 2U);

    lh_font_glyph_t glyphs[2];
    lh_font_glyph_init(&glyphs[0], 1, -2, 4U);
    lh_font_glyph_init(&glyphs[1], 0, -2, 3U);

    lh_font_range_t range;
    lh_font_range_init(&range, 'A', 2U, 0U);

    lh_font_t font;
    lh_font_init(&font, &range, 1U, glyphs, masks, 2U, 4, 6, 4);

    lh_math_rect_t rect;
    lh_math_rect_init(&rect, 1, 1, 20, 8);

    const char *raw = "AB";
    lh_str_view_t text;
    lh_str_view_init_by_size(&text, raw, lh_str_ptr_len(raw));

    lh_ui_label_t label;
    lh_ui_label_init(&label, &rect, &font, text, 0x00FF00FFU);

    lh_array_t list;
    lh_draw_canvas_t canvas;
    lh_array_init(&list, 1U);
    lh_draw_canvas_init(&canvas, &list);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_ui_label_paint(&label, &canvas);
    lh_draw_canvas_end_chunk(&canvas);

    lh_byte_t pixels[10U * 8U * LH_DRAW_COLOR_PACKED_SIZE] = {0};
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels, 10U, 8U, 10U * LH_DRAW_COLOR_PACKED_SIZE);
    lh_math_rect_t damage;
    lh_math_rect_init(&damage, 0, 0, 10, 8);
    lh_draw_target_fill_rect(&target, &damage, 0x000000FFU);

    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);

    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);

    lh_test_require(test, lh_draw_machine_try_play_with_masks(
                              &machine, (const lh_byte_t *)lh_array_get_data(&list),
                              lh_array_get_size(&list), &damage, lh_font_get_masks(&font),
                              lh_font_get_glyph_count(&font)));

    /* baseline = 1 + 4 = 5; top = -2 -> glyph y = 3..4.
       'A' at x = 1 + 1 = 2..3 (all green). */
    lh_test_check_eq(test, label_pixel_at(pixels, 2U, 3U), 0x00FF00FFU);
    lh_test_check_eq(test, label_pixel_at(pixels, 3U, 4U), 0x00FF00FFU);
    /* pen advances by 4 -> pen_x = 5. 'B' at x = 5..6: (5,3) green, (6,3) black, (5,4) black, (6,4)
     * green. */
    lh_test_check_eq(test, label_pixel_at(pixels, 5U, 3U), 0x00FF00FFU);
    lh_test_check_eq(test, label_pixel_at(pixels, 6U, 3U), 0x000000FFU);
    lh_test_check_eq(test, label_pixel_at(pixels, 5U, 4U), 0x000000FFU);
    lh_test_check_eq(test, label_pixel_at(pixels, 6U, 4U), 0x00FF00FFU);

    lh_array_deinit(&list);
}

lh_u32_t
pixel_at_2(lh_byte_t *pixels, lh_u32_t x, lh_u32_t y)
{
    return lh_draw_color_unpack(pixels + (y * 12U + x) * LH_DRAW_COLOR_PACKED_SIZE);
}

lh_void
ui_label_aligns_center_horizontally_and_vertically(lh_test_t *test)
{
    lh_byte_t px[4] = {255U, 255U, 255U, 255U};
    lh_draw_mask_t mask;
    lh_draw_mask_init(&mask, px, 2U, 2U, 2U);
    lh_font_glyph_t glyph;
    lh_font_glyph_init(&glyph, 0, -2, 4U);
    lh_font_range_t range;
    lh_font_range_init(&range, 'A', 1U, 0U);
    lh_font_t font;
    lh_font_init(&font, &range, 1U, &glyph, &mask, 1U, 4, 6, 2);

    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 12, 10);
    lh_str_view_t text;
    lh_str_view_init_by_size(&text, "A", 1U);

    lh_ui_label_t label;
    lh_ui_label_init(&label, &bounds, &font, text, 0x00FF00FFU);
    lh_ui_label_set_align(&label, lh_ui_align_center, lh_ui_align_center);

    lh_array_t list;
    lh_draw_canvas_t canvas;
    lh_array_init(&list, 1U);
    lh_draw_canvas_init(&canvas, &list);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_ui_label_paint(&label, &canvas);
    lh_draw_canvas_end_chunk(&canvas);

    lh_byte_t pixels[12U * 10U * LH_DRAW_COLOR_PACKED_SIZE] = {0};
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels, 12U, 10U, 12U * LH_DRAW_COLOR_PACKED_SIZE);
    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);

    lh_test_require(test, lh_draw_machine_try_play_with_masks(
                              &machine, (const lh_byte_t *)lh_array_get_data(&list),
                              lh_array_get_size(&list), &bounds, lh_font_get_masks(&font),
                              lh_font_get_glyph_count(&font)));

    /* x = (12 - 4) / 2 = 4..5; baseline_y = (10 + 2) / 2 = 6 -> y = 4..5. */
    lh_test_check_eq(test, pixel_at_2(pixels, 4U, 4U), 0x00FF00FFU);
    lh_test_check_eq(test, pixel_at_2(pixels, 5U, 5U), 0x00FF00FFU);
    lh_test_check_eq(test, pixel_at_2(pixels, 0U, 0U), 0U);

    lh_array_deinit(&list);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(ui_label, paints_nothing_when_font_null_or_text_empty),
    lh_test_entry_of(ui_label, paints_glyphs_into_target_at_baseline),
    lh_test_entry_of(ui_label, aligns_center_horizontally_and_vertically),
};

const lh_test_list_t lh_ui_label_tests = lh_test_list_initializer(entries);
