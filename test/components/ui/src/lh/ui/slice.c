/**
 * @file slice.c
 * @brief A minimal host slice: one screen from rects/alpha/clip/translate,
 *        played by the core draw machine into a memory target.
 *
 * This is a harness, not an engine: no text/font, no components, no input.
 * It proves the current core can compose a screen and that replay is stable,
 * before any component/layout work is added.
 */

#include <string.h>

#include <lh/core/array.h>
#include <lh/core/draw/canvas.h>
#include <lh/core/draw/color.h>
#include <lh/core/draw/machine.h>
#include <lh/core/draw/target.h>
#include <lh/core/draw/target/backend.h>
#include <lh/test/alloc/counter.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

enum
{
    screen_width = 320,
    screen_height = 240,
    screen_bytes = screen_width * screen_height * LH_DRAW_COLOR_PACKED_SIZE
};

#define BACKGROUND 0x101820FF
#define PANEL 0x203040FF
#define SHADOW 0x00000060
#define BUTTON_A 0x3A6EA5FF
#define BUTTON_B 0x2E5F8AFF
#define BUTTON_C 0x4A6B3AFF
#define ROW 0x2A3A4AFF
#define ROW_SELECTED 0x3A5A7AFF
#define RED 0xFF0000FF
#define GREEN 0x00A000FF
#define OVERLAY 0xFF00FF80

lh_math_rect_t
slice_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, x, y, w, h);
    return r;
}

lh_test_block_t
record_screen(lh_u32_t button_b_color)
{
    lh_array_t list;
    lh_array_init(&list, 1U);

    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &list);

    const lh_math_rect_t screen = slice_rect(0, 0, screen_width, screen_height);
    const lh_math_rect_t panel_rect = slice_rect(16, 16, 288, 208);
    const lh_math_rect_t shadow_rect = slice_rect(18, 19, 288, 208);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_fill_rect(&canvas, &screen, BACKGROUND);
    lh_draw_canvas_fill_rect(&canvas, &shadow_rect, SHADOW);
    lh_draw_canvas_fill_rect(&canvas, &panel_rect, PANEL);

    const lh_math_rect_t button_a_rect = slice_rect(32, 48, 72, 40);
    const lh_math_rect_t button_b_rect = slice_rect(124, 48, 72, 40);
    lh_draw_canvas_fill_rect(&canvas, &button_a_rect, BUTTON_A);
    lh_draw_canvas_fill_rect(&canvas, &button_b_rect, button_b_color);
    const lh_math_rect_t button_c_rect = slice_rect(216, 48, 72, 40);
    lh_draw_canvas_fill_rect(&canvas, &button_c_rect, BUTTON_C);

    for (int i = 0; i < 5; ++i)
    {
        const lh_math_rect_t list_row = slice_rect(32, 120 + i * 22, 224, 18);
        const lh_u32_t color = (i == 2) ? ROW_SELECTED : ROW;
        lh_draw_canvas_fill_rect(&canvas, &list_row, color);
    }

    /* A clipped red box: only the clipped part may appear. */
    const lh_math_rect_t clip_area = slice_rect(240, 180, 60, 40);
    const lh_math_rect_t clipped_box = slice_rect(230, 170, 100, 100);
    lh_draw_canvas_clip(&canvas, &clip_area);
    lh_draw_canvas_fill_rect(&canvas, &clipped_box, RED);
    lh_draw_canvas_unclip(&canvas);

    /* A translated chip: it must appear at (+10,+10), not at the recorded place. */
    const lh_math_rect_t chip = slice_rect(250, 30, 20, 20);
    lh_draw_canvas_translate(&canvas, 10, 10);
    lh_draw_canvas_fill_rect(&canvas, &chip, GREEN);
    lh_draw_canvas_translate(&canvas, -10, -10);

    /* Translucent overlay over the panel; the target blends it. */
    const lh_math_rect_t overlay_rect = slice_rect(40, 90, 100, 20);
    lh_draw_canvas_fill_rect(&canvas, &overlay_rect, OVERLAY);
    lh_draw_canvas_end_chunk(&canvas);

    const lh_byte_t *data = (const lh_byte_t *)lh_array_get_begin(&list);
    lh_test_block_t out = lh_test_block_from(data, lh_array_get_size(&list));
    lh_array_deinit(&list);
    return out;
}

struct scene
{
    lh_test_block_t list;
    lh_byte_t pixels[screen_bytes];
    lh_draw_target_t target;
    lh_draw_backend_t backend;
    lh_draw_machine_t machine;
};

typedef struct scene scene_t;

/* @p list over a target of zeros; the scene stays where it is. */
lh_void
scene_init(struct scene *self, const lh_test_block_t *list)
{
    self->list = *list;
    memset(self->pixels, 0, sizeof(self->pixels));
    lh_draw_target_init(&self->target, self->pixels, screen_width, screen_height,
                        (lh_usize_t)screen_width * LH_DRAW_COLOR_PACKED_SIZE);
    lh_draw_target_backend_init(&self->backend);
    lh_draw_machine_init(&self->machine, &self->backend, &self->target);
}

lh_void
scene_play(lh_test_t *test, struct scene *self, lh_math_rect_t damage)
{
    lh_test_check(
        test, lh_draw_machine_try_play(&self->machine, self->list.data, self->list.size, &damage));
}

lh_math_rect_t
whole_screen(lh_void)
{
    return slice_rect(0, 0, screen_width, screen_height);
}

lh_u32_t
pixel(const struct scene *s, lh_math_scalar_t x, lh_math_scalar_t y)
{
    return lh_draw_target_get_color(&s->target, x, y);
}

lh_void
ui_slice_composes_rects_alpha_clip_and_translate(lh_test_t *test)
{
    static struct scene s;
    lh_test_block_t list = record_screen(BUTTON_B);
    scene_init(&s, &list);
    scene_play(test, &s, whole_screen());

    lh_test_check_eq(test, pixel(&s, 2, 2), BACKGROUND);
    lh_test_check_eq(test, pixel(&s, 20, 20), PANEL);
    lh_test_check_eq(test, pixel(&s, 60, 60), BUTTON_A);
    lh_test_check_eq(test, pixel(&s, 150, 60), BUTTON_B);
    lh_test_check_eq(test, pixel(&s, 240, 60), BUTTON_C);
    lh_test_check_eq(test, pixel(&s, 40, 125), ROW);
    lh_test_check_eq(test, pixel(&s, 40, 169), ROW_SELECTED);

    /* Shadow is drawn under the panel; it shows outside the panel's bottom edge. */
    lh_test_check_eq(test, pixel(&s, 300, 226), lh_draw_color_blend_over(BACKGROUND, SHADOW));

    /* Clipped red box: inside the clip is red, outside it the panel remains. */
    lh_test_check_eq(test, pixel(&s, 245, 190), RED);
    lh_test_check_eq(test, pixel(&s, 235, 185), PANEL);

    /* Translated chip appears at +10,+10. */
    lh_test_check_eq(test, pixel(&s, 270, 50), GREEN);
    lh_test_check_ne(test, pixel(&s, 255, 45), GREEN);

    /* Translucent overlay blends with the panel underneath. */
    lh_test_check_eq(test, pixel(&s, 90, 100), lh_draw_color_blend_over(PANEL, OVERLAY));
}

lh_void
ui_slice_replay_is_deterministic(lh_test_t *test)
{
    const lh_test_block_t list = record_screen(BUTTON_B);

    static struct scene a;
    scene_init(&a, &list);
    scene_play(test, &a, whole_screen());

    static struct scene b;
    scene_init(&b, &list);
    scene_play(test, &b, whole_screen());

    lh_test_check_eq(test, memcmp(a.pixels, b.pixels, sizeof(a.pixels)), 0);
}

lh_bool_t
same_except_damage(const lh_byte_t *actual, const lh_byte_t *expected, lh_math_rect_t damage)
{
    for (lh_math_scalar_t y = 0; y < screen_height; ++y)
    {
        for (lh_math_scalar_t x = 0; x < screen_width; ++x)
        {
            const lh_bool_t inside =
                x >= lh_math_rect_get_x(&damage) &&
                x < lh_math_rect_get_x(&damage) + lh_math_rect_get_width(&damage) &&
                y >= lh_math_rect_get_y(&damage) &&
                y < lh_math_rect_get_y(&damage) + lh_math_rect_get_height(&damage);
            if (inside)
            {
                continue;
            }
            const size_t i = ((size_t)y * screen_width + x) * LH_DRAW_COLOR_PACKED_SIZE;
            if (memcmp(&actual[i], &expected[i], LH_DRAW_COLOR_PACKED_SIZE) != 0)
            {
                return lh_bool_false;
            }
        }
    }
    return lh_bool_true;
}

lh_void
ui_slice_damage_only_redraws_its_region(lh_test_t *test)
{
    static struct scene s;
    lh_test_block_t list = record_screen(BUTTON_B);
    scene_init(&s, &list);
    scene_play(test, &s, whole_screen());

    static lh_byte_t before[screen_bytes];
    memcpy(before, s.pixels, sizeof(before));
    const lh_math_rect_t damage = slice_rect(124, 48, 72, 40);

    s.list = record_screen(0xFF00FFFF); /* button B becomes magenta */
    scene_play(test, &s, damage);

    lh_test_check_eq(test, pixel(&s, 150, 60), 0xFF00FFFFU);
    lh_test_check(test, same_except_damage(s.pixels, before, damage));
    lh_test_check_ne(test, memcmp(s.pixels, before, sizeof(before)), 0);
}

lh_void
ui_slice_alpha_blends_over_a_transparent_target(lh_test_t *test)
{
    lh_array_t list;
    lh_array_init(&list, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &list);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    const lh_math_rect_t small = slice_rect(0, 0, 8, 8);
    lh_draw_canvas_fill_rect(&canvas, &small, 0xFF000080);
    lh_draw_canvas_end_chunk(&canvas);

    lh_byte_t pixels[8 * 8 * LH_DRAW_COLOR_PACKED_SIZE] = {0};
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels, 8, 8, 8 * LH_DRAW_COLOR_PACKED_SIZE);
    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);

    const lh_math_rect_t screen = slice_rect(0, 0, 8, 8);
    lh_test_require(test,
                    lh_draw_machine_try_play(&machine, (const lh_byte_t *)lh_array_get_begin(&list),
                                             lh_array_get_size(&list), &screen));

    lh_test_check_eq(test, lh_draw_target_get_color(&target, 4, 4),
                     lh_draw_color_blend_over(0U, 0xFF000080U));
    lh_array_deinit(&list);
}

/*
 * Stage 0 metrics of the slice (docs/ui-engine-plan.md, section 1.3): what one
 * frame of this screen costs in list bytes, backend calls and allocations. The
 * numbers are exact for this screen and this format; a change to the format or
 * to the machine that moves them is a decision, not noise.
 */

struct counting_target
{
    lh_draw_target_t *target;
    int fills;
};

typedef struct counting_target counting_target_t;

lh_void
counting_fill_rect(lh_ptr context, const lh_math_rect_t *r, lh_u32_t color)
{
    counting_target_t *self = (counting_target_t *)context;
    ++self->fills;
    lh_draw_target_backend_fill_rect(self->target, r, color);
}

int
count_fills(lh_test_t *test, const lh_test_block_t *list, lh_math_rect_t damage)
{
    static lh_byte_t pixels[screen_bytes];
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels, screen_width, screen_height,
                        (lh_usize_t)screen_width * LH_DRAW_COLOR_PACKED_SIZE);
    lh_draw_backend_t backend;
    lh_draw_backend_init(&backend);
    lh_draw_backend_set_fill_rect(&backend, counting_fill_rect);
    struct counting_target counter;
    counter.target = &target;
    counter.fills = 0;
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &counter);
    lh_test_check(test, lh_draw_machine_try_play(&machine, list->data, list->size, &damage));
    return counter.fills;
}

lh_void
ui_slice_metrics_list_bytes_of_the_screen(lh_test_t *test)
{
    /* 18 commands: 14 fills, one clip/unclip pair, two translates, in one chunk. */
    const lh_test_block_t list = record_screen(BUTTON_B);
    lh_test_check_eq(test, list.size, 214U);
}

lh_void
ui_slice_metrics_backend_calls_per_frame(lh_test_t *test)
{
    const lh_test_block_t list = record_screen(BUTTON_B);

    /* The whole screen: every fill reaches the backend once. */
    lh_test_check_eq(test, count_fills(test, &list, whole_screen()), 14);

    /* Damage over button B only: background, shadow, panel and the button. */
    lh_test_check_eq(test, count_fills(test, &list, slice_rect(124, 48, 72, 40)), 4);
}

lh_void
ui_slice_metrics_play_does_not_allocate(lh_test_t *test)
{
    const lh_test_block_t list = record_screen(BUTTON_B);
    static struct scene s;
    scene_init(&s, &list);

    lh_test_alloc_counter_t counter;

    lh_test_alloc_counter_init(&counter);
    scene_play(test, &s, whole_screen());
    scene_play(test, &s, slice_rect(124, 48, 72, 40));
    lh_test_check_eq(test, lh_test_alloc_counter_get_count(&counter), 0);
    lh_test_alloc_counter_deinit(&counter);
}

lh_void
ui_slice_metrics_record_allocations(lh_test_t *test)
{
    /* The list grows from a capacity of one byte, so recording allocates; the
     * count is pinned so that a change to the growth policy is seen. */
    lh_test_alloc_counter_t counter;

    lh_test_alloc_counter_init(&counter);
    const lh_test_block_t list = record_screen(BUTTON_B);
    lh_test_check_eq(test, list.size, 214U);
    lh_test_check_eq(test, lh_test_alloc_counter_get_count(&counter), 6);
    lh_test_alloc_counter_deinit(&counter);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(ui_slice, composes_rects_alpha_clip_and_translate),
    lh_test_entry_of(ui_slice, replay_is_deterministic),
    lh_test_entry_of(ui_slice, damage_only_redraws_its_region),
    lh_test_entry_of(ui_slice, alpha_blends_over_a_transparent_target),
    lh_test_entry_of(ui_slice, metrics_list_bytes_of_the_screen),
    lh_test_entry_of(ui_slice, metrics_backend_calls_per_frame),
    lh_test_entry_of(ui_slice, metrics_play_does_not_allocate),
    lh_test_entry_of(ui_slice, metrics_record_allocations),
};

const lh_test_list_t lh_ui_slice_tests = lh_test_list_initializer(entries);
