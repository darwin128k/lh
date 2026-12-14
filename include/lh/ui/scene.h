/**
 * @file scene.h
 * @brief An OS-free scene that routes input to non-owning UI buttons.
 *
 * A scene owns no buttons and does not allocate: it keeps a caller-owned array
 * of button pointers, draws them in array order, and routes one semantic input
 * event at a time. Later buttons are topmost for pointer hit testing. The
 * active index is scene focus state; `-1` means that no button is active.
 */

#ifndef LH_UI_SCENE_H
#define LH_UI_SCENE_H

#include <lh/ui/button.h>
#include <lh/ui/scene/fields.h>
#include <lh/ui/scene/state.h>

/** @copybrief lh_ui_scene */
typedef struct lh_ui_scene lh_ui_scene_t;

struct lh_ui_scene
{
    /** Members: ::lh_ui_scene_fields. */
    lh_ui_scene_fields(lh_ui_button_t **, lh_usize_t, lh_ui_scene_state_t);
};

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The non-owning button-pointer array stored by @p self.
 *
 * @param self Scene to inspect; not ::lh_null.
 * @return The array begin pointer, which remains owned by the caller.
 */
const lh_ui_button_t *const *
lh_ui_scene_get_buttons(const lh_ui_scene_t *self);

/**
 * @brief The mutable non-owning button-pointer array stored by @p self.
 *
 * @param self Scene to inspect; not ::lh_null.
 * @return The mutable array begin pointer owned by the caller.
 */
lh_ui_button_t **
lh_ui_scene_get_buttons_mut(lh_ui_scene_t *self);

/**
 * @brief The number of button pointers stored by @p self.
 *
 * @param self Scene to inspect; not ::lh_null.
 * @return The button count.
 */
lh_usize_t
lh_ui_scene_get_count(const lh_ui_scene_t *self);

/**
 * @brief The active button index, or `-1` when none is active.
 *
 * @param self Scene to inspect; not ::lh_null.
 * @return The active array index or `-1`.
 */
lh_ui_scene_state_t
lh_ui_scene_get_active(const lh_ui_scene_t *self);

/**
 * @brief Store the non-owning button-pointer array.
 *
 * @param self Scene to change; not ::lh_null.
 * @param buttons Caller-owned array, which must outlive the scene.
 */
lh_void
lh_ui_scene_set_buttons(lh_ui_scene_t *self, lh_ui_button_t **buttons);

/**
 * @brief Store the number of button pointers.
 *
 * @param self Scene to change; not ::lh_null.
 * @param count Number of entries available through the stored array.
 */
lh_void
lh_ui_scene_set_count(lh_ui_scene_t *self, lh_usize_t count);

/**
 * @brief Store the active button index.
 *
 * @param self Scene to change; not ::lh_null.
 * @param active Array index, or `-1` for no active button.
 */
lh_void
lh_ui_scene_set_active(lh_ui_scene_t *self, lh_ui_scene_state_t active);

/**
 * @brief Set up a scene with a non-owning button array and no active button.
 *
 * @param self    Scene to initialize; not ::lh_null.
 * @param buttons Caller-owned button-pointer array; it is not copied or freed.
 * @param count   Number of entries in @p buttons.
 */
lh_void
lh_ui_scene_init(lh_ui_scene_t *self, lh_ui_button_t **buttons, lh_usize_t count);

/**
 * @brief Route one semantic event and collect the buttons that changed.
 *
 * Pointer move/down/up/cancel events go only to the topmost button under the
 * event position. Window enter and leave go to every button. Clicks go to the
 * topmost hit button, navigation changes scene focus, and activate goes only
 * to the active button. @p damage is set to the bounding union of rectangles
 * reported changed by buttons; it is empty when none reported a change.
 *
 * @param self   Scene to route through; not ::lh_null.
 * @param event  Event to route; not ::lh_null.
 * @param damage Output damage rectangle; not ::lh_null.
 * @return ::lh_bool_true when a button look or scene focus may have changed.
 */
lh_bool_t
lh_ui_scene_try_handle(lh_ui_scene_t *self, const lh_input_event_t *event, lh_math_rect_t *damage);

/**
 * @brief Paint every button in array order inside one draw chunk.
 *
 * @param self   Scene to paint; not ::lh_null.
 * @param canvas Canvas receiving the chunk; not ::lh_null.
 */
lh_void
lh_ui_scene_paint(const lh_ui_scene_t *self, lh_draw_canvas_t *canvas);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_SCENE_H */
