/**
 * @file fields.h
 * @brief Member fields of ::lh_ui_list_t.
 */

#ifndef LH_UI_LIST_FIELDS_H
#define LH_UI_LIST_FIELDS_H

/**
 * @def lh_ui_list_fields
 * @brief Members of an OS-free selectable list widget:
 *
 * - `rect`           — bounding rectangle of the list;
 * - `items`          — non-owned array of UTF-8 ::lh_str_view_t labels;
 * - `count`          — number of items in `items`;
 * - `row_height`     — height of one row in pixels;
 * - `scroll_y`       — vertical scroll offset in pixels (`>= 0`);
 * - `selected`       — selected row index, or `-1` when none;
 * - `hovered`        — hovered row index, or `-1` when none;
 * - `active`         — true when the list holds keyboard focus;
 * - `font`           — optional non-owned ::lh_font_t for item text;
 * - `bg_color`       — background fill `0xRRGGBBAA`;
 * - `item_color`     — idle row fill `0xRRGGBBAA`;
 * - `hover_color`    — hovered row fill `0xRRGGBBAA`;
 * - `selected_color` — selected row fill `0xRRGGBBAA`;
 * - `text_color`     — item label colour `0xRRGGBBAA`;
 * - `focus_color`    — active focus frame colour `0xRRGGBBAA`;
 * - `select_fn`      — optional callback invoked when selection changes;
 * - `select_context` — caller context passed to `select_fn`.
 */
#define lh_ui_list_fields(rect_type, view_type, size_type, scalar_type, index_type, bool_type,     \
                          font_type, color_type, select_fn_type, ptr_type)                         \
    rect_type rect;                                                                                \
    const view_type *items;                                                                        \
    size_type count;                                                                               \
    scalar_type row_height;                                                                        \
    scalar_type scroll_y;                                                                          \
    index_type selected;                                                                           \
    index_type hovered;                                                                            \
    bool_type active;                                                                              \
    const font_type *font;                                                                         \
    color_type bg_color;                                                                           \
    color_type item_color;                                                                         \
    color_type hover_color;                                                                        \
    color_type selected_color;                                                                     \
    color_type text_color;                                                                         \
    color_type focus_color;                                                                        \
    select_fn_type *select_fn;                                                                     \
    ptr_type select_context

#endif /* LH_UI_LIST_FIELDS_H */
