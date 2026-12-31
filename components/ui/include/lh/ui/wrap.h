/**
 * @file wrap.h
 * @brief Non-owning wrapping flow layout over ::lh_ui_widget_t: ::lh_ui_wrap_t.
 *
 * Measures each item in a caller-owned ::lh_ui_widget_t array and places them
 * left-to-right, wrapping onto a new row whenever an item exceeds the available
 * width. Owns no widgets and allocates no memory.
 */

#ifndef LH_UI_WRAP_H
#define LH_UI_WRAP_H

#include <lh/ui/widget.h>
#include <lh/ui/wrap/fields.h>

/** @copybrief lh_ui_wrap */
typedef struct lh_ui_wrap lh_ui_wrap_t;

/**
 * @struct lh_ui_wrap
 * @brief Wrapping flow layout parameters (padding, gap_x, gap_y).
 */
struct lh_ui_wrap
{
    /** Members: ::lh_ui_wrap_fields. */
    lh_ui_wrap_fields(lh_math_scalar_t);
};

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Outer padding in pixels. */
lh_math_scalar_t
lh_ui_wrap_get_padding(const lh_ui_wrap_t *self);

/** @brief Store outer padding in pixels. */
lh_void
lh_ui_wrap_set_padding(lh_ui_wrap_t *self, lh_math_scalar_t padding);

/** @brief Horizontal spacing between items on the same row. */
lh_math_scalar_t
lh_ui_wrap_get_gap_x(const lh_ui_wrap_t *self);

/** @brief Store horizontal spacing between items on the same row. */
lh_void
lh_ui_wrap_set_gap_x(lh_ui_wrap_t *self, lh_math_scalar_t gap_x);

/** @brief Vertical spacing between wrapped rows. */
lh_math_scalar_t
lh_ui_wrap_get_gap_y(const lh_ui_wrap_t *self);

/** @brief Store vertical spacing between wrapped rows. */
lh_void
lh_ui_wrap_set_gap_y(lh_ui_wrap_t *self, lh_math_scalar_t gap_y);

/** @brief Initialize @p self with @p padding, @p gap_x, and @p gap_y. */
lh_void
lh_ui_wrap_init(lh_ui_wrap_t *self, lh_math_scalar_t padding, lh_math_scalar_t gap_x,
                lh_math_scalar_t gap_y);

/**
 * @brief Measure wrapped bounding size of @p count @p widgets within @p available
 *        into @p out_desired.
 */
lh_void
lh_ui_wrap_measure(const lh_ui_wrap_t *self, const lh_ui_widget_t *widgets, lh_usize_t count,
                   const lh_math_size_t *available, lh_math_size_t *out_desired);

/**
 * @brief Arrange @p count @p widgets left-to-right with line wrapping inside @p bounds.
 */
lh_void
lh_ui_wrap_arrange(const lh_ui_wrap_t *self, lh_ui_widget_t *widgets, lh_usize_t count,
                   const lh_math_rect_t *bounds);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_WRAP_H */
