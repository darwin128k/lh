/**
 * @file ui_window.c
 * @brief A window with an `lh/ui` scene drawn by the software painter.
 *
 * The pieces of lh put together and nothing else: `lh/os/window` gives the window,
 * its input, its paint call and the pixels of its client area; `lh/ui` keeps the
 * scene — a panel with labels, a button that counts its presses, a checkbox, a
 * slider driving a progress bar and a text field; ::lh_ui_painter_soft_t draws it
 * into the window's pixels (::lh_os_window_get_paint_pixels) in Roboto
 * (::lh_font_roboto), and the window's backend shows them. The demo never touches
 * the system's surface: it draws the same way into any window.
 *
 * Only what changed is drawn again: the scene records damage in a journal, input
 * asks the window for a paint when the journal is not empty, and the paint draws
 * the damaged regions alone. The time the last paint took is shown at the bottom
 * right, in microseconds, so the cost is in front of you. The window resizes: the
 * backend hands out new pixels at the new size, the long widgets stretch, and the
 * whole scene is drawn once more.
 *
 * Keys: Tab / Shift+Tab move the focus, Enter and Space activate, arrows move a
 * slider or the caret, Escape leaves the text field. The mouse works everywhere.
 */

#include <lh/core/font/roboto.h>
#include <lh/core/memory/allocator.h>
#include <lh/core/runtime/allocator.h>
#include <lh/core/runtime/terminate.h>
#include <lh/core/str/format/uint.h>
#include <lh/os/app.h>
#include <lh/os/app/backend/system.h>
#include <lh/os/tick.h>
#include <lh/os/window.h>
#include <lh/os/window/backend/system.h>
#include <lh/ui/button.h>
#include <lh/ui/checkbox.h>
#include <lh/ui/label.h>
#include <lh/ui/painter/soft.h>
#include <lh/ui/panel.h>
#include <lh/ui/progress.h>
#include <lh/ui/scene.h>
#include <lh/ui/slider.h>
#include <lh/ui/text/field.h>

#include <stdlib.h>
#include <string.h>

#define DEMO_WIDTH 640
#define DEMO_HEIGHT 400

struct demo
{
    lh_u32_t *pixels;
    int pixels_width, pixels_height;
    lh_ui_painter_soft_t soft;
    lh_ui_painter_t painter;
    const lh_font_t *fonts[1];

    lh_ui_style_t panel_style, title_style, text_style, button_style, field_style, bar_style;
    lh_ui_style_t check_style, slider_style, track_style, thumb_style;
    int width, height;
    lh_ui_panel_t panel;
    lh_ui_label_t title, hint, counter, timing;
    lh_ui_button_t button;
    lh_ui_checkbox_t checkbox;
    lh_ui_slider_t slider;
    lh_ui_progress_t progress;
    lh_ui_text_field_t field;
    char field_text[64];

    lh_ui_scene_t scene;
    lh_ui_damage_t damage;
    lh_math_rect_t damage_rects[16];
    lh_bool_t painted_once;

    unsigned presses;
    char counter_text[48];
    lh_u32_t last_paint_us;
    char timing_text[48];
};

static struct demo g_demo;

/* -- the host's runtime: the C library behind lh's slots ------------------------- */

static lh_ptr
host_alloc(lh_self_ptr self, lh_usize_t size)
{
    (void)self;
    return malloc(size);
}

static lh_void
host_free(lh_self_ptr self, lh_ptr ptr)
{
    (void)self;
    free(ptr);
}

static lh_void
host_abort(lh_self_ptr self)
{
    (void)self;
    abort();
}

/* -- text the labels show -------------------------------------------------------- */

static lh_u16_t
compose(char *out, size_t room, const char *prefix, unsigned value, const char *suffix)
{
    size_t at = strlen(prefix);
    char digits[16];
    lh_usize_t count = lh_str_ptr_format_uint(value, digits, sizeof digits);

    memcpy(out, prefix, at);
    memcpy(out + at, digits, count);
    at += count;
    memcpy(out + at, suffix, strlen(suffix) + 1U);
    at += strlen(suffix);
    (void)room;
    return (lh_u16_t)at;
}

/* A label borrows its text and only looks at the pointer and the length: rewritten in
   the same buffer at the same length, it is not marked changed by set_text, so it is
   marked by hand. */
static void
show(lh_ui_label_t *label, const char *text, lh_u16_t length)
{
    lh_ui_label_change_text(label, text, length);
    lh_ui_object_invalidate(lh_ui_label_get_object_mut(label));
}

static void
show_presses(struct demo *d)
{
    show(&d->counter, d->counter_text,
         compose(d->counter_text, sizeof d->counter_text, "Нажатий: ", d->presses, ""));
}

static void
show_timing(struct demo *d)
{
    show(&d->timing, d->timing_text,
         compose(d->timing_text, sizeof d->timing_text, "кадр: ", (unsigned)d->last_paint_us,
                 " мкс"));
}

/* -- widget callbacks ------------------------------------------------------------ */

static void
on_button(void *context, struct lh_ui_button *button)
{
    struct demo *d = (struct demo *)context;
    (void)button;
    ++d->presses;
    show_presses(d);
}

static void
on_slider(void *context, struct lh_ui_slider *slider, lh_u16_t value)
{
    struct demo *d = (struct demo *)context;
    (void)slider;
    lh_ui_progress_change_value(&d->progress, value);
}

/* -- building the scene ---------------------------------------------------------- */

static lh_math_rect_t
rect(int x, int y, int width, int height)
{
    lh_math_rect_t out;
    lh_math_rect_init(&out, (lh_s16_t)x, (lh_s16_t)y, (lh_u16_t)width, (lh_u16_t)height);
    return out;
}

static void
style(lh_ui_style_t *s, lh_u32_t text, lh_u32_t background, lh_u32_t focused_background,
      lh_ui_text_align_t align)
{
    lh_ui_style_init(s);
    lh_ui_style_set_colors(s, LH_UI_STYLE_STATE_NORMAL, text, background);
    lh_ui_style_set_colors(s, LH_UI_STYLE_STATE_FOCUSED, text, focused_background);
    lh_ui_style_set_text(s, 0U, align);
    lh_ui_style_set_padding(s, 2U, 8U, 2U, 8U);
}

static void
add(struct demo *d, lh_ui_object_t *object)
{
    lh_ui_object_try_add_child(lh_ui_panel_get_object_mut(&d->panel), object);
}

/* What stretches with the window: the panel fills it, the title, the hint, the field
   and the progress bar run to its right edge, the paint time sits in its bottom right
   corner. The rest keeps its place. */
static void
layout(struct demo *d)
{
    const int right = d->width - 24;
    lh_math_rect_t r;

    r = rect(0, 0, d->width, d->height);
    lh_ui_object_set_bounds(lh_ui_panel_get_object_mut(&d->panel), &r);
    r = rect(24, 20, right - 24, 30);
    lh_ui_object_set_bounds(lh_ui_label_get_object_mut(&d->title), &r);
    r = rect(24, 52, right - 24, 24);
    lh_ui_object_set_bounds(lh_ui_label_get_object_mut(&d->hint), &r);
    r = rect(340, 210, right - 340 > 40 ? right - 340 : 40, 12);
    lh_ui_object_set_bounds(lh_ui_progress_get_object_mut(&d->progress), &r);
    r = rect(24, 252, right - 24 > 120 ? right - 24 : 120, 32);
    lh_ui_object_set_bounds(lh_ui_text_field_get_object_mut(&d->field), &r);
    r = rect(right - 176, d->height - 40, 176, 24);
    lh_ui_object_set_bounds(lh_ui_label_get_object_mut(&d->timing), &r);
}

static lh_bool_t
build(struct demo *d)
{
    lh_math_rect_t r;
    static const char title[] = "lh/ui — программный отрисовщик";
    static const char hint[] = "Tab — фокус, Enter — нажать, стрелки — ползунок";

    style(&d->panel_style, 0xE8ECF0FFU, 0x1E2329FFU, 0x1E2329FFU, LH_UI_TEXT_ALIGN_LEFT);
    style(&d->title_style, 0xFFFFFFFFU, 0x00000000U, 0x00000000U, LH_UI_TEXT_ALIGN_LEFT);
    style(&d->text_style, 0xB8C0C8FFU, 0x00000000U, 0x00000000U, LH_UI_TEXT_ALIGN_LEFT);
    style(&d->button_style, 0xFFFFFFFFU, 0x2F6FB0FFU, 0x4A8FD8FFU, LH_UI_TEXT_ALIGN_CENTER);
    lh_ui_style_set_border(&d->button_style, 1U, 0x7FB0E8FFU);
    style(&d->field_style, 0x10141AFFU, 0xD8DEE4FFU, 0xFFFFFFFFU, LH_UI_TEXT_ALIGN_LEFT);
    style(&d->bar_style, 0x4A8FD8FFU, 0x2A3038FFU, 0x2A3038FFU, LH_UI_TEXT_ALIGN_LEFT);
    /* The bar fills its whole box: no padding between its edge and the fill. */
    lh_ui_style_set_padding(&d->bar_style, 0U, 0U, 0U, 0U);
    /* In focus, the checkbox gets a face and the slider a lighter track and a white
       thumb, so Tab shows where it is the way it does on the button and the field. */
    style(&d->check_style, 0xB8C0C8FFU, 0x00000000U, 0x2E3A48FFU, LH_UI_TEXT_ALIGN_LEFT);
    lh_ui_style_set_colors(&d->check_style, LH_UI_STYLE_STATE_FOCUSED, 0xFFFFFFFFU, 0x2E3A48FFU);
    /* The slider's box draws nothing; its track (a darker bar, filled up to the
       value) and its thumb are parts with styles of their own. */
    lh_ui_style_init(&d->slider_style);
    lh_ui_style_init(&d->track_style);
    lh_ui_style_set_colors(&d->track_style, LH_UI_STYLE_STATE_NORMAL, 0x4A8FD8FFU, 0x2A3038FFU);
    lh_ui_style_set_colors(&d->track_style, LH_UI_STYLE_STATE_FOCUSED, 0xFFFFFFFFU, 0x46566AFFU);
    lh_ui_style_init(&d->thumb_style);
    lh_ui_style_set_colors(&d->thumb_style, LH_UI_STYLE_STATE_NORMAL, 0U, 0x4A8FD8FFU);
    lh_ui_style_set_colors(&d->thumb_style, LH_UI_STYLE_STATE_FOCUSED, 0U, 0xFFFFFFFFU);

    r = rect(0, 0, DEMO_WIDTH, DEMO_HEIGHT);
    lh_ui_panel_init(&d->panel, &r);
    /* The panel is a box like the rest: its face is its style's background. */
    lh_ui_object_change_style(lh_ui_panel_get_object_mut(&d->panel), &d->panel_style);

    r = rect(24, 20, 592, 30);
    lh_ui_label_init(&d->title, &r, title, (lh_u16_t)(sizeof title - 1U), &d->title_style);
    add(d, lh_ui_label_get_object_mut(&d->title));
    r = rect(24, 52, 592, 24);
    lh_ui_label_init(&d->hint, &r, hint, (lh_u16_t)(sizeof hint - 1U), &d->text_style);
    add(d, lh_ui_label_get_object_mut(&d->hint));

    r = rect(24, 100, 160, 36);
    lh_ui_button_init(&d->button, &r, "Нажми меня", (lh_u16_t)strlen("Нажми меня"),
                      &d->button_style);
    lh_ui_button_set_activate(&d->button, on_button, d);
    add(d, lh_ui_button_get_object_mut(&d->button));
    r = rect(200, 106, 240, 24);
    lh_ui_label_init(&d->counter, &r, "", 0U, &d->text_style);
    add(d, lh_ui_label_get_object_mut(&d->counter));
    show_presses(d);

    r = rect(24, 156, 300, 28);
    lh_ui_checkbox_init(&d->checkbox, &r, "Флажок", (lh_u16_t)strlen("Флажок"), &d->check_style);
    add(d, lh_ui_checkbox_get_object_mut(&d->checkbox));

    r = rect(24, 204, 300, 24);
    lh_ui_slider_init(&d->slider, &r, &d->slider_style);
    lh_ui_slider_set_track_style(&d->slider, &d->track_style);
    lh_ui_slider_set_thumb_style(&d->slider, &d->thumb_style);
    lh_ui_slider_set_range(&d->slider, 0U, 100U);
    lh_ui_slider_set_step_v(&d->slider, 5U);
    lh_ui_slider_change_value(&d->slider, 40U);
    lh_ui_slider_bind_changed(&d->slider, on_slider, d);
    add(d, lh_ui_slider_get_object_mut(&d->slider));
    r = rect(340, 210, 276, 12);
    lh_ui_progress_init(&d->progress, &r, &d->bar_style);
    lh_ui_progress_set_range(&d->progress, 0U, 100U);
    lh_ui_progress_change_value(&d->progress, 40U);
    add(d, lh_ui_progress_get_object_mut(&d->progress));

    r = rect(24, 252, 400, 32);
    if (!lh_ui_text_field_try_init(&d->field, &r, d->field_text, (lh_u16_t)sizeof d->field_text,
                                   &d->field_style))
    {
        return lh_bool_false;
    }
    lh_ui_text_field_try_set_text(&d->field, "Привет, lh!", (lh_u16_t)strlen("Привет, lh!"));
    add(d, lh_ui_text_field_get_object_mut(&d->field));

    r = rect(440, 360, 176, 24);
    lh_ui_label_init(&d->timing, &r, "", 0U, &d->text_style);
    add(d, lh_ui_label_get_object_mut(&d->timing));

    d->width = DEMO_WIDTH;
    d->height = DEMO_HEIGHT;
    layout(d);
    lh_ui_scene_init(&d->scene, lh_ui_panel_get_object_mut(&d->panel));
    r = rect(0, 0, DEMO_WIDTH, DEMO_HEIGHT);
    lh_ui_damage_init(&d->damage, d->damage_rects,
                      (lh_u8_t)(sizeof d->damage_rects / sizeof d->damage_rects[0]), &r);
    lh_ui_scene_set_damage(&d->scene, &d->damage);
    lh_ui_scene_try_set_focus(&d->scene, lh_ui_button_get_object_mut(&d->button));
    return lh_bool_true;
}

/* -- the pixels the painter draws into -------------------------------------------- */

/* The damage journal over the current size, and the whole scene marked for the next
   paint. */
static void
reset_damage(struct demo *d)
{
    lh_math_rect_t all = rect(0, 0, d->width, d->height);

    lh_ui_damage_init(&d->damage, d->damage_rects,
                      (lh_u8_t)(sizeof d->damage_rects / sizeof d->damage_rects[0]), &all);
    d->painted_once = lh_bool_false;
}

/* The painter over the window's pixels. The backend keeps them from one paint to the
   next; new ones (another pointer or size) hold nothing yet, so the whole scene is
   drawn into them. */
static void
use_pixels(struct demo *d, const lh_pixel_buffer_t *pixels)
{
    lh_u32_t *at = lh_pixel_buffer_get_pixels_mut(pixels);
    int width = lh_pixel_buffer_get_width(pixels);
    int height = lh_pixel_buffer_get_height(pixels);

    if (at == d->pixels && width == d->pixels_width && height == d->pixels_height)
    {
        return;
    }
    d->pixels = at;
    d->pixels_width = width;
    d->pixels_height = height;
    lh_ui_painter_soft_init(&d->soft, at, (lh_u16_t)width, (lh_u16_t)height,
                            (lh_u16_t)lh_pixel_buffer_get_stride(pixels));
    d->fonts[0] = &lh_font_roboto;
    lh_ui_painter_soft_set_fonts(&d->soft, d->fonts, 1U);
    lh_ui_painter_soft_bind(&d->soft, &d->painter);
    d->painted_once = lh_bool_false;
}

/* -- window callbacks ------------------------------------------------------------ */

static void
ask_paint(struct demo *d, lh_os_window_t *window)
{
    if (!lh_ui_damage_is_empty(&d->damage))
    {
        lh_os_window_invalidate(window);
    }
}

static lh_void
on_paint(lh_os_window_t *window, lh_ptr context)
{
    struct demo *d = (struct demo *)context;
    const lh_pixel_buffer_t *pixels = lh_os_window_get_paint_pixels(window);
    lh_math_rect_t viewport;
    lh_u64_t start;

    if (lh_pixel_buffer_is_empty(pixels))
    {
        return;
    }
    use_pixels(d, pixels);
    viewport = rect(0, 0, lh_pixel_buffer_get_width(pixels), lh_pixel_buffer_get_height(pixels));
    lh_ui_scene_layout(&d->scene);
    start = lh_os_tick_us();
    if (!d->painted_once)
    {
        lh_ui_scene_paint(&d->scene, &d->painter, &viewport);
        d->painted_once = lh_bool_true;
    }
    else
    {
        lh_ui_scene_paint_damage(&d->scene, &d->painter, &viewport, &d->damage);
    }
    d->last_paint_us = (lh_u32_t)(lh_os_tick_us() - start);
    lh_ui_damage_clear(&d->damage);
}

static lh_void
on_tick(lh_os_window_t *window, lh_ptr context)
{
    struct demo *d = (struct demo *)context;
    static lh_u32_t shown = 0xFFFFFFFFU;

    /* The paint time is shown on the next tick rather than in the paint itself, so
       showing it does not keep asking for another paint. */
    if (d->last_paint_us != shown)
    {
        shown = d->last_paint_us;
        show_timing(d);
    }
    ask_paint(d, window);
}

static lh_s16_t
pixel(lh_input_coord_t coord)
{
    return (lh_s16_t)(coord / LH_INPUT_COORD_ONE);
}

static lh_void
on_input(lh_self_ptr self, const lh_input_event_ptr event)
{
    lh_os_window_t *window = (lh_os_window_t *)self;
    struct demo *d = &g_demo;
    lh_ui_input_t input;
    lh_u8_t action = 0U;
    lh_u8_t text_action = LH_UI_TEXT_ACTION_NONE;

    switch (lh_input_event_get_kind(event))
    {
    case lh_input_kind_pointer_down:
    case lh_input_kind_pointer_up:
    case lh_input_kind_pointer_move:
    case lh_input_kind_pointer_cancel:
    {
        lh_input_kind_t kind = lh_input_event_get_kind(event);
        lh_ui_pointer_action_t pointer = kind == lh_input_kind_pointer_down ? LH_UI_POINTER_DOWN
                                         : kind == lh_input_kind_pointer_up ? LH_UI_POINTER_UP
                                         : kind == lh_input_kind_pointer_move
                                             ? LH_UI_POINTER_MOVE
                                             : LH_UI_POINTER_CANCEL;
        lh_ui_scene_try_pointer_event(&d->scene, (lh_u8_t)lh_input_event_get_pointer(event),
                                      pointer, pixel(lh_input_event_get_x(event)),
                                      pixel(lh_input_event_get_y(event)));
        break;
    }
    case lh_input_kind_text:
        lh_ui_scene_try_text_input(&d->scene, lh_input_event_get_code(event));
        break;
    case lh_input_kind_key_down:
        switch (lh_input_event_get_key(event))
        {
        case lh_key_tab:
            action = lh_input_event_has_mods(event, LH_INPUT_MODS_SHIFT) ? LH_UI_INPUT_PREVIOUS
                                                                         : LH_UI_INPUT_NEXT;
            break;
        case lh_key_enter:
            action = LH_UI_INPUT_ACCEPT;
            break;
        case lh_key_escape:
            action = LH_UI_INPUT_CANCEL;
            break;
        case lh_key_up:
            action = LH_UI_INPUT_UP;
            break;
        case lh_key_down:
            action = LH_UI_INPUT_DOWN;
            break;
        case lh_key_left:
            text_action = LH_UI_TEXT_ACTION_LEFT;
            action = LH_UI_INPUT_LEFT;
            break;
        case lh_key_right:
            text_action = LH_UI_TEXT_ACTION_RIGHT;
            action = LH_UI_INPUT_RIGHT;
            break;
        case lh_key_backspace:
            text_action = LH_UI_TEXT_ACTION_BACKSPACE;
            break;
        case lh_key_delete:
            text_action = LH_UI_TEXT_ACTION_DELETE;
            break;
        case lh_key_home:
            text_action = LH_UI_TEXT_ACTION_HOME;
            break;
        case lh_key_end:
            text_action = LH_UI_TEXT_ACTION_END;
            break;
        default:
            break;
        }
        /* The focused text field takes the editing keys first; what it does not take
           goes to the scene as navigation. */
        if (text_action == LH_UI_TEXT_ACTION_NONE ||
            !lh_ui_scene_try_text_action(&d->scene, text_action))
        {
            if (action != 0U)
            {
                lh_ui_input_init(&input);
                lh_ui_input_set_pressed(&input, action);
                lh_ui_scene_update(&d->scene, &input);
            }
        }
        break;
    default:
        break;
    }
    ask_paint(d, window);
}

static lh_void
on_resize(lh_os_window_t *window, int width, int height, lh_ptr context)
{
    struct demo *d = (struct demo *)context;

    /* A minimised window reports 0 by 0: keep what there is until it comes back. */
    if (width <= 0 || height <= 0 || (width == d->width && height == d->height))
    {
        return;
    }
    d->width = width;
    d->height = height;
    layout(d);
    reset_damage(d);
    lh_os_window_invalidate(window);
}

static lh_void
on_close(lh_os_window_t *window, lh_os_window_close_reason_t reason, lh_ptr context)
{
    (void)reason;
    (void)context;
    lh_os_app_quit(lh_os_window_get_app(window));
}

int
main(void)
{
    static lh_os_app_backend_t loop;
    static lh_os_window_backend_t windows;
    lh_os_app_t app;
    lh_os_window_t window;

    lh_memory_allocator_init(lh_runtime_allocator_get_mut(), host_alloc, host_free);
    lh_runtime_terminate_handler_init(lh_runtime_terminate_get_mut(), host_abort, lh_null);

    if (!build(&g_demo))
    {
        return 1;
    }
    reset_damage(&g_demo);

    lh_os_app_init(&app);
    lh_os_app_backend_system_init(&loop);
    lh_os_window_backend_system_init(&windows);
    lh_os_app_install_backend(&app, &loop, lh_null);
    lh_os_app_install_window_backend(&app, &windows, lh_null);
    lh_os_window_init(&window);
    lh_os_window_set_on_paint(&window, on_paint, &g_demo);
    lh_os_window_set_on_close(&window, on_close, &g_demo);
    lh_os_window_set_on_resize(&window, on_resize, &g_demo);
    lh_os_window_set_on_input(&window, on_input, &window);
    lh_os_window_set_on_tick(&window, on_tick, &g_demo, 250U);
    if (!lh_os_window_open(&app, &window, "lh/ui demo", DEMO_WIDTH, DEMO_HEIGHT))
    {
        return 1;
    }
    lh_os_app_run(&app);
    lh_os_window_deinit(&window);
    lh_os_app_deinit(&app);
    return 0;
}
