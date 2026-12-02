/** @file window.c @brief Titled, framed UI container. */

#include <lh/ui/code.h>

#include <lh/ui/window.h>

#include <lh/ui/scene.h>

#if defined(LH_UI_CODE_BANKED)
typedef struct lh_ui_window_paint_call
{
    const lh_ui_object_t *object;
    lh_ui_painter_t *painter;
    const lh_ui_rect_t *bounds;
    lh_bool_t focused;
} lh_ui_window_paint_call_t;

static lh_ui_window_paint_call_t lh_ui_window_paint_call;
static void
lh_ui_window_paint_banked(void);

typedef struct lh_ui_window_fill_call
{
    lh_ui_painter_t *painter;
    lh_s32_t x;
    lh_s32_t y;
    lh_s32_t width;
    lh_s32_t height;
    lh_u32_t rgba;
} lh_ui_window_fill_call_t;

static lh_ui_window_fill_call_t lh_ui_window_fill_call;
static void
lh_ui_window_fill_banked(void);
#endif

static lh_bool_t
lh_ui_window_pointer(lh_ui_scene_t *scene, lh_ui_object_t *object, lh_ui_object_t *target,
                     lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y);
static lh_bool_t
lh_ui_window_pointer_intercept(lh_ui_scene_t *scene, lh_ui_object_t *object, lh_ui_object_t *target,
                               lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x,
                               lh_s16_t y);
static lh_bool_t
lh_ui_window_resizable_pointer(lh_ui_scene_t *scene, lh_ui_object_t *object, lh_ui_object_t *target,
                               lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x,
                               lh_s16_t y);
static lh_bool_t
lh_ui_window_resizable_pointer_intercept(lh_ui_scene_t *scene, lh_ui_object_t *object,
                                         lh_ui_object_t *target, lh_u8_t pointer_id,
                                         lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y);

#define LH_UI_WINDOW_RESIZE_HANDLE_SIZE 8
#define LH_UI_WINDOW_CLOSE_CONTROL_SIZE 8

static lh_bool_t
lh_ui_window_try_get_close_bounds(lh_ui_scene_t *scene, lh_ui_window_t *self, lh_ui_rect_t *bounds);
static lh_bool_t
lh_ui_window_close_pointer(lh_ui_scene_t *scene, lh_ui_window_t *self, lh_u8_t pointer_id,
                           lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y);
static lh_bool_t
lh_ui_window_close_pointer_route(lh_ui_scene_t *scene, lh_ui_object_t *object,
                                 lh_ui_object_t *target, lh_u8_t pointer_id,
                                 lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y);
static lh_bool_t
lh_ui_window_close_pointer_intercept(lh_ui_scene_t *scene, lh_ui_object_t *object,
                                     lh_ui_object_t *target, lh_u8_t pointer_id,
                                     lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y);

void
lh_ui_window_arrange(lh_ui_object_t *object)
{
    lh_ui_window_t *self = (lh_ui_window_t *)object;
    const lh_ui_rect_t *bounds = lh_ui_object_get_bounds(object);
    const lh_ui_object_t *child;
    const lh_ui_layout_constraints_t *constraints;
    lh_ui_rect_t child_bounds;
    lh_u16_t padding_top, padding_right, padding_left;
    lh_u16_t minimum_width, maximum_width, minimum_height, maximum_height;
    lh_u16_t width, height;
    lh_s32_t content_width, cursor, child_x;

    padding_top = lh_ui_window_add_padding(
        (lh_u16_t)(self->border_width + self->title_height + (self->title_height != 0)),
        self->content_padding_top);
    padding_right = lh_ui_window_add_padding(self->border_width, self->content_padding_right);
    padding_left = lh_ui_window_add_padding(self->border_width, self->content_padding_left);
    content_width = (lh_s32_t)lh_ui_rect_get_width(bounds) - padding_left - padding_right;
    if (content_width < 0)
    {
        content_width = 0;
    }
    cursor = padding_top;
    child_x = padding_left > 32767u ? 32767L : padding_left;

    for (child = lh_ui_object_get_first_child(object); child != lh_null;
         child = lh_ui_object_get_next_sibling(child))
    {
        if (lh_ui_object_is_collapsed(child))
        {
            continue;
        }
        constraints = lh_ui_object_get_layout_constraints(child);
        minimum_width =
            constraints == lh_null ? 0 : lh_ui_layout_constraints_get_minimum_width(constraints);
        maximum_width = constraints == lh_null
                            ? 65535u
                            : lh_ui_layout_constraints_get_maximum_width(constraints);
        minimum_height =
            constraints == lh_null ? 0 : lh_ui_layout_constraints_get_minimum_height(constraints);
        maximum_height = constraints == lh_null
                             ? 65535u
                             : lh_ui_layout_constraints_get_maximum_height(constraints);
        if (maximum_width < minimum_width)
        {
            maximum_width = minimum_width;
        }
        if (maximum_height < minimum_height)
        {
            maximum_height = minimum_height;
        }

        width = (lh_u16_t)content_width;
        if (width < minimum_width)
        {
            width = minimum_width;
        }
        if (width > maximum_width)
        {
            width = maximum_width;
        }
        height = lh_ui_object_get_preferred_height(child);
        if (height < minimum_height)
        {
            height = minimum_height;
        }
        if (height > maximum_height)
        {
            height = maximum_height;
        }
        if (cursor > 32767)
        {
            cursor = 32767;
        }
        lh_ui_rect_set(&child_bounds, (lh_s16_t)child_x, (lh_s16_t)cursor, width, height);
        lh_ui_object_set_layout_bounds((lh_ui_object_t *)child, &child_bounds);
        cursor += (lh_s32_t)height + self->gap;
    }
}

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_BANK_2_NOINLINE
static void
lh_ui_window_fill_impl(lh_ui_painter_t *painter, lh_s32_t x, lh_s32_t y, lh_s32_t width,
                       lh_s32_t height, lh_u32_t rgba)
#else
void
lh_ui_window_fill(lh_ui_painter_t *painter, lh_s32_t x, lh_s32_t y, lh_s32_t width, lh_s32_t height,
                  lh_u32_t rgba)
#endif
{
    lh_ui_rect_t bounds;
    if (width <= 0 || height <= 0)
    {
        return;
    }
    if (x > 32767 || y > 32767 || x + width <= -32768 || y + height <= -32768)
    {
        return;
    }
    if (x < -32768)
    {
        width -= -32768 - x;
        x = -32768;
    }
    if (y < -32768)
    {
        height -= -32768 - y;
        y = -32768;
    }
    if (x + width > 32768)
    {
        width = 32768 - x;
    }
    if (y + height > 32768)
    {
        height = 32768 - y;
    }
    if (width <= 0 || height <= 0)
    {
        return;
    }
    lh_ui_rect_set(&bounds, (lh_s16_t)x, (lh_s16_t)y, (lh_u16_t)width, (lh_u16_t)height);
    lh_ui_painter_fill_rect(painter, &bounds, rgba);
}

#if defined(LH_UI_CODE_BANKED)
static void
lh_ui_window_fill_banked(void)
{
    lh_ui_window_fill_impl(lh_ui_window_fill_call.painter, lh_ui_window_fill_call.x,
                           lh_ui_window_fill_call.y, lh_ui_window_fill_call.width,
                           lh_ui_window_fill_call.height, lh_ui_window_fill_call.rgba);
}

void
lh_ui_window_fill(lh_ui_painter_t *painter, lh_s32_t x, lh_s32_t y, lh_s32_t width, lh_s32_t height,
                  lh_u32_t rgba)
{
    lh_ui_window_fill_call.painter = painter;
    lh_ui_window_fill_call.x = x;
    lh_ui_window_fill_call.y = y;
    lh_ui_window_fill_call.width = width;
    lh_ui_window_fill_call.height = height;
    lh_ui_window_fill_call.rgba = rgba;
    LH_UI_CALL_CODE_BANK(2, lh_ui_window_fill_banked);
}
#endif

#if defined(LH_UI_CODE_BANKED)
#    define LH_UI_WINDOW_PAINT_FILL lh_ui_window_fill_impl
#else
#    define LH_UI_WINDOW_PAINT_FILL lh_ui_window_fill
#endif

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_BANK_2_NOINLINE
static void
lh_ui_window_paint_impl(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                        const lh_ui_rect_t *bounds, lh_bool_t focused)
#else
void
lh_ui_window_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                   const lh_ui_rect_t *bounds, lh_bool_t focused)
#endif
{
    const lh_ui_window_t *self = (const lh_ui_window_t *)object;
    const lh_ui_style_t *style = lh_ui_object_get_style(object);
    lh_ui_style_state_t state = lh_ui_object_get_style_state(object, focused);
    lh_s32_t x = lh_ui_rect_get_x(bounds), y = lh_ui_rect_get_y(bounds);
    lh_s32_t width = lh_ui_rect_get_width(bounds), height = lh_ui_rect_get_height(bounds);
    lh_s32_t border = self->border_width;
    lh_s32_t inner_width, inner_height, separator_y;
    lh_ui_rect_t title_bounds;
    lh_ui_rect_t close_bounds;
    lh_s8_t shadow_x, shadow_y;
    lh_s32_t close_x, close_y;
    lh_u16_t title_text_width;
    lh_u8_t close_size;
    lh_u32_t background, foreground;
    lh_u32_t shadow_color;

    if (style == lh_null)
    {
        return;
    }
    lh_ui_style_get_colors(style, state, &foreground, &background);
    lh_ui_style_get_shadow(style, &shadow_x, &shadow_y, &shadow_color);
    lh_ui_painter_draw_shadow(painter, bounds, shadow_x, shadow_y, shadow_color);
    LH_UI_WINDOW_PAINT_FILL(painter, x, y, width, height, background);
    if (border > 0 && foreground != 0)
    {
        LH_UI_WINDOW_PAINT_FILL(painter, x, y, width, border, foreground);
        LH_UI_WINDOW_PAINT_FILL(painter, x, y + height - border, width, border, foreground);
        inner_height = height - 2 * border;
        LH_UI_WINDOW_PAINT_FILL(painter, x, y + border, border, inner_height, foreground);
        LH_UI_WINDOW_PAINT_FILL(painter, x + width - border, y + border, border, inner_height,
                                foreground);
    }
    separator_y = y + border + self->title_height;
    if (self->title_height != 0 && foreground != 0 && separator_y < y + height - border)
    {
        LH_UI_WINDOW_PAINT_FILL(painter, x + border, separator_y, width - 2 * border, 1,
                                foreground);
    }
    inner_width = width - 2 * border;
    if (inner_width < 0)
    {
        inner_width = 0;
    }
    if (self->title_height != 0 && height >= border + self->title_height)
    {
        if (x + border < -32768 || x + border > 32767 || y + border < -32768 || y + border > 32767)
        {
            return;
        }
        title_text_width = (lh_u16_t)inner_width;
        if (self->close_callback != lh_null)
        {
            close_size = self->title_height < LH_UI_WINDOW_CLOSE_CONTROL_SIZE
                             ? self->title_height
                             : LH_UI_WINDOW_CLOSE_CONTROL_SIZE;
            title_text_width =
                title_text_width > close_size ? (lh_u16_t)(title_text_width - close_size) : 0;
        }
        lh_ui_rect_set(&title_bounds, (lh_s16_t)(x + border), (lh_s16_t)(y + border),
                       title_text_width, self->title_height);
        lh_ui_painter_draw_text(painter, &title_bounds, lh_ui_window_get_title(self),
                                lh_ui_window_get_title_length(self), lh_ui_style_get_font(style),
                                foreground, lh_ui_style_get_align(style));
        if (self->close_callback != lh_null && width > 2 * border)
        {
            close_size = self->title_height < LH_UI_WINDOW_CLOSE_CONTROL_SIZE
                             ? self->title_height
                             : LH_UI_WINDOW_CLOSE_CONTROL_SIZE;
            if (close_size > width - 2 * border)
            {
                close_size = (lh_u8_t)(width - 2 * border);
            }
            close_x = x + width - border - close_size;
            close_y = y + border + (self->title_height - close_size) / 2;
            if (close_size != 0 && close_x >= -32768L && close_x <= 32767L && close_y >= -32768L &&
                close_y <= 32767L)
            {
                lh_ui_rect_set(&close_bounds, (lh_s16_t)close_x, (lh_s16_t)close_y, close_size,
                               close_size);
                lh_ui_painter_draw_text(painter, &close_bounds, "X", 1, lh_ui_style_get_font(style),
                                        foreground, LH_UI_TEXT_ALIGN_CENTER);
            }
        }
    }
    if (self->resizable && width >= LH_UI_WINDOW_RESIZE_HANDLE_SIZE &&
        height >= LH_UI_WINDOW_RESIZE_HANDLE_SIZE && foreground != 0)
    {
        LH_UI_WINDOW_PAINT_FILL(painter, x + width - 7, y + height - 3, 2, 2, foreground);
        LH_UI_WINDOW_PAINT_FILL(painter, x + width - 5, y + height - 5, 2, 2, foreground);
        LH_UI_WINDOW_PAINT_FILL(painter, x + width - 3, y + height - 7, 2, 2, foreground);
    }
}

#if defined(LH_UI_CODE_BANKED)
static void
lh_ui_window_paint_banked(void)
{
    lh_ui_window_paint_impl(lh_ui_window_paint_call.object, lh_ui_window_paint_call.painter,
                            lh_ui_window_paint_call.bounds, lh_ui_window_paint_call.focused);
}

void
lh_ui_window_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                   const lh_ui_rect_t *bounds, lh_bool_t focused)
{
    lh_ui_window_paint_call.object = object;
    lh_ui_window_paint_call.painter = painter;
    lh_ui_window_paint_call.bounds = bounds;
    lh_ui_window_paint_call.focused = focused;
    LH_UI_CALL_CODE_BANK(2, lh_ui_window_paint_banked);
}
#endif

static const lh_ui_object_class_t lh_ui_window_class = {lh_ui_window_paint,
                                                        lh_ui_window_arrange,
                                                        lh_null,
                                                        lh_null,
                                                        lh_ui_window_pointer,
                                                        lh_ui_window_pointer_intercept,
                                                        lh_null,
                                                        lh_null,
                                                        lh_null,
                                                        lh_null};
static const lh_ui_object_class_t lh_ui_window_resizable_class = {
    lh_ui_window_paint,
    lh_ui_window_arrange,
    lh_null,
    lh_null,
    lh_ui_window_resizable_pointer,
    lh_ui_window_resizable_pointer_intercept,
    lh_null,
    lh_null,
    lh_null,
    lh_null};
static const lh_ui_object_class_t lh_ui_window_close_class = {lh_ui_window_paint,
                                                              lh_ui_window_arrange,
                                                              lh_null,
                                                              lh_null,
                                                              lh_ui_window_close_pointer_route,
                                                              lh_ui_window_close_pointer_intercept,
                                                              lh_null,
                                                              lh_null,
                                                              lh_null,
                                                              lh_null};

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_BANK_0_NOINLINE
#endif
static lh_bool_t
lh_ui_window_try_start_resize(lh_ui_scene_t *scene, lh_ui_window_t *self, lh_u8_t pointer_id,
                              lh_s16_t x, lh_s16_t y)
{
    lh_ui_rect_t absolute;
    lh_ui_object_t *object = lh_ui_window_get_object(self);
    lh_u16_t width, height, handle_width, handle_height;
    lh_s32_t left, top, right, bottom;

    if (!self->resizable || !lh_ui_scene_try_get_absolute_bounds(scene, object, &absolute))
    {
        return lh_bool_false;
    }
    width = lh_ui_rect_get_width(&absolute);
    height = lh_ui_rect_get_height(&absolute);
    handle_width =
        width < LH_UI_WINDOW_RESIZE_HANDLE_SIZE ? width : LH_UI_WINDOW_RESIZE_HANDLE_SIZE;
    handle_height =
        height < LH_UI_WINDOW_RESIZE_HANDLE_SIZE ? height : LH_UI_WINDOW_RESIZE_HANDLE_SIZE;
    left = (lh_s32_t)lh_ui_rect_get_x(&absolute) + width - handle_width;
    top = (lh_s32_t)lh_ui_rect_get_y(&absolute) + height - handle_height;
    right = (lh_s32_t)lh_ui_rect_get_x(&absolute) + width;
    bottom = (lh_s32_t)lh_ui_rect_get_y(&absolute) + height;
    if (x < left || x >= right || y < top || y >= bottom)
    {
        return lh_bool_false;
    }

    self->resizing = lh_bool_true;
    self->resize_pointer_id = pointer_id;
    self->resize_pointer_x = x;
    self->resize_pointer_y = y;
    self->resize_start_width = width;
    self->resize_start_height = height;
    return lh_bool_true;
}

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_BANK_0_NOINLINE
#endif
static lh_bool_t
lh_ui_window_try_start_drag(lh_ui_scene_t *scene, lh_ui_window_t *self, lh_u8_t pointer_id,
                            lh_s16_t x, lh_s16_t y)
{
    lh_ui_rect_t absolute;
    lh_s32_t left, top, right, bottom;
    lh_ui_object_t *object = lh_ui_window_get_object(self);

    if (!self->draggable || self->title_height == 0 ||
        !lh_ui_scene_try_get_absolute_bounds(scene, object, &absolute))
    {
        return lh_bool_false;
    }
    left = (lh_s32_t)lh_ui_rect_get_x(&absolute) + self->border_width;
    top = (lh_s32_t)lh_ui_rect_get_y(&absolute) + self->border_width;
    right = (lh_s32_t)lh_ui_rect_get_x(&absolute) + lh_ui_rect_get_width(&absolute) -
            self->border_width;
    bottom = top + self->title_height;
    if (x < left || x >= right || y < top || y >= bottom)
    {
        return lh_bool_false;
    }

    self->dragging = lh_bool_true;
    self->drag_pointer_id = pointer_id;
    self->drag_pointer_x = x;
    self->drag_pointer_y = y;
    return lh_bool_true;
}

static lh_bool_t
lh_ui_window_try_get_close_bounds(lh_ui_scene_t *scene, lh_ui_window_t *self, lh_ui_rect_t *bounds)
{
    lh_ui_rect_t absolute;
    lh_s32_t x, y;
    lh_u16_t width, size;
    if (self->close_callback == lh_null || self->title_height == 0 || scene == lh_null)
    {
        return lh_bool_false;
    }
    if (!lh_ui_scene_try_get_absolute_bounds(scene, lh_ui_window_get_object(self), &absolute))
    {
        return lh_bool_false;
    }
    if (lh_ui_rect_get_height(&absolute) < (lh_u16_t)(self->border_width + self->title_height))
    {
        return lh_bool_false;
    }
    width = lh_ui_rect_get_width(&absolute);
    size = self->title_height < LH_UI_WINDOW_CLOSE_CONTROL_SIZE ? self->title_height
                                                                : LH_UI_WINDOW_CLOSE_CONTROL_SIZE;
    if (width <= (lh_u16_t)(self->border_width * 2u))
    {
        return lh_bool_false;
    }
    if (size > width - (lh_u16_t)(self->border_width * 2u))
    {
        size = (lh_u8_t)(width - (lh_u16_t)(self->border_width * 2u));
    }
    if (size == 0)
    {
        return lh_bool_false;
    }
    x = (lh_s32_t)lh_ui_rect_get_x(&absolute) + width - self->border_width - size;
    y = (lh_s32_t)lh_ui_rect_get_y(&absolute) + self->border_width +
        (self->title_height - size) / 2;
    if (x < -32768L || x > 32767L || y < -32768L || y > 32767L)
    {
        return lh_bool_false;
    }
    lh_ui_rect_set(bounds, (lh_s16_t)x, (lh_s16_t)y, size, size);
    return lh_bool_true;
}

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_BANK_0_NOINLINE
#endif
static lh_bool_t
lh_ui_window_close_pointer(lh_ui_scene_t *scene, lh_ui_window_t *self, lh_u8_t pointer_id,
                           lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y)
{
    if (action == LH_UI_POINTER_DOWN)
    {
        lh_ui_rect_t bounds;
        lh_s32_t dx, dy;
        if (!lh_ui_window_try_get_close_bounds(scene, self, &bounds))
        {
            return lh_bool_false;
        }
        dx = (lh_s32_t)x - lh_ui_rect_get_x(&bounds);
        dy = (lh_s32_t)y - lh_ui_rect_get_y(&bounds);
        if (dx < 0 || dy < 0 || dx >= lh_ui_rect_get_width(&bounds) ||
            dy >= lh_ui_rect_get_height(&bounds))
        {
            return lh_bool_false;
        }
        self->close_pressed = lh_bool_true;
        self->close_pointer_id = pointer_id;
        return lh_bool_true;
    }
    if (!self->close_pressed || self->close_pointer_id != pointer_id)
    {
        return lh_bool_false;
    }
    if (action == LH_UI_POINTER_MOVE)
    {
        return lh_bool_true;
    }
    if (action == LH_UI_POINTER_UP || action == LH_UI_POINTER_CANCEL)
    {
        lh_ui_window_close_cb callback = self->close_callback;
        void *context = self->close_context;
        lh_bool_t activate = lh_bool_false;
        if (action == LH_UI_POINTER_UP)
        {
            lh_ui_rect_t bounds;
            if (lh_ui_window_try_get_close_bounds(scene, self, &bounds))
            {
                lh_s32_t dx = (lh_s32_t)x - lh_ui_rect_get_x(&bounds);
                lh_s32_t dy = (lh_s32_t)y - lh_ui_rect_get_y(&bounds);
                activate = (lh_bool_t)(dx >= 0 && dy >= 0 && dx < lh_ui_rect_get_width(&bounds) &&
                                       dy < lh_ui_rect_get_height(&bounds));
            }
        }
        self->close_pressed = lh_bool_false;
        if (activate && callback != lh_null)
        {
            callback(scene, self, context);
        }
        return lh_bool_true;
    }
    return lh_bool_true;
}

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_BANK_0_NOINLINE
#endif
static lh_bool_t
lh_ui_window_pointer(lh_ui_scene_t *scene, lh_ui_object_t *object, lh_ui_object_t *target,
                     lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y)
{
    lh_ui_window_t *self = (lh_ui_window_t *)object;
    (void)target;

    if (action == LH_UI_POINTER_DOWN)
    {
        return lh_ui_window_try_start_drag(scene, self, pointer_id, x, y);
    }
    if (!self->dragging || self->drag_pointer_id != pointer_id)
    {
        return lh_bool_false;
    }
    if (action == LH_UI_POINTER_MOVE)
    {
        const lh_ui_rect_t *current = lh_ui_object_get_bounds(object);
        lh_ui_rect_t moved;
        lh_s32_t next_x = (lh_s32_t)lh_ui_rect_get_x(current) + x - self->drag_pointer_x;
        lh_s32_t next_y = (lh_s32_t)lh_ui_rect_get_y(current) + y - self->drag_pointer_y;
        if (next_x < -32768L)
        {
            next_x = -32768L;
        }
        if (next_x > 32767L)
        {
            next_x = 32767L;
        }
        if (next_y < -32768L)
        {
            next_y = -32768L;
        }
        if (next_y > 32767L)
        {
            next_y = 32767L;
        }
        lh_ui_rect_set(&moved, (lh_s16_t)next_x, (lh_s16_t)next_y, lh_ui_rect_get_width(current),
                       lh_ui_rect_get_height(current));
        lh_ui_object_set_layout_bounds(object, &moved);
        self->drag_pointer_x = x;
        self->drag_pointer_y = y;
        return lh_bool_true;
    }
    if (action == LH_UI_POINTER_UP || action == LH_UI_POINTER_CANCEL)
    {
        self->dragging = lh_bool_false;
        return lh_bool_true;
    }
    return lh_bool_false;
}

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_BANK_0_NOINLINE
#endif
static lh_bool_t
lh_ui_window_close_pointer_route(lh_ui_scene_t *scene, lh_ui_object_t *object,
                                 lh_ui_object_t *target, lh_u8_t pointer_id,
                                 lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y)
{
    lh_ui_window_t *self = (lh_ui_window_t *)object;
    if (lh_ui_window_close_pointer(scene, self, pointer_id, action, x, y))
    {
        return lh_bool_true;
    }
    if (self->resizable)
    {
        return lh_ui_window_resizable_pointer(scene, object, target, pointer_id, action, x, y);
    }
    return lh_ui_window_pointer(scene, object, target, pointer_id, action, x, y);
}

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_BANK_0_NOINLINE
#endif
static lh_bool_t
lh_ui_window_close_pointer_intercept(lh_ui_scene_t *scene, lh_ui_object_t *object,
                                     lh_ui_object_t *target, lh_u8_t pointer_id,
                                     lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y)
{
    return lh_ui_window_close_pointer_route(scene, object, target, pointer_id, action, x, y);
}

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_BANK_0_NOINLINE
#endif
static lh_bool_t
lh_ui_window_pointer_intercept(lh_ui_scene_t *scene, lh_ui_object_t *object, lh_ui_object_t *target,
                               lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x,
                               lh_s16_t y)
{
    return lh_ui_window_pointer(scene, object, target, pointer_id, action, x, y);
}

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_BANK_0_NOINLINE
#endif
static lh_bool_t
lh_ui_window_resizable_pointer(lh_ui_scene_t *scene, lh_ui_object_t *object, lh_ui_object_t *target,
                               lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x,
                               lh_s16_t y)
{
    lh_ui_window_t *self = (lh_ui_window_t *)object;
    if (action == LH_UI_POINTER_DOWN &&
        lh_ui_window_try_start_resize(scene, self, pointer_id, x, y))
    {
        return lh_bool_true;
    }
    if (self->resizing && self->resize_pointer_id == pointer_id)
    {
        if (action == LH_UI_POINTER_MOVE)
        {
            const lh_ui_rect_t *current = lh_ui_object_get_bounds(object);
            lh_ui_rect_t resized;
            lh_s32_t width = (lh_s32_t)self->resize_start_width + x - self->resize_pointer_x;
            lh_s32_t height = (lh_s32_t)self->resize_start_height + y - self->resize_pointer_y;
            if (width < self->resize_minimum_width)
            {
                width = self->resize_minimum_width;
            }
            if (height < self->resize_minimum_height)
            {
                height = self->resize_minimum_height;
            }
            if (width > 65535L)
            {
                width = 65535L;
            }
            if (height > 65535L)
            {
                height = 65535L;
            }
            lh_ui_rect_set(&resized, lh_ui_rect_get_x(current), lh_ui_rect_get_y(current),
                           (lh_u16_t)width, (lh_u16_t)height);
            lh_ui_object_set_bounds(object, &resized);
            lh_ui_scene_layout(scene);
            return lh_bool_true;
        }
        if (action == LH_UI_POINTER_UP || action == LH_UI_POINTER_CANCEL)
        {
            self->resizing = lh_bool_false;
            return lh_bool_true;
        }
    }
    return lh_ui_window_pointer(scene, object, target, pointer_id, action, x, y);
}

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_BANK_0_NOINLINE
#endif
static lh_bool_t
lh_ui_window_resizable_pointer_intercept(lh_ui_scene_t *scene, lh_ui_object_t *object,
                                         lh_ui_object_t *target, lh_u8_t pointer_id,
                                         lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y)
{
    return lh_ui_window_resizable_pointer(scene, object, target, pointer_id, action, x, y);
}

lh_u16_t
lh_ui_window_add_padding(lh_u16_t base, lh_u16_t extra)
{
    lh_u32_t total = (lh_u32_t)base + extra;
    return total > 65535u ? 65535u : (lh_u16_t)total;
}

lh_ui_object_t *
lh_ui_window_get_object(lh_ui_window_t *self)
{
    return &self->object;
}

const lh_ui_object_t *
lh_ui_window_get_object_const(const lh_ui_window_t *self)
{
    return &self->object;
}

const char *
lh_ui_window_get_title(const lh_ui_window_t *self)
{
    return self->title;
}

lh_u16_t
lh_ui_window_get_title_length(const lh_ui_window_t *self)
{
    return self->title_length;
}

lh_bool_t
lh_ui_window_is_draggable(const lh_ui_window_t *self)
{
    return self->draggable;
}

lh_bool_t
lh_ui_window_is_resizable(const lh_ui_window_t *self)
{
    return self->resizable;
}

lh_bool_t
lh_ui_window_is_resizing(const lh_ui_window_t *self)
{
    return self->resizing;
}

void
lh_ui_window_set_close_callback(lh_ui_window_t *self, lh_ui_window_close_cb callback, void *context)
{
    if (self->close_callback == callback && self->close_context == context)
    {
        return;
    }
    self->close_callback = callback;
    self->close_context = callback == lh_null ? lh_null : context;
    self->close_pressed = lh_bool_false;
    lh_ui_object_set_class(lh_ui_window_get_object(self),
                           callback == lh_null ? (self->resizable ? &lh_ui_window_resizable_class
                                                                  : &lh_ui_window_class)
                                               : &lh_ui_window_close_class);
    lh_ui_object_invalidate(lh_ui_window_get_object(self));
}

lh_u16_t
lh_ui_window_get_resize_minimum_width(const lh_ui_window_t *self)
{
    return self->resize_minimum_width;
}

lh_u16_t
lh_ui_window_get_resize_minimum_height(const lh_ui_window_t *self)
{
    return self->resize_minimum_height;
}

void
lh_ui_window_set_resize_minimum_size(lh_ui_window_t *self, lh_u16_t width, lh_u16_t height)
{
    self->resize_minimum_width = width == 0 ? 1 : width;
    self->resize_minimum_height = height == 0 ? 1 : height;
}

void
lh_ui_window_set_resizable(lh_ui_window_t *self, lh_bool_t resizable)
{
    lh_bool_t next = resizable ? lh_bool_true : lh_bool_false;
    if (self->resizable == next)
    {
        return;
    }
    self->resizable = next;
    if (!self->resizable)
    {
        self->resizing = lh_bool_false;
    }
    lh_ui_object_set_class(
        lh_ui_window_get_object(self),
        self->close_callback != lh_null
            ? &lh_ui_window_close_class
            : (self->resizable ? &lh_ui_window_resizable_class : &lh_ui_window_class));
    lh_ui_object_invalidate(lh_ui_window_get_object(self));
}

void
lh_ui_window_set_draggable(lh_ui_window_t *self, lh_bool_t draggable)
{
    self->draggable = draggable ? lh_bool_true : lh_bool_false;
    if (!self->draggable)
    {
        self->dragging = lh_bool_false;
    }
}

void
lh_ui_window_init(lh_ui_window_t *self, const lh_ui_rect_t *bounds, const char *title,
                  lh_u16_t title_length, const lh_ui_style_t *style, lh_u8_t border_width,
                  lh_u8_t title_height, lh_u16_t gap)
{
    lh_ui_object_init(&self->object, bounds);
    lh_ui_object_set_class(&self->object, &lh_ui_window_class);
    lh_ui_object_set_style(lh_ui_window_get_object(self), style);
    lh_ui_object_set_style_shadow_enabled(lh_ui_window_get_object(self), lh_bool_true);
    self->border_width = border_width;
    self->title_height = title_height;
    self->content_padding_top = 0;
    self->content_padding_right = 0;
    self->content_padding_bottom = 0;
    self->content_padding_left = 0;
    self->drag_pointer_id = 0;
    self->drag_pointer_x = 0;
    self->drag_pointer_y = 0;
    self->resize_pointer_id = 0;
    self->resize_pointer_x = 0;
    self->resize_pointer_y = 0;
    self->resize_start_width = 0;
    self->resize_start_height = 0;
    self->resize_minimum_width = 1;
    self->resize_minimum_height = 1;
    self->draggable = lh_bool_true;
    self->dragging = lh_bool_false;
    self->resizable = lh_bool_false;
    self->resizing = lh_bool_false;
    self->close_callback = lh_null;
    self->close_context = lh_null;
    self->close_pointer_id = 0;
    self->close_pressed = lh_bool_false;
    self->title = lh_null;
    self->title_length = 0;
    self->gap = gap;
    lh_ui_window_set_title(self, title, title_length);
}

void
lh_ui_window_set_title(lh_ui_window_t *self, const char *title, lh_u16_t length)
{
    if (self->title == title && self->title_length == length)
    {
        return;
    }
    self->title = title;
    self->title_length = length;
    lh_ui_object_invalidate(lh_ui_window_get_object(self));
}

void
lh_ui_window_set_gap(lh_ui_window_t *self, lh_u16_t gap)
{
    if (self->gap == gap)
    {
        return;
    }
    self->gap = gap;
    lh_ui_object_invalidate_layout(&self->object);
    lh_ui_object_invalidate(&self->object);
}

void
lh_ui_window_set_content_padding(lh_ui_window_t *self, lh_u16_t top, lh_u16_t right,
                                 lh_u16_t bottom, lh_u16_t left)
{
    if (self->content_padding_top == top && self->content_padding_right == right &&
        self->content_padding_bottom == bottom && self->content_padding_left == left)
    {
        return;
    }
    self->content_padding_top = top;
    self->content_padding_right = right;
    self->content_padding_bottom = bottom;
    self->content_padding_left = left;
    lh_ui_object_invalidate_layout(lh_ui_window_get_object(self));
    lh_ui_object_invalidate(lh_ui_window_get_object(self));
}
