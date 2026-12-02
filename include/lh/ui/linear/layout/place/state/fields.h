/**
 * @file fields.h
 * @brief Members of ::lh_ui_linear_layout_place_state_t.
 */

#ifndef LH_UI_LINEAR_LAYOUT_PLACE_STATE_FIELDS_H
#define LH_UI_LINEAR_LAYOUT_PLACE_STATE_FIELDS_H

/**
 * @def lh_ui_linear_layout_place_state_fields()
 * @brief Expands to what placing the children of a linear layout needs: the layout
 *        object and its direction, alignment and baseline; whether it runs along the
 *        width and whether the simple path applies; the content size; the cursor
 *        along the main axis; the grow and shrink totals, what is left of them and
 *        the shrink deficit; the free space, grow and shrink allocated so far; the
 *        gap and the top and left padding.
 */
#define lh_ui_linear_layout_place_state_fields()                                                   \
    lh_ui_object_t *object;                                                                        \
    lh_ui_layout_direction_t direction;                                                            \
    lh_ui_layout_alignment_t alignment;                                                            \
    lh_u16_t baseline;                                                                             \
    lh_bool_t horizontal;                                                                          \
    lh_bool_t simple;                                                                              \
    lh_s32_t content_width;                                                                        \
    lh_s32_t content_height;                                                                       \
    lh_u32_t cursor;                                                                               \
    lh_u32_t total_grow;                                                                           \
    lh_u32_t total_shrink;                                                                         \
    lh_u32_t remaining_free;                                                                       \
    lh_u32_t remaining_grow;                                                                       \
    lh_u32_t remaining_shrink;                                                                     \
    lh_u32_t shrink_deficit;                                                                       \
    lh_u32_t allocation_free;                                                                      \
    lh_u32_t allocation_grow;                                                                      \
    lh_u32_t allocation_shrink;                                                                    \
    lh_u32_t allocation_shrink_weight;                                                             \
    lh_u16_t gap;                                                                                  \
    lh_u16_t padding_top;                                                                          \
    lh_u16_t padding_left

#endif /* LH_UI_LINEAR_LAYOUT_PLACE_STATE_FIELDS_H */
