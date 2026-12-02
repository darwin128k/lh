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

#endif /* LH_UI_LINEAR_LAYOUT_PLACE_STATE_H */
