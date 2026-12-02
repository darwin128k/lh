/**
 * @file constraints.h
 * @brief Optional caller-owned size bounds and shrink policy for a UI object.
 */

#ifndef LH_UI_LAYOUT_CONSTRAINTS_H
#define LH_UI_LAYOUT_CONSTRAINTS_H

#include <lh/core/bool.h>
#include <lh/ui/layout/constraints/fields.h>
#include <lh/core/compiler/extern/c.h>

/** @brief Immutable after being bound to an object; maximums are inclusive. */
typedef struct lh_ui_layout_constraints
{
    lh_ui_layout_constraints_fields(lh_u16_t, lh_u8_t);
} lh_ui_layout_constraints_t;

LH_COMPILER_EXTERN_C_BEGIN

lh_u16_t
lh_ui_layout_constraints_get_minimum_width(const lh_ui_layout_constraints_t *self);

lh_u16_t
lh_ui_layout_constraints_get_minimum_height(const lh_ui_layout_constraints_t *self);

lh_u16_t
lh_ui_layout_constraints_get_maximum_width(const lh_ui_layout_constraints_t *self);

lh_u16_t
lh_ui_layout_constraints_get_maximum_height(const lh_ui_layout_constraints_t *self);

lh_u8_t
lh_ui_layout_constraints_get_shrink(const lh_ui_layout_constraints_t *self);

/** @brief Store @p minimum_width as the minimum width of the layout constraints. @param self Not
 * ::lh_null. */
void
lh_ui_layout_constraints_set_minimum_width(lh_ui_layout_constraints_t *self,
                                           lh_u16_t minimum_width);

/** @brief Store @p minimum_height as the minimum height of the layout constraints. @param self Not
 * ::lh_null. */
void
lh_ui_layout_constraints_set_minimum_height(lh_ui_layout_constraints_t *self,
                                            lh_u16_t minimum_height);

/** @brief Store @p maximum_width as the maximum width of the layout constraints. @param self Not
 * ::lh_null. */
void
lh_ui_layout_constraints_set_maximum_width(lh_ui_layout_constraints_t *self,
                                           lh_u16_t maximum_width);

/** @brief Store @p maximum_height as the maximum height of the layout constraints. @param self Not
 * ::lh_null. */
void
lh_ui_layout_constraints_set_maximum_height(lh_ui_layout_constraints_t *self,
                                            lh_u16_t maximum_height);

/** @brief Store @p shrink as the shrink of the layout constraints. @param self Not ::lh_null. */
void
lh_ui_layout_constraints_set_shrink(lh_ui_layout_constraints_t *self, lh_u8_t shrink);

/**
 * @brief Initialize bounds and main-axis shrink weight.
 *
 * A maximum below its minimum is raised to the minimum. Set a maximum to
 * 65535 for an unbounded dimension. A zero shrink weight preserves the
 * preferred size when the layout overflows.
 */
void
lh_ui_layout_constraints_init(lh_ui_layout_constraints_t *self, lh_u16_t minimum_width,
                              lh_u16_t minimum_height, lh_u16_t maximum_width,
                              lh_u16_t maximum_height, lh_u8_t shrink);

/**
 * @brief The least and the most a child with @p self may take along one axis: the
 *        width when @p horizontal, the height otherwise.
 *
 * No constraints (@p self ::lh_null) is `0 .. 65535`. A maximum below the minimum is
 * raised to the minimum, so the pair is always a range.
 *
 * @param self       The child's constraints, or ::lh_null.
 * @param horizontal Along the width (`lh_bool_true`) or the height.
 * @param minimum    Receives the least; not checked.
 * @param maximum    Receives the most, never below @p minimum; not checked.
 */
void
lh_ui_layout_constraints_get_limits(const lh_ui_layout_constraints_t *self, lh_bool_t horizontal,
                                    lh_u16_t *minimum, lh_u16_t *maximum);

LH_COMPILER_EXTERN_C_END

#endif
