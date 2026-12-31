/**
 * @file list.h
 * @brief An OS-free selectable UI list: ::lh_ui_list_t.
 *
 * The list owns neither its item strings nor its font: it keeps a caller-owned
 * array of ::lh_str_view_t labels, a row height, selection/hover/focus state,
 * colours and an optional selection callback. It consumes semantic input events
 * (::lh_input_event_t) and paints into a ::lh_draw_canvas_t (using
 * ::lh_ui_label_t when a font is set). It knows nothing about windows, OS
 * handles, threads, time or pixels.
 */

#ifndef LH_UI_LIST_H
#define LH_UI_LIST_H

#include <lh/ui/label.h>
#include <lh/ui/list/fields.h>

/** @copybrief lh_ui_list */
typedef struct lh_ui_list lh_ui_list_t;

/**
 * @brief Callback invoked when @p list selection changes via input.
 *
 * @param list    The list whose selection changed.
 * @param index   Newly selected row index (`0 .. count - 1`).
 * @param context Caller context passed to ::lh_ui_list_set_on_select.
 */
typedef lh_void
lh_ui_list_select_fn(lh_ui_list_t *list, lh_usize_t index, lh_ptr context);

/** @copybrief lh_ui_list_select_fn */
typedef lh_ui_list_select_fn *lh_ui_list_select_fn_ptr;

struct lh_ui_list
{
    /** Members: ::lh_ui_list_fields. */
    lh_ui_list_fields(lh_math_rect_t, lh_str_view_t, lh_usize_t, lh_math_scalar_t, lh_sindex_t,
                      lh_bool_t, lh_font_t, lh_u32_t, lh_ui_list_select_fn, lh_ptr);
};

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Bounding rectangle of @p self. */
const lh_math_rect_t *
lh_ui_list_get_rect(const lh_ui_list_t *self);

/** @brief Store the bounding rectangle of @p self. */
lh_void
lh_ui_list_set_rect(lh_ui_list_t *self, const lh_math_rect_t *rect);

/** @brief Non-owned item label array of @p self. */
const lh_str_view_t *
lh_ui_list_get_items(const lh_ui_list_t *self);

/** @brief Store the non-owned item label array of @p self. */
lh_void
lh_ui_list_set_items(lh_ui_list_t *self, const lh_str_view_t *items);

/** @brief Number of items in ::lh_ui_list_get_items. */
lh_usize_t
lh_ui_list_get_count(const lh_ui_list_t *self);

/** @brief Store the number of items in @p self. */
lh_void
lh_ui_list_set_count(lh_ui_list_t *self, lh_usize_t count);

/** @brief Height of one row in pixels. */
lh_math_scalar_t
lh_ui_list_get_row_height(const lh_ui_list_t *self);

/** @brief Store the height of one row in pixels. */
lh_void
lh_ui_list_set_row_height(lh_ui_list_t *self, lh_math_scalar_t row_height);

/** @brief Vertical scroll offset in pixels. */
lh_math_scalar_t
lh_ui_list_get_scroll_y(const lh_ui_list_t *self);

/** @brief Store vertical scroll offset in pixels, clamped to valid range. */
lh_void
lh_ui_list_set_scroll_y(lh_ui_list_t *self, lh_math_scalar_t scroll_y);

/** @brief Maximum vertical scroll offset in pixels (`0` when all rows fit). */
lh_math_scalar_t
lh_ui_list_get_max_scroll_y(const lh_ui_list_t *self);

/** @brief Selected row index, or `-1` when none is selected. */
lh_sindex_t
lh_ui_list_get_selected(const lh_ui_list_t *self);

/** @brief Store the selected row index (`-1` for none). */
lh_void
lh_ui_list_set_selected(lh_ui_list_t *self, lh_sindex_t selected);

/** @brief Hovered row index, or `-1` when none is hovered. */
lh_sindex_t
lh_ui_list_get_hovered(const lh_ui_list_t *self);

/** @brief Store the hovered row index (`-1` for none). */
lh_void
lh_ui_list_set_hovered(lh_ui_list_t *self, lh_sindex_t hovered);

/** @brief True when @p self holds keyboard focus. */
lh_bool_t
lh_ui_list_is_active(const lh_ui_list_t *self);

/** @brief Store whether @p self holds keyboard focus. */
lh_void
lh_ui_list_set_active(lh_ui_list_t *self, lh_bool_t active);

/** @brief Optional non-owned font used to paint row labels, or ::lh_null. */
const lh_font_t *
lh_ui_list_get_font(const lh_ui_list_t *self);

/** @brief Store the optional non-owned font used to paint row labels. */
lh_void
lh_ui_list_set_font(lh_ui_list_t *self, const lh_font_t *font);

/** @brief Background colour `0xRRGGBBAA` of @p self. */
lh_u32_t
lh_ui_list_get_bg_color(const lh_ui_list_t *self);

/** @brief Idle row colour `0xRRGGBBAA` of @p self. */
lh_u32_t
lh_ui_list_get_item_color(const lh_ui_list_t *self);

/** @brief Hovered row colour `0xRRGGBBAA` of @p self. */
lh_u32_t
lh_ui_list_get_hover_color(const lh_ui_list_t *self);

/** @brief Selected row colour `0xRRGGBBAA` of @p self. */
lh_u32_t
lh_ui_list_get_selected_color(const lh_ui_list_t *self);

/** @brief Item label colour `0xRRGGBBAA` of @p self. */
lh_u32_t
lh_ui_list_get_text_color(const lh_ui_list_t *self);

/** @brief Active focus frame colour `0xRRGGBBAA` of @p self. */
lh_u32_t
lh_ui_list_get_focus_color(const lh_ui_list_t *self);

/** @brief Selection callback of @p self, or ::lh_null. */
lh_ui_list_select_fn_ptr
lh_ui_list_get_on_select(const lh_ui_list_t *self);

/** @brief Selection callback context of @p self, or ::lh_null. */
lh_ptr
lh_ui_list_get_select_context(const lh_ui_list_t *self);

/** @brief Store the palette colours of @p self. */
lh_void
lh_ui_list_set_colors(lh_ui_list_t *self, lh_u32_t bg_color, lh_u32_t item_color,
                      lh_u32_t hover_color, lh_u32_t selected_color, lh_u32_t text_color);

/** @brief Store the active focus frame colour (`0xRRGGBBAA`). */
lh_void
lh_ui_list_set_focus_color(lh_ui_list_t *self, lh_u32_t focus_color);

/** @brief Store the selection callback and its context (both may be null). */
lh_void
lh_ui_list_set_on_select(lh_ui_list_t *self, lh_ui_list_select_fn_ptr fn, lh_ptr context);

/**
 * @brief Initialize @p self with placement @p rect, non-owned @p items/@p count,
 *        @p row_height and default palette colours; starts with no selection.
 */
lh_void
lh_ui_list_init(lh_ui_list_t *self, const lh_math_rect_t *rect, const lh_str_view_t *items,
                lh_usize_t count, lh_math_scalar_t row_height);

/**
 * @brief Apply one semantic input event to @p self.
 *
 * @return ::lh_bool_true when hover, selection or focus look may have changed;
 *         the damaged area is then the list's rectangle.
 */
lh_bool_t
lh_ui_list_try_handle(lh_ui_list_t *self, const lh_input_event_t *event);

/**
 * @brief Paint @p self (background, visible rows, optional labels, focus frame)
 *        into @p canvas.
 */
lh_void
lh_ui_list_paint(const lh_ui_list_t *self, lh_draw_canvas_t *canvas);

/** @brief Shared widget contract table for ::lh_ui_list_t instances. */
const lh_ui_widget_api_t *
lh_ui_list_get_widget_api(void);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_LIST_H */
