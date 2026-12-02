/**
 * @file dialog.h
 * @brief ::lh_ui_dialog_t — modal backdrop and centered caller-owned window.
 *
 * A dialog owns no memory. It embeds its window, which callers may populate
 * with the same caller-owned controls as any other window. Opening a dialog
 * scopes focus to it and blocks pointer events from reaching the scene below.
 */

#ifndef LH_UI_DIALOG_H
#define LH_UI_DIALOG_H

#include <lh/ui/dialog/fields.h>
#include <lh/ui/window.h>

typedef struct lh_ui_dialog
{
    lh_ui_dialog_fields(lh_ui_object_t, lh_ui_window_t, lh_ui_object_t *, lh_u16_t, lh_u32_t,
                        lh_bool_t);
} lh_ui_dialog_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The modal overlay object; attach it to the scene tree. */
lh_ui_object_t *
lh_ui_dialog_get_object(lh_ui_dialog_t *self);

/** @brief The embedded window; append caller-owned dialog content to it. */
lh_ui_window_t *
lh_ui_dialog_get_window(lh_ui_dialog_t *self);

/** @brief Current solid backdrop colour in 0xRRGGBBAA form. */
lh_u32_t
lh_ui_dialog_get_backdrop(const lh_ui_dialog_t *self);

/** @brief Whether this dialog currently owns the scene's focus scope. */
lh_bool_t
lh_ui_dialog_is_open(const lh_ui_dialog_t *self);

/** @brief Initialize a hidden dialog and center its window in the overlay bounds. */
void
lh_ui_dialog_init(lh_ui_dialog_t *self, const lh_ui_rect_t *bounds, lh_u16_t window_width,
                  lh_u16_t window_height, const char *title, lh_u16_t title_length,
                  const lh_ui_style_t *style, lh_u8_t border_width, lh_u8_t title_height,
                  lh_u16_t gap, lh_u32_t backdrop);
/** @brief Change the overlay fill colour. */
void
lh_ui_dialog_set_backdrop(lh_ui_dialog_t *self, lh_u32_t rgba);

/**
 * @brief Open a scene member, save focus, and move focus into the dialog.
 * @param scene The scene containing the attached dialog; not ::lh_null.
 */
lh_bool_t
lh_ui_dialog_try_open(lh_ui_dialog_t *self, lh_ui_scene_t *scene);

/**
 * @brief Close the top modal and restore the previous eligible focus and scope.
 * The scene invokes this operation automatically for ::LH_UI_INPUT_CANCEL.
 * @param scene The scene containing the attached dialog; not ::lh_null.
 */
lh_bool_t
lh_ui_dialog_try_close(lh_ui_dialog_t *self, lh_ui_scene_t *scene);

/** @brief Center the embedded window after the overlay's bounds change. */
void
lh_ui_dialog_arrange(lh_ui_object_t *object);

/** @brief Fill the overlay bounds with its backdrop. */
void
lh_ui_dialog_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                   const lh_ui_rect_t *bounds, lh_bool_t focused);
/** @brief Consume pointer events that bubble out of dialog contents. */
lh_bool_t
lh_ui_dialog_pointer(lh_ui_scene_t *scene, lh_ui_object_t *object, lh_ui_object_t *target,
                     lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y);

/**
 * @brief Class slot `cancel` of a dialog: a cancel action in the dialog's scope closes
 *        it (::lh_ui_dialog_try_close).
 * @param scene  The scene.
 * @param object The dialog's object.
 * @return What ::lh_ui_dialog_try_close returns.
 */
lh_bool_t
lh_ui_dialog_cancel(lh_ui_scene_t *scene, lh_ui_object_t *object);

LH_COMPILER_EXTERN_C_END

#endif
