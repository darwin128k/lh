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

#include <lh/ui/group/fields.h>
#include <lh/ui/widget.h>

/** @copybrief lh_ui_group */
typedef struct lh_ui_group lh_ui_group_t;

/**
 * @struct lh_ui_group
 * @brief Non-owning widget array and focus index.
 */
struct lh_ui_group
{
    /** Members: ::lh_ui_group_fields. */
    lh_ui_group_fields(lh_math_rect_t, lh_ui_widget_t, lh_usize_t, lh_sindex_t);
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

/** @brief Initialize @p self with non-owning @p widgets/@p count and no active focus. */
lh_void
lh_ui_group_init(lh_ui_group_t *self, lh_ui_widget_t *widgets, lh_usize_t count);

/**
 * @brief Route one semantic input event across @p self and collect changed rects
 *        into @p damage.
 */
lh_bool_t
lh_ui_group_try_handle(lh_ui_group_t *self, const lh_input_event_t *event, lh_math_rect_t *damage);

/** @brief Paint every widget in array order inside one draw chunk. */
lh_void
lh_ui_group_paint(const lh_ui_group_t *self, lh_draw_canvas_t *canvas);

/** @brief Shared widget contract table so ::lh_ui_group_t can nest inside another group or layout.
 */
const lh_ui_widget_ops_t *
lh_ui_group_get_widget_ops(void);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_GROUP_H */
