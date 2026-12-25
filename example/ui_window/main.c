#include <lh/core/draw/target/backend.h>
#include <lh/core/font.h>
#include <lh/core/font/ttf.h>
#include <lh/core/memory/allocator/initializer.h>
#include <lh/core/runtime/allocator.h>
#include <lh/core/str/ptr.h>
#include <lh/os/app.h>
#include <lh/os/app/backend/system.h>
#include <lh/os/window/backend/system.h>
#include <lh/ui/button.h>
#include <lh/ui/frame.h>
#include <lh/ui/grid.h>
#include <lh/ui/group.h>
#include <lh/ui/label.h>
#include <lh/ui/list.h>
#include <lh/ui/panel.h>
#include <lh/ui/progress.h>
#include <lh/ui/slider.h>
#include <lh/ui/textbox.h>
#include <lh/ui/toggle.h>

#include <stdio.h>
#include <stdlib.h>

#define LH_UI_WINDOW_WIDTH 480U
#define LH_UI_WINDOW_HEIGHT 320U

typedef struct ui_window_state ui_window_state_t;

/* 5x7 1-bit-per-pixel rows (5 MSB bits) for ' ' (0), '0'..'9' (1..10), 'A'..'Z' (11..36). */
static const lh_u8_t ui_font_5x7_rows[37][7] = {
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, /* ' ' */
    {0x70, 0x88, 0x98, 0xA8, 0xC8, 0x88, 0x70}, /* '0' */
    {0x20, 0x60, 0x20, 0x20, 0x20, 0x20, 0x70}, /* '1' */
    {0x70, 0x88, 0x08, 0x30, 0x40, 0x80, 0xF8}, /* '2' */
    {0xF8, 0x10, 0x20, 0x30, 0x08, 0x88, 0x70}, /* '3' */
    {0x10, 0x30, 0x50, 0x90, 0xF8, 0x10, 0x10}, /* '4' */
    {0xF8, 0x80, 0xF0, 0x08, 0x08, 0x88, 0x70}, /* '5' */
    {0x30, 0x40, 0x80, 0xF0, 0x88, 0x88, 0x70}, /* '6' */
    {0xF8, 0x08, 0x10, 0x20, 0x40, 0x40, 0x40}, /* '7' */
    {0x70, 0x88, 0x88, 0x70, 0x88, 0x88, 0x70}, /* '8' */
    {0x70, 0x88, 0x88, 0x78, 0x08, 0x10, 0x60}, /* '9' */
    {0x20, 0x50, 0x88, 0x88, 0xF8, 0x88, 0x88}, /* 'A' */
    {0xF0, 0x88, 0x88, 0xF0, 0x88, 0x88, 0xF0}, /* 'B' */
    {0x70, 0x88, 0x80, 0x80, 0x80, 0x88, 0x70}, /* 'C' */
    {0xE0, 0x90, 0x88, 0x88, 0x88, 0x90, 0xE0}, /* 'D' */
    {0xF8, 0x80, 0x80, 0xF0, 0x80, 0x80, 0xF8}, /* 'E' */
    {0xF8, 0x80, 0x80, 0xF0, 0x80, 0x80, 0x80}, /* 'F' */
    {0x70, 0x88, 0x80, 0xB8, 0x88, 0x88, 0x70}, /* 'G' */
    {0x88, 0x88, 0x88, 0xF8, 0x88, 0x88, 0x88}, /* 'H' */
    {0x70, 0x20, 0x20, 0x20, 0x20, 0x20, 0x70}, /* 'I' */
    {0x38, 0x10, 0x10, 0x10, 0x10, 0x90, 0x60}, /* 'J' */
    {0x88, 0x90, 0xA0, 0xC0, 0xA0, 0x90, 0x88}, /* 'K' */
    {0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0xF8}, /* 'L' */
    {0x88, 0xD8, 0xA8, 0xA8, 0x88, 0x88, 0x88}, /* 'M' */
    {0x88, 0xC8, 0xA8, 0x98, 0x88, 0x88, 0x88}, /* 'N' */
    {0x70, 0x88, 0x88, 0x88, 0x88, 0x88, 0x70}, /* 'O' */
    {0xF0, 0x88, 0x88, 0xF0, 0x80, 0x80, 0x80}, /* 'P' */
    {0x70, 0x88, 0x88, 0x88, 0xA8, 0x90, 0x68}, /* 'Q' */
    {0xF0, 0x88, 0x88, 0xF0, 0xA0, 0x90, 0x88}, /* 'R' */
    {0x70, 0x88, 0x80, 0x70, 0x08, 0x88, 0x70}, /* 'S' */
    {0xF8, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20}, /* 'T' */
    {0x88, 0x88, 0x88, 0x88, 0x88, 0x88, 0x70}, /* 'U' */
    {0x88, 0x88, 0x88, 0x88, 0x88, 0x50, 0x20}, /* 'V' */
    {0x88, 0x88, 0x88, 0xA8, 0xA8, 0xD8, 0x88}, /* 'W' */
    {0x88, 0x88, 0x50, 0x20, 0x50, 0x88, 0x88}, /* 'X' */
    {0x88, 0x88, 0x50, 0x20, 0x20, 0x20, 0x20}, /* 'Y' */
    {0xF8, 0x08, 0x10, 0x20, 0x40, 0x80, 0xF8}  /* 'Z' */
};

struct ui_window_state
{
    lh_os_app_t *app;
    lh_os_window_t *window;
    lh_ui_frame_t frame;
    lh_ui_widget_t root_widget;
    lh_ui_group_t group;
    lh_ui_widget_t widgets[12];
    lh_ui_label_t title_label;
    lh_ui_toggle_t toggle;
    lh_ui_button_t buttons[3];
    lh_ui_label_t button_labels[3];
    lh_ui_slider_t slider;
    lh_ui_progress_t progress;
    lh_ui_textbox_t textbox;
    lh_char_t text_buf[32];
    lh_ui_panel_t list_panel;
    lh_ui_widget_t list_child;
    lh_ui_list_t items_list;
    lh_str_view_t item_views[5];
    lh_font_t font;
    lh_font_range_t font_ranges[3];
    lh_font_glyph_t font_glyphs[37];
    lh_draw_mask_t font_masks[37];
    lh_byte_t font_pixels[37 * 140];
    lh_memory_arena_t font_arena;
    lh_byte_t font_arena_buf[128U * 1024U];
    lh_memory_arena_t arena;
    lh_byte_t arena_buf[4096];
    lh_draw_damage_t damage;
    lh_math_rect_t damage_rects[8];
    lh_input_recognizer_t recognizer;
    lh_draw_target_t target;
    lh_draw_backend_t backend;
    lh_os_window_surface_t surface;
    lh_byte_t *pixels;
    lh_u32_t frames;
    lh_u32_t frame_limit;
    lh_u32_t activations;
    const char *dump_path;
};

lh_math_rect_t
ui_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t width, lh_math_scalar_t height)
{
    lh_math_rect_t result;
    lh_math_rect_init(&result, x, y, width, height);
    return result;
}

lh_void
ui_activate(lh_ui_button_t *button, lh_u32_t count, lh_ptr context)
{
    ui_window_state_t *state = (ui_window_state_t *)context;
    (void)button;
    (void)count;
    state->activations++;
    printf("lh ui: button activated (%u)\n", state->activations);
}

lh_void
ui_on_slider_change(lh_ui_slider_t *slider, lh_s32_t value, lh_ptr context)
{
    ui_window_state_t *state = (ui_window_state_t *)context;
    (void)slider;
    lh_ui_progress_set_value(&state->progress, value);
}

lh_void
ui_on_toggle_change(lh_ui_toggle_t *toggle, lh_bool_t checked, lh_ptr context)
{
    ui_window_state_t *state = (ui_window_state_t *)context;
    (void)toggle;
    lh_ui_panel_set_border(&state->list_panel, 2U, checked ? 0x3A8855FFU : 0x4A5B6DFFU);
}

lh_str_view_t
ui_view(const char *text)
{
    lh_str_view_t view;
    lh_str_view_init_by_size(&view, text, lh_str_ptr_len(text));
    return view;
}

static lh_bool_t
ui_try_init_ttf(ui_window_state_t *state)
{
    const char *env_path = getenv("LH_UI_FONT_PATH");
    const char *paths[4] = {
        env_path,
        "C:\\Windows\\Fonts\\segoeui.ttf",
        "C:\\Windows\\Fonts\\arial.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    };

    lh_byte_t *ttf_bytes = lh_null;
    lh_usize_t ttf_size = 0U;
    for (lh_usize_t i = 0U; i < 4U; ++i)
    {
        if (paths[i] == lh_null || paths[i][0] == '\0')
        {
            continue;
        }
        FILE *f = fopen(paths[i], "rb");
        if (f == lh_null)
        {
            continue;
        }
        if (fseek(f, 0, SEEK_END) == 0)
        {
            const long sz = ftell(f);
            if (sz > 0 && fseek(f, 0, SEEK_SET) == 0)
            {
                ttf_bytes = (lh_byte_t *)malloc(lh_cast_static(lh_usize_t, sz));
                if (ttf_bytes != lh_null)
                {
                    const lh_usize_t rd = fread(ttf_bytes, 1U, lh_cast_static(lh_usize_t, sz), f);
                    if (rd == lh_cast_static(lh_usize_t, sz))
                    {
                        ttf_size = rd;
                    }
                    else
                    {
                        free(ttf_bytes);
                        ttf_bytes = lh_null;
                    }
                }
            }
        }
        fclose(f);
        if (ttf_bytes != lh_null)
        {
            break;
        }
    }

    if (ttf_bytes == lh_null)
    {
        return lh_bool_false;
    }

    lh_font_ttf_t ttf;
    lh_bool_t ok = lh_font_ttf_try_init(&ttf, ttf_bytes, ttf_size);
    if (ok)
    {
        lh_font_range_t ranges[4];
        lh_font_range_init(&ranges[0], 0x0020U, 95U, 0U);
        lh_font_range_init(&ranges[1], 0x0401U, 1U, 0U);
        lh_font_range_init(&ranges[2], 0x0410U, 64U, 0U);
        lh_font_range_init(&ranges[3], 0x0451U, 1U, 0U);
        lh_memory_arena_init(&state->font_arena, state->font_arena_buf,
                             sizeof(state->font_arena_buf));
        lh_ptr scratch_buffer = malloc(48U * 1024U);
        if (lh_null_ne(scratch_buffer))
        {
            lh_memory_arena_t scratch;
            lh_memory_arena_init(&scratch, scratch_buffer, 48U * 1024U);
            ok = lh_font_ttf_try_build_font(&ttf, 16, ranges, 4U, &state->font_arena, &scratch,
                                            &state->font);
            free(scratch_buffer);
        }
        else
        {
            ok = lh_bool_false;
        }
    }
    free(ttf_bytes);
    return ok;
}

lh_void
ui_init_font(ui_window_state_t *state)
{
    for (lh_usize_t g = 0U; g < 37U; ++g)
    {
        lh_byte_t *dst = state->font_pixels + g * 140U;
        for (lh_usize_t r = 0U; r < 14U; ++r)
        {
            const lh_usize_t sr = r / 2U;
            for (lh_usize_t c = 0U; c < 10U; ++c)
            {
                const lh_usize_t sc = c / 2U;
                const lh_bool_t center = (ui_font_5x7_rows[g][sr] & (0x80U >> sc)) != 0U;
                if (center)
                {
                    dst[r * 10U + c] = 255U;
                    continue;
                }
                const lh_usize_t n_sc = (c & 1U) ? (sc + 1U) : (sc > 0U ? sc - 1U : 0U);
                const lh_usize_t n_sr = (r & 1U) ? (sr + 1U) : (sr > 0U ? sr - 1U : 0U);
                const lh_bool_t hx =
                    (n_sc < 5U) && ((ui_font_5x7_rows[g][sr] & (0x80U >> n_sc)) != 0U);
                const lh_bool_t vy =
                    (n_sr < 7U) && ((ui_font_5x7_rows[g][n_sr] & (0x80U >> sc)) != 0U);
                dst[r * 10U + c] = (hx && vy) ? 140U : ((hx || vy) ? 40U : 0U);
            }
        }
        lh_draw_mask_init(&state->font_masks[g], g == 0U ? lh_null : dst, g == 0U ? 0U : 10U,
                          g == 0U ? 0U : 14U, g == 0U ? 0U : 10U);
        lh_font_glyph_init(&state->font_glyphs[g], 0, -14, 12U);
    }
    lh_font_range_init(&state->font_ranges[0], ' ', 1U, 0U);
    lh_font_range_init(&state->font_ranges[1], '0', 10U, 1U);
    lh_font_range_init(&state->font_ranges[2], 'A', 26U, 11U);
    lh_font_init(&state->font, state->font_ranges, 3U, state->font_glyphs, state->font_masks, 37U,
                 16, 20, 14);
}

lh_void
ui_paint(ui_window_state_t *state)
{
    if (lh_draw_damage_is_empty(&state->damage))
    {
        return;
    }

    lh_math_rect_t present_rects[8];
    const lh_usize_t present_count = lh_draw_damage_get_count(&state->damage);
    const lh_math_rect_t *dmg_rects = lh_draw_damage_get_rects(&state->damage);
    for (lh_usize_t i = 0U; i < present_count; ++i)
    {
        present_rects[i] = dmg_rects[i];
    }

    if (lh_ui_frame_try_render(&state->frame) && state->window != lh_null)
    {
        for (lh_usize_t i = 0U; i < present_count; ++i)
        {
            lh_os_window_present(state->window, &state->surface, &present_rects[i]);
        }
    }
}

lh_void
ui_write_ppm(ui_window_state_t *state)
{
    FILE *file;
    const lh_byte_t *row;
    if (state->dump_path == lh_null)
    {
        return;
    }
    file = fopen(state->dump_path, "wb");
    if (file == lh_null)
    {
        return;
    }
    fprintf(file, "P6\n%u %u\n255\n", LH_UI_WINDOW_WIDTH, LH_UI_WINDOW_HEIGHT);
    for (lh_u32_t y = 0U; y < LH_UI_WINDOW_HEIGHT; ++y)
    {
        row = state->pixels + y * LH_UI_WINDOW_WIDTH * 4U;
        for (lh_u32_t x = 0U; x < LH_UI_WINDOW_WIDTH; ++x)
        {
            fwrite(row + x * 4U, 1U, 3U, file);
        }
    }
    fclose(file);
}

lh_void
ui_on_input(lh_self_ptr context, const lh_input_event_ptr event)
{
    ui_window_state_t *state = (ui_window_state_t *)context;
    if (lh_ui_frame_try_handle(&state->frame, event))
    {
        ui_paint(state);
    }
}

lh_void
ui_on_tick(lh_os_window_t *window, lh_ptr context)
{
    ui_window_state_t *state = (ui_window_state_t *)context;
    (void)window;
    ui_paint(state);
    state->frames++;
    if (state->frame_limit != 0U && state->frames >= state->frame_limit)
    {
        ui_write_ppm(state);
        lh_os_app_quit(state->app);
    }
}

lh_void
ui_on_close(lh_os_window_t *window, lh_os_window_close_reason_t reason, lh_ptr context)
{
    (void)window;
    (void)reason;
    lh_os_app_quit(((ui_window_state_t *)context)->app);
}

lh_void
ui_init(ui_window_state_t *state, lh_os_app_t *app, lh_os_window_t *window)
{
    lh_math_rect_t rect;
    state->app = app;
    state->window = window;
    const lh_bool_t has_ttf = ui_try_init_ttf(state);
    if (!has_ttf)
    {
        ui_init_font(state);
    }

    rect = ui_rect(24, 16, 360, 22);
    lh_ui_label_init(&state->title_label, &rect, &state->font,
                     ui_view(has_ttf ? "LH UI Engine (TTF)" : "LH UI ENGINE"), 0xF0F4F8FFU);

    rect = ui_rect(412, 14, 44, 22);
    lh_ui_toggle_init(&state->toggle, &rect, lh_bool_true);
    lh_ui_toggle_set_corner_radius(&state->toggle, 10U);
    lh_ui_toggle_set_on_change(&state->toggle, ui_on_toggle_change, state);

    const char *btn_texts_ascii[3] = {"PREV", "OK", "NEXT"};
    const char *btn_texts_ttf[3] = {"Назад", "OK", "Далее"};
    const char *const *btn_texts = has_ttf ? btn_texts_ttf : btn_texts_ascii;
    lh_ui_widget_t btn_widgets[3];
    for (lh_u32_t i = 0U; i < 3U; ++i)
    {
        rect = ui_rect(0, 0, 128, 36);
        lh_ui_button_init(&state->buttons[i], &rect, 0x3A6EA5FFU, 0x4A7EB5FFU, 0x2E5F8AFFU);
        lh_ui_button_set_corner_radius(&state->buttons[i], 8U);
        lh_ui_button_set_activate(&state->buttons[i], ui_activate, state);
        lh_ui_widget_init(&btn_widgets[i], lh_ui_button_get_widget_api(), &state->buttons[i]);
    }
    lh_ui_grid_t btn_grid;
    lh_ui_grid_init(&btn_grid, 3U, 0, 24, 0, 36);
    rect = ui_rect(24, 46, 432, 36);
    lh_ui_grid_arrange(&btn_grid, btn_widgets, 3U, &rect);
    for (lh_u32_t i = 0U; i < 3U; ++i)
    {
        const lh_math_rect_t *brect = lh_ui_button_get_rect(&state->buttons[i]);
        lh_ui_label_init(&state->button_labels[i], brect, &state->font, ui_view(btn_texts[i]),
                         0xFFFFFFFFU);
        lh_ui_label_set_align(&state->button_labels[i], lh_ui_align_center, lh_ui_align_center);
    }

    rect = ui_rect(24, 94, 208, 18);
    lh_ui_slider_init(&state->slider, &rect, 0, 100, 65);
    lh_ui_slider_set_on_change(&state->slider, ui_on_slider_change, state);

    rect = ui_rect(248, 96, 208, 14);
    lh_ui_progress_init(&state->progress, &rect, 0, 100, 65);
    lh_ui_progress_set_corner_radius(&state->progress, 4U);

    state->text_buf[0] = 'H';
    state->text_buf[1] = 'E';
    state->text_buf[2] = 'L';
    state->text_buf[3] = 'L';
    state->text_buf[4] = 'O';
    rect = ui_rect(24, 122, 432, 24);
    lh_ui_textbox_init(&state->textbox, &rect, state->text_buf, sizeof(state->text_buf), 5U,
                       &state->font);

    const char *item_texts_ascii[5] = {"ITEM 1", "ITEM 2", "ITEM 3", "ITEM 4", "ITEM 5"};
    const char *item_texts_ttf[5] = {"Пункт 1", "Пункт 2", "Пункт 3", "Пункт 4", "Пункт 5"};
    const char *const *item_texts = has_ttf ? item_texts_ttf : item_texts_ascii;
    for (lh_u32_t i = 0U; i < 5U; ++i)
    {
        state->item_views[i] = ui_view(item_texts[i]);
    }
    rect = ui_rect(24, 158, 432, 146);
    lh_ui_list_init(&state->items_list, &rect, state->item_views, 5U, 28);
    lh_ui_list_set_font(&state->items_list, &state->font);
    lh_ui_list_set_selected(&state->items_list, 0);

    lh_ui_widget_init(&state->list_child, lh_ui_list_get_widget_api(), &state->items_list);
    lh_ui_panel_init(&state->list_panel, &rect, 0x18222DFFU);
    lh_ui_panel_set_border(&state->list_panel, 2U, 0x3A8855FFU);
    lh_ui_panel_set_padding(&state->list_panel, 4);
    lh_ui_panel_set_child(&state->list_panel, &state->list_child);
    lh_ui_panel_arrange(&state->list_panel, &rect);

    lh_ui_widget_init(&state->widgets[0], lh_ui_label_get_widget_api(), &state->title_label);
    lh_ui_widget_init(&state->widgets[1], lh_ui_toggle_get_widget_api(), &state->toggle);
    lh_ui_widget_init(&state->widgets[2], lh_ui_button_get_widget_api(), &state->buttons[0]);
    lh_ui_widget_init(&state->widgets[3], lh_ui_label_get_widget_api(), &state->button_labels[0]);
    lh_ui_widget_init(&state->widgets[4], lh_ui_button_get_widget_api(), &state->buttons[1]);
    lh_ui_widget_init(&state->widgets[5], lh_ui_label_get_widget_api(), &state->button_labels[1]);
    lh_ui_widget_init(&state->widgets[6], lh_ui_button_get_widget_api(), &state->buttons[2]);
    lh_ui_widget_init(&state->widgets[7], lh_ui_label_get_widget_api(), &state->button_labels[2]);
    lh_ui_widget_init(&state->widgets[8], lh_ui_slider_get_widget_api(), &state->slider);
    lh_ui_widget_init(&state->widgets[9], lh_ui_progress_get_widget_api(), &state->progress);
    lh_ui_widget_init(&state->widgets[10], lh_ui_textbox_get_widget_api(), &state->textbox);
    lh_ui_widget_init(&state->widgets[11], lh_ui_panel_get_widget_api(), &state->list_panel);
    lh_ui_group_init(&state->group, state->widgets, 12U);
    lh_ui_widget_init(&state->root_widget, lh_ui_group_get_widget_api(), &state->group);

    lh_math_rect_t full = ui_rect(0, 0, LH_UI_WINDOW_WIDTH, LH_UI_WINDOW_HEIGHT);
    lh_memory_arena_init(&state->arena, state->arena_buf, sizeof(state->arena_buf));
    lh_draw_damage_init(&state->damage, state->damage_rects, 8U, &full);
    lh_input_recognizer_init(&state->recognizer, lh_null);

    state->pixels = (lh_byte_t *)malloc(LH_UI_WINDOW_WIDTH * LH_UI_WINDOW_HEIGHT * 4U);
    lh_draw_target_init(&state->target, state->pixels, LH_UI_WINDOW_WIDTH, LH_UI_WINDOW_HEIGHT,
                        LH_UI_WINDOW_WIDTH * 4U);
    lh_draw_target_backend_init_aa(&state->backend);
    lh_os_window_surface_init(&state->surface, state->pixels, LH_UI_WINDOW_WIDTH,
                              LH_UI_WINDOW_HEIGHT, LH_UI_WINDOW_WIDTH * 4U);

    lh_ui_frame_init(&state->frame, &state->root_widget, &state->arena, &state->damage,
                     &state->backend, &state->target);
    lh_ui_frame_set_clear_color(&state->frame, 0x101820FFU);
    lh_ui_frame_set_masks(&state->frame, lh_font_get_masks(&state->font),
                          lh_font_get_glyph_count(&state->font));
    lh_ui_frame_invalidate_all(&state->frame);
}

static lh_ptr
ui_window_alloc(lh_self_ptr self, lh_usize_t size)
{
    (void)self;
    return malloc(size);
}

static lh_void
ui_window_dealloc(lh_self_ptr self, lh_ptr ptr)
{
    (void)self;
    free(ptr);
}

static lh_ptr
ui_window_realloc(lh_self_ptr self, lh_ptr ptr, lh_usize_t old_size, lh_usize_t new_size)
{
    (void)self;
    (void)old_size;
    return realloc(ptr, new_size);
}

static const lh_memory_allocator_t ui_window_allocator =
    lh_memory_allocator_initializer_with_realloc(ui_window_alloc, ui_window_dealloc,
                                                 ui_window_realloc);

int
main(void)
{
    lh_os_app_t app;
    lh_memory_allocator_assign(lh_runtime_allocator_get_mut(), &ui_window_allocator);
    lh_os_window_t window;
    lh_os_app_backend_t app_backend;
    lh_os_window_backend_t window_backend;
    ui_window_state_t state = {0};
    const char *frames = getenv("LH_UI_WINDOW_FRAMES");
    state.frame_limit = frames == lh_null ? 0U : (lh_u32_t)strtoul(frames, lh_null, 10);
    state.dump_path = getenv("LH_UI_WINDOW_DUMP");
    if (state.frame_limit != 0U)
    {
        state.app = lh_null;
        state.window = lh_null;
        ui_init(&state, lh_null, lh_null);
        for (lh_u32_t i = 0U; i < state.frame_limit; ++i)
        {
            ui_paint(&state);
        }
        ui_write_ppm(&state);
        free(state.pixels);
        return 0;
    }
    lh_os_app_backend_system_init(&app_backend);
    lh_os_window_backend_system_init(&window_backend);
    lh_os_app_init(&app);
    lh_os_app_install_backend(&app, &app_backend, lh_null);
    lh_os_app_install_window_backend(&app, &window_backend, lh_null);
    lh_os_window_init(&window);
    ui_init(&state, &app, &window);
    lh_os_window_set_on_input(&window, ui_on_input, &state);
    lh_os_window_set_recognizer(&window, &state.recognizer);
    lh_os_window_set_on_tick(&window, ui_on_tick, &state, 16U);
    lh_os_window_set_on_close(&window, ui_on_close, &state);
    if (!lh_os_window_open(&app, &window, "lh ui", LH_UI_WINDOW_WIDTH, LH_UI_WINDOW_HEIGHT))
    {
        return 1;
    }
    lh_os_app_run(&app);
    lh_os_window_deinit(&window);
    lh_os_app_deinit(&app);
    free(state.pixels);
    return 0;
}
