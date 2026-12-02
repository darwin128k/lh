/**
 * @file state.h
 * @brief ::lh_ui_linear_layout_place_state_t — the measurements one placing pass of a
 *        linear layout carries from measuring its children to placing them.
 *
 * Filled by ::lh_ui_linear_layout_arrange once it has measured the children and the
 * free space, then read by ::lh_ui_linear_layout_place_children (and its simple and
 * complex paths). It lives for one arrange call, on its stack.
 */

#ifndef LH_UI_LINEAR_LAYOUT_PLACE_STATE_H
#define LH_UI_LINEAR_LAYOUT_PLACE_STATE_H

#include <lh/ui/linear/layout/place/state/fields.h>
#include <lh/ui/layout/alignment.h>
#include <lh/ui/layout/direction.h>
#include <lh/ui/object.h>

/**
 * @struct lh_ui_linear_layout_place_state
 * @brief One placing pass of a linear layout.
 */
struct lh_ui_linear_layout_place_state
{
    /** Members: ::lh_ui_linear_layout_place_state_fields. */
    lh_ui_linear_layout_place_state_fields();
};

/** @copybrief lh_ui_linear_layout_place_state */
typedef struct lh_ui_linear_layout_place_state lh_ui_linear_layout_place_state_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The object of the linear layout place state. @param self Not ::lh_null. */
lh_ui_object_t *
lh_ui_linear_layout_place_state_get_object(const lh_ui_linear_layout_place_state_t *self);

/** @brief Store @p object as the object of the linear layout place state. @param self Not
 * ::lh_null. */
void
lh_ui_linear_layout_place_state_set_object(lh_ui_linear_layout_place_state_t *self,
                                           lh_ui_object_t *object);

/** @brief The direction of the linear layout place state. @param self Not ::lh_null. */
lh_ui_layout_direction_t
lh_ui_linear_layout_place_state_get_direction(const lh_ui_linear_layout_place_state_t *self);

/** @brief Store @p direction as the direction of the linear layout place state. @param self Not
 * ::lh_null. */
void
lh_ui_linear_layout_place_state_set_direction(lh_ui_linear_layout_place_state_t *self,
                                              lh_ui_layout_direction_t direction);

/** @brief The alignment of the linear layout place state. @param self Not ::lh_null. */
lh_ui_layout_alignment_t
lh_ui_linear_layout_place_state_get_alignment(const lh_ui_linear_layout_place_state_t *self);

/** @brief Store @p alignment as the alignment of the linear layout place state. @param self Not
 * ::lh_null. */
void
lh_ui_linear_layout_place_state_set_alignment(lh_ui_linear_layout_place_state_t *self,
                                              lh_ui_layout_alignment_t alignment);

/** @brief The baseline of the linear layout place state. @param self Not ::lh_null. */
lh_u16_t
lh_ui_linear_layout_place_state_get_baseline(const lh_ui_linear_layout_place_state_t *self);

/** @brief Store @p baseline as the baseline of the linear layout place state. @param self Not
 * ::lh_null. */
void
lh_ui_linear_layout_place_state_set_baseline(lh_ui_linear_layout_place_state_t *self,
                                             lh_u16_t baseline);

/** @brief Whether the linear layout place state is horizontal. @param self Not ::lh_null. */
lh_bool_t
lh_ui_linear_layout_place_state_is_horizontal(const lh_ui_linear_layout_place_state_t *self);

/** @brief Store @p horizontal as the horizontal of the linear layout place state. @param self Not
 * ::lh_null. */
void
lh_ui_linear_layout_place_state_set_horizontal(lh_ui_linear_layout_place_state_t *self,
                                               lh_bool_t horizontal);

/** @brief Whether the linear layout place state is simple. @param self Not ::lh_null. */
lh_bool_t
lh_ui_linear_layout_place_state_is_simple(const lh_ui_linear_layout_place_state_t *self);

/** @brief Store @p simple as the simple of the linear layout place state. @param self Not
 * ::lh_null. */
void
lh_ui_linear_layout_place_state_set_simple(lh_ui_linear_layout_place_state_t *self,
                                           lh_bool_t simple);

/** @brief The content width of the linear layout place state. @param self Not ::lh_null. */
lh_s32_t
lh_ui_linear_layout_place_state_get_content_width(const lh_ui_linear_layout_place_state_t *self);

/** @brief Store @p content_width as the content width of the linear layout place state. @param self
 * Not ::lh_null. */
void
lh_ui_linear_layout_place_state_set_content_width(lh_ui_linear_layout_place_state_t *self,
                                                  lh_s32_t content_width);

/** @brief The content height of the linear layout place state. @param self Not ::lh_null. */
lh_s32_t
lh_ui_linear_layout_place_state_get_content_height(const lh_ui_linear_layout_place_state_t *self);

/** @brief Store @p content_height as the content height of the linear layout place state. @param
 * self Not ::lh_null. */
void
lh_ui_linear_layout_place_state_set_content_height(lh_ui_linear_layout_place_state_t *self,
                                                   lh_s32_t content_height);

/** @brief The cursor of the linear layout place state. @param self Not ::lh_null. */
lh_u32_t
lh_ui_linear_layout_place_state_get_cursor(const lh_ui_linear_layout_place_state_t *self);

/** @brief Store @p cursor as the cursor of the linear layout place state. @param self Not
 * ::lh_null. */
void
lh_ui_linear_layout_place_state_set_cursor(lh_ui_linear_layout_place_state_t *self,
                                           lh_u32_t cursor);

/** @brief The total grow of the linear layout place state. @param self Not ::lh_null. */
lh_u32_t
lh_ui_linear_layout_place_state_get_total_grow(const lh_ui_linear_layout_place_state_t *self);

/** @brief Store @p total_grow as the total grow of the linear layout place state. @param self Not
 * ::lh_null. */
void
lh_ui_linear_layout_place_state_set_total_grow(lh_ui_linear_layout_place_state_t *self,
                                               lh_u32_t total_grow);

/** @brief The total shrink of the linear layout place state. @param self Not ::lh_null. */
lh_u32_t
lh_ui_linear_layout_place_state_get_total_shrink(const lh_ui_linear_layout_place_state_t *self);

/** @brief Store @p total_shrink as the total shrink of the linear layout place state. @param self
 * Not ::lh_null. */
void
lh_ui_linear_layout_place_state_set_total_shrink(lh_ui_linear_layout_place_state_t *self,
                                                 lh_u32_t total_shrink);

/** @brief The remaining free of the linear layout place state. @param self Not ::lh_null. */
lh_u32_t
lh_ui_linear_layout_place_state_get_remaining_free(const lh_ui_linear_layout_place_state_t *self);

/** @brief Store @p remaining_free as the remaining free of the linear layout place state. @param
 * self Not ::lh_null. */
void
lh_ui_linear_layout_place_state_set_remaining_free(lh_ui_linear_layout_place_state_t *self,
                                                   lh_u32_t remaining_free);

/** @brief The remaining grow of the linear layout place state. @param self Not ::lh_null. */
lh_u32_t
lh_ui_linear_layout_place_state_get_remaining_grow(const lh_ui_linear_layout_place_state_t *self);

/** @brief Store @p remaining_grow as the remaining grow of the linear layout place state. @param
 * self Not ::lh_null. */
void
lh_ui_linear_layout_place_state_set_remaining_grow(lh_ui_linear_layout_place_state_t *self,
                                                   lh_u32_t remaining_grow);

/** @brief The remaining shrink of the linear layout place state. @param self Not ::lh_null. */
lh_u32_t
lh_ui_linear_layout_place_state_get_remaining_shrink(const lh_ui_linear_layout_place_state_t *self);

/** @brief Store @p remaining_shrink as the remaining shrink of the linear layout place state.
 * @param self Not ::lh_null. */
void
lh_ui_linear_layout_place_state_set_remaining_shrink(lh_ui_linear_layout_place_state_t *self,
                                                     lh_u32_t remaining_shrink);

/** @brief The shrink deficit of the linear layout place state. @param self Not ::lh_null. */
lh_u32_t
lh_ui_linear_layout_place_state_get_shrink_deficit(const lh_ui_linear_layout_place_state_t *self);

/** @brief Store @p shrink_deficit as the shrink deficit of the linear layout place state. @param
 * self Not ::lh_null. */
void
lh_ui_linear_layout_place_state_set_shrink_deficit(lh_ui_linear_layout_place_state_t *self,
                                                   lh_u32_t shrink_deficit);

/** @brief The allocation free of the linear layout place state. @param self Not ::lh_null. */
lh_u32_t
lh_ui_linear_layout_place_state_get_allocation_free(const lh_ui_linear_layout_place_state_t *self);

/** @brief Store @p allocation_free as the allocation free of the linear layout place state. @param
 * self Not ::lh_null. */
void
lh_ui_linear_layout_place_state_set_allocation_free(lh_ui_linear_layout_place_state_t *self,
                                                    lh_u32_t allocation_free);

/** @brief The allocation grow of the linear layout place state. @param self Not ::lh_null. */
lh_u32_t
lh_ui_linear_layout_place_state_get_allocation_grow(const lh_ui_linear_layout_place_state_t *self);

/** @brief Store @p allocation_grow as the allocation grow of the linear layout place state. @param
 * self Not ::lh_null. */
void
lh_ui_linear_layout_place_state_set_allocation_grow(lh_ui_linear_layout_place_state_t *self,
                                                    lh_u32_t allocation_grow);

/** @brief The allocation shrink of the linear layout place state. @param self Not ::lh_null. */
lh_u32_t
lh_ui_linear_layout_place_state_get_allocation_shrink(
    const lh_ui_linear_layout_place_state_t *self);

/** @brief Store @p allocation_shrink as the allocation shrink of the linear layout place state.
 * @param self Not ::lh_null. */
void
lh_ui_linear_layout_place_state_set_allocation_shrink(lh_ui_linear_layout_place_state_t *self,
                                                      lh_u32_t allocation_shrink);

/** @brief The allocation shrink weight of the linear layout place state. @param self Not ::lh_null.
 */
lh_u32_t
lh_ui_linear_layout_place_state_get_allocation_shrink_weight(
    const lh_ui_linear_layout_place_state_t *self);

/** @brief Store @p allocation_shrink_weight as the allocation shrink weight of the linear layout
 * place state. @param self Not ::lh_null. */
void
lh_ui_linear_layout_place_state_set_allocation_shrink_weight(
    lh_ui_linear_layout_place_state_t *self, lh_u32_t allocation_shrink_weight);

/** @brief The gap of the linear layout place state. @param self Not ::lh_null. */
lh_u16_t
lh_ui_linear_layout_place_state_get_gap(const lh_ui_linear_layout_place_state_t *self);

/** @brief Store @p gap as the gap of the linear layout place state. @param self Not ::lh_null. */
void
lh_ui_linear_layout_place_state_set_gap(lh_ui_linear_layout_place_state_t *self, lh_u16_t gap);

/** @brief The padding top of the linear layout place state. @param self Not ::lh_null. */
lh_u16_t
lh_ui_linear_layout_place_state_get_padding_top(const lh_ui_linear_layout_place_state_t *self);

/** @brief Store @p padding_top as the padding top of the linear layout place state. @param self Not
 * ::lh_null. */
void
lh_ui_linear_layout_place_state_set_padding_top(lh_ui_linear_layout_place_state_t *self,
                                                lh_u16_t padding_top);

/** @brief The padding left of the linear layout place state. @param self Not ::lh_null. */
lh_u16_t
lh_ui_linear_layout_place_state_get_padding_left(const lh_ui_linear_layout_place_state_t *self);

/** @brief Store @p padding_left as the padding left of the linear layout place state. @param self
 * Not ::lh_null. */
void
lh_ui_linear_layout_place_state_set_padding_left(lh_ui_linear_layout_place_state_t *self,
                                                 lh_u16_t padding_left);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_LINEAR_LAYOUT_PLACE_STATE_H */
