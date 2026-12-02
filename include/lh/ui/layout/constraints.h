/**
 * @file constraints.h
 * @brief Optional caller-owned size bounds and shrink policy for a UI object.
 */

#ifndef LH_UI_LAYOUT_CONSTRAINTS_H
#define LH_UI_LAYOUT_CONSTRAINTS_H

#include <lh/core/numeric/fixed/types.h>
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

LH_COMPILER_EXTERN_C_END

#endif
