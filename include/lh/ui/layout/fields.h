/**
 * @file fields.h
 * @brief Member fields of ::lh_ui_layout_t.
 */

#ifndef LH_UI_LAYOUT_FIELDS_H
#define LH_UI_LAYOUT_FIELDS_H

/**
 * @def lh_ui_layout_fields
 * @brief Parameters of a non-owning stack layout:
 *
 * - `axis`    — primary stacking direction (vertical or horizontal);
 * - `padding` — outer inset on all four sides, in pixels;
 * - `gap`     — spacing between consecutive items, in pixels;
 * - `stretch` — true to expand items to the full cross-axis inner extent.
 */
#define lh_ui_layout_fields(axis_type, scalar_type, bool_type)                                     \
    axis_type axis;                                                                                \
    scalar_type padding;                                                                           \
    scalar_type gap;                                                                               \
    bool_type stretch

#endif /* LH_UI_LAYOUT_FIELDS_H */
