/**
 * @file group.h
 * @brief An OS-free container that routes input and paints ::lh_ui_widget_t items.
 *
 * Unlike ::lh_ui_scene_t (which holds only buttons), ::lh_ui_group_t holds a
 * caller-owned array of ::lh_ui_widget_t handles and therefore mixes buttons,
 * labels, lists and custom user widgets without owning any of them. Focus
 * navigation cycles only over focusable widgets (::lh_ui_widget_is_focusable).
 */

#ifndef LH_UI_GROUP_H
#define LH_UI_GROUP_H

#include <lh/ui/grid.h>
#include <lh/ui/group/fields.h>
#include <lh/ui/layout.h>
#include <lh/ui/wrap.h>

/** @copybrief lh_ui_group */
typedef struct lh_ui_group lh_ui_group_t;

/**
 * @struct lh_ui_group
 * @brief Non-owning widget array and focus index.
 */
struct lh_ui_group
{
    /** Members: ::lh_ui_group_fields. */
    lh_ui_group_fields(lh_math_rect_t, lh_ui_widget_t, lh_usize_t, lh_sindex_t, lh_ui_layout_t,
                       lh_ui_grid_t, lh_ui_wrap_t);
};

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Bounding rectangle of @p self. */
const lh_math_rect_t *
lh_ui_group_get_rect(const lh_ui_group_t *self);

/** @brief Store the bounding rectangle of @p self. */
lh_void
lh_ui_group_set_rect(lh_ui_group_t *self, const lh_math_rect_t *rect);

/** @brief Non-owned widget array stored by @p self. */
const lh_ui_widget_t *
lh_ui_group_get_widgets(const lh_ui_group_t *self);

/** @brief Mutable non-owned widget array stored by @p self. */
lh_ui_widget_t *
lh_ui_group_get_widgets_mut(lh_ui_group_t *self);

/** @brief Store the non-owned widget array of @p self. */
lh_void
lh_ui_group_set_widgets(lh_ui_group_t *self, lh_ui_widget_t *widgets);

/** @brief Number of widgets in @p self. */
lh_usize_t
lh_ui_group_get_count(const lh_ui_group_t *self);

/** @brief Store the number of widgets in @p self. */
lh_void
lh_ui_group_set_count(lh_ui_group_t *self, lh_usize_t count);

/** @brief Active focus widget index, or `-1` when none is active. */
lh_sindex_t
lh_ui_group_get_active(const lh_ui_group_t *self);

/** @brief Store the active focus widget index (`-1` for none). */
lh_void
lh_ui_group_set_active(lh_ui_group_t *self, lh_sindex_t active);

/** @brief Optional stack layout used during measure/arrange, or ::lh_null. */
const lh_ui_layout_t *
lh_ui_group_get_layout(const lh_ui_group_t *self);

/** @brief Store only the non-owned layout reference; does not change the other references. */
lh_void
lh_ui_group_set_layout_ref(lh_ui_group_t *self, const lh_ui_layout_t *layout);

/** @brief Optional grid layout used during measure/arrange, or ::lh_null. */
const lh_ui_grid_t *
lh_ui_group_get_grid(const lh_ui_group_t *self);

/** @brief Store only the non-owned grid reference; does not change the other references. */
lh_void
lh_ui_group_set_grid_ref(lh_ui_group_t *self, const lh_ui_grid_t *grid);

/** @brief Optional wrap layout used during measure/arrange, or ::lh_null. */
const lh_ui_wrap_t *
lh_ui_group_get_wrap(const lh_ui_group_t *self);

/** @brief Store only the non-owned wrap reference; does not change the other references. */
lh_void
lh_ui_group_set_wrap_ref(lh_ui_group_t *self, const lh_ui_wrap_t *wrap);

/** @brief Attach a non-owned stack layout to @p self (clears grid/wrap). */
lh_void
lh_ui_group_set_layout(lh_ui_group_t *self, const lh_ui_layout_t *layout);

/** @brief Attach a non-owned grid layout to @p self (clears layout/wrap). */
lh_void
lh_ui_group_set_grid(lh_ui_group_t *self, const lh_ui_grid_t *grid);

/** @brief Attach a non-owned wrap layout to @p self (clears layout/grid). */
lh_void
lh_ui_group_set_wrap(lh_ui_group_t *self, const lh_ui_wrap_t *wrap);

/** @brief Initialize @p self with non-owning @p widgets/@p count and no active focus. */
lh_void
lh_ui_group_init(lh_ui_group_t *self, lh_ui_widget_t *widgets, lh_usize_t count);

/**
 * @brief Route one semantic input event across @p self and collect changed rects
 *        into @p damage.
 */
lh_bool_t
lh_ui_group_try_handle(lh_ui_group_t *self, const lh_input_event_t *event, lh_math_rect_t *damage);

/** @brief Paint visible widgets in array order into an already-open draw chunk. */
lh_void
lh_ui_group_paint_children(const lh_ui_group_t *self, lh_draw_canvas_t *canvas);

/** @brief Paint every visible widget in array order inside one draw chunk. */
lh_void
lh_ui_group_paint(const lh_ui_group_t *self, lh_draw_canvas_t *canvas);

/** @brief Shared widget contract table so ::lh_ui_group_t can nest inside another group or layout.
 */
const lh_ui_widget_api_t *
lh_ui_group_get_widget_api(void);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_GROUP_H */
