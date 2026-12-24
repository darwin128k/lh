/**
 * @file layout.h
 * @brief Non-owning stack layout over ::lh_ui_widget_t: ::lh_ui_layout_t.
 *
 * Measures and arranges a caller-owned array of ::lh_ui_widget_t items along
 * a vertical or horizontal axis using ::lh_ui_widget_measure and
 * ::lh_ui_widget_arrange. Owns no widgets and allocates no memory.
 */

#ifndef LH_UI_LAYOUT_H
#define LH_UI_LAYOUT_H

#include <lh/ui/layout/axis.h>
#include <lh/ui/layout/fields.h>
#include <lh/ui/widget.h>

/** @copybrief lh_ui_layout */
typedef struct lh_ui_layout lh_ui_layout_t;

/**
 * @struct lh_ui_layout
 * @brief Stack layout parameters (axis, padding, gap, cross-axis stretch).
 */
struct lh_ui_layout
{
    /** Members: ::lh_ui_layout_fields. */
    lh_ui_layout_fields(lh_ui_layout_axis_t, lh_math_scalar_t, lh_bool_t);
};

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Primary stacking axis of @p self. */
lh_ui_layout_axis_t
lh_ui_layout_get_axis(const lh_ui_layout_t *self);

/** @brief Store the primary stacking axis of @p self. */
lh_void
lh_ui_layout_set_axis(lh_ui_layout_t *self, lh_ui_layout_axis_t axis);

/** @brief Outer padding in pixels. */
lh_math_scalar_t
lh_ui_layout_get_padding(const lh_ui_layout_t *self);

/** @brief Store the outer padding in pixels. */
lh_void
lh_ui_layout_set_padding(lh_ui_layout_t *self, lh_math_scalar_t padding);

/** @brief Spacing between consecutive items in pixels. */
lh_math_scalar_t
lh_ui_layout_get_gap(const lh_ui_layout_t *self);

/** @brief Store the spacing between consecutive items in pixels. */
lh_void
lh_ui_layout_set_gap(lh_ui_layout_t *self, lh_math_scalar_t gap);

/** @brief True when items stretch across the inner cross-axis extent. */
lh_bool_t
lh_ui_layout_is_stretch(const lh_ui_layout_t *self);

/** @brief Store whether items stretch across the inner cross-axis extent. */
lh_void
lh_ui_layout_set_stretch(lh_ui_layout_t *self, lh_bool_t stretch);

/** @brief Initialize @p self with @p axis, @p padding, @p gap and @p stretch. */
lh_void
lh_ui_layout_init(lh_ui_layout_t *self, lh_ui_layout_axis_t axis, lh_math_scalar_t padding,
                  lh_math_scalar_t gap, lh_bool_t stretch);

/**
 * @brief Measure the combined desired size of @p count @p widgets within
 *        @p available into @p out_desired.
 */
lh_void
lh_ui_layout_measure(const lh_ui_layout_t *self, const lh_ui_widget_t *widgets, lh_usize_t count,
                     const lh_math_size_t *available, lh_math_size_t *out_desired);

/**
 * @brief Arrange @p count @p widgets sequentially inside @p bounds.
 */
lh_void
lh_ui_layout_arrange(const lh_ui_layout_t *self, lh_ui_widget_t *widgets, lh_usize_t count,
                     const lh_math_rect_t *bounds);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_LAYOUT_H */
