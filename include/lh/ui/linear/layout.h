/**
 * @file linear_layout.h
 * @brief ::lh_ui_linear_layout_t — arrange children in one row or column.
 *
 * Children keep their assigned preferred sizes unless they have a nonzero
 * main-axis grow weight. Main-axis alignment can start, center, or end the
 * group; cross-axis alignment can start, center, end, stretch, or align row
 * children on a shared baseline. Child baselines are offsets from their top
 * bounds; objects without one use their bottom edge as the fallback.
 * Call ::lh_ui_scene_layout after tree or geometry
 * changes to run every layout in parent-first order.
 */

#ifndef LH_UI_LINEAR_LAYOUT_H
#define LH_UI_LINEAR_LAYOUT_H

#include <lh/ui/linear/layout/fields.h>
#include <lh/ui/linear/layout/place/state.h>

typedef struct lh_ui_linear_layout
{
    lh_ui_linear_layout_fields(lh_ui_object_t, lh_ui_layout_direction_t, lh_ui_layout_alignment_t,
                               lh_u16_t);
} lh_ui_linear_layout_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Embedded object to attach to a parent or use as a scene root. */
lh_ui_object_t *
lh_ui_linear_layout_get_object_mut(lh_ui_linear_layout_t *self);

/** @brief Main layout axis. */
lh_ui_layout_direction_t
lh_ui_linear_layout_get_direction(const lh_ui_linear_layout_t *self);

/** @brief Gap between adjacent children. */
lh_u16_t
lh_ui_linear_layout_get_gap(const lh_ui_linear_layout_t *self);

lh_u16_t
lh_ui_linear_layout_get_padding_top(const lh_ui_linear_layout_t *self);

lh_u16_t
lh_ui_linear_layout_get_padding_bottom(const lh_ui_linear_layout_t *self);

lh_u16_t
lh_ui_linear_layout_get_padding_left(const lh_ui_linear_layout_t *self);

lh_u16_t
lh_ui_linear_layout_get_padding_right(const lh_ui_linear_layout_t *self);

/** @brief Child alignment across the cross axis. */
lh_ui_layout_alignment_t
lh_ui_linear_layout_get_alignment(const lh_ui_linear_layout_t *self);

/** @brief Alignment along the main axis: horizontal in a row, vertical in a column. */
lh_ui_layout_alignment_t
lh_ui_linear_layout_get_main_alignment(const lh_ui_linear_layout_t *self);

/** @brief Store the main-axis direction without scheduling layout. */
void
lh_ui_linear_layout_set_direction_value(lh_ui_linear_layout_t *self,
                                        lh_ui_layout_direction_t direction);

/** @brief Store the inter-child gap without scheduling layout. */
void
lh_ui_linear_layout_set_gap_value(lh_ui_linear_layout_t *self, lh_u16_t gap);

/** @brief Store cross-axis alignment without scheduling layout. */
void
lh_ui_linear_layout_set_alignment_value(lh_ui_linear_layout_t *self,
                                        lh_ui_layout_alignment_t alignment);

/** @brief Store main-axis alignment without scheduling layout. */
void
lh_ui_linear_layout_set_main_alignment_value(lh_ui_linear_layout_t *self,
                                             lh_ui_layout_alignment_t alignment);

/** @brief Store one padding edge without scheduling layout. */
void
lh_ui_linear_layout_set_padding_top_value(lh_ui_linear_layout_t *self, lh_u16_t value);

void
lh_ui_linear_layout_set_padding_right_value(lh_ui_linear_layout_t *self, lh_u16_t value);

void
lh_ui_linear_layout_set_padding_bottom_value(lh_ui_linear_layout_t *self, lh_u16_t value);

void
lh_ui_linear_layout_set_padding_left_value(lh_ui_linear_layout_t *self, lh_u16_t value);

/**
 * @brief The part of @p amount a child of @p weight gets out of @p total_weight,
 *        without overflow (`amount * weight / total_weight`, split); 0 when the
 *        total weight is 0.
 */
lh_u32_t
lh_ui_linear_layout_get_share(lh_u32_t amount, lh_u8_t weight, lh_u32_t total_weight);

/**
 * @brief Place the children when none grows, shrinks or has limits: each at its
 *        preferred size, the cursor advancing by it and the gap.
 *        @param state The measured pass.
 */
void
lh_ui_linear_layout_place_children_simple(const lh_ui_linear_layout_place_state_t *state);

/** @brief The object of the linear layout. @param self Not ::lh_null. */
const lh_ui_object_t *
lh_ui_linear_layout_get_object(const lh_ui_linear_layout_t *self);

/** @brief Initialize a detached row or column with a fixed inter-child gap. */
void
lh_ui_linear_layout_init(lh_ui_linear_layout_t *self, const lh_ui_rect_t *bounds,
                         lh_ui_layout_direction_t direction, lh_u16_t gap);

/** @brief Set the main axis; invalid values are ignored. */
void
lh_ui_linear_layout_set_direction(lh_ui_linear_layout_t *self, lh_ui_layout_direction_t direction);

/** @brief Set the gap between adjacent children. */
void
lh_ui_linear_layout_set_gap(lh_ui_linear_layout_t *self, lh_u16_t gap);

/** @brief Set cross-axis alignment; invalid values are ignored. */
void
lh_ui_linear_layout_set_alignment(lh_ui_linear_layout_t *self, lh_ui_layout_alignment_t alignment);

/** @brief Set main-axis start, center, or end alignment; invalid values are ignored. */
void
lh_ui_linear_layout_set_main_alignment(lh_ui_linear_layout_t *self,
                                       lh_ui_layout_alignment_t alignment);

/** @brief Set inner spacing in top, right, bottom, left order. */
void
lh_ui_linear_layout_set_padding(lh_ui_linear_layout_t *self, lh_u16_t top, lh_u16_t right,
                                lh_u16_t bottom, lh_u16_t left);

/**
 * @brief Settle how much of @p amount the growing (or shrinking) children can take:
 *        children whose limits cap them are taken out with what they can hold, and
 *        @p amount and @p total_weight are left for the rest.
 * @param object       The layout's object.
 * @param horizontal   Along the width.
 * @param growing      Growing (free space) or shrinking (deficit).
 * @param amount       In: the space to share; out: what is left after the capped ones.
 * @param total_weight In: the weights; out: the weight of the children left.
 */
void
lh_ui_linear_layout_prepare_allocation(const lh_ui_object_t *object, lh_bool_t horizontal,
                                       lh_bool_t growing, lh_u32_t *amount, lh_u32_t *total_weight);

/**
 * @brief Place the children one by one with grow, shrink, limits and alignment
 *        applied. @param state The measured pass.
 */
void
lh_ui_linear_layout_place_children_complex(const lh_ui_linear_layout_place_state_t *state);

/**
 * @brief Place the children of a measured pass: the simple path when it applies,
 *        the complex one otherwise. @param state The measured pass.
 */
void
lh_ui_linear_layout_place_children(const lh_ui_linear_layout_place_state_t *state);

/**
 * @brief Arrange the direct children of the layout.
 *
 * Preferred sizes are clamped to optional min/max constraints. Positive free
 * space is shared by grow weights; overflow is reduced by shrink weights down
 * to each child's minimum. A constrained caller-owned object remains borrowed
 * and must outlive the child.
 *
 * @param object The layout object; not ::lh_null.
 */
void
lh_ui_linear_layout_arrange(lh_ui_object_t *object);

/** @brief Apply this container's layout to its direct children. */
void
lh_ui_linear_layout_apply(lh_ui_linear_layout_t *self);

LH_COMPILER_EXTERN_C_END

#endif
