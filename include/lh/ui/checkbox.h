/**
 * @file checkbox.h
 * @brief ::lh_ui_checkbox_t — a focusable, caller-owned boolean control.
 *
 * Text, style, callback and context are borrowed. The scene toggles its value
 * on semantic accept or a pointer tap.
 */

#ifndef LH_UI_CHECKBOX_H
#define LH_UI_CHECKBOX_H

#include <lh/ui/checkbox/changed/cb.h>
#include <lh/ui/checkbox/fields.h>
#include <lh/ui/object.h>
#include <lh/ui/painter.h>

typedef struct lh_ui_checkbox
{
    lh_ui_checkbox_fields(lh_ui_object_t, const char *, lh_u16_t, lh_bool_t,
                          lh_ui_checkbox_changed_cb, void *);
} lh_ui_checkbox_t;

LH_COMPILER_EXTERN_C_BEGIN

lh_ui_object_t *
lh_ui_checkbox_get_object_mut(lh_ui_checkbox_t *self);

const char *
lh_ui_checkbox_get_text(const lh_ui_checkbox_t *self);

lh_u16_t
lh_ui_checkbox_get_length(const lh_ui_checkbox_t *self);

lh_bool_t
lh_ui_checkbox_is_checked(const lh_ui_checkbox_t *self);

/** @brief Store @p length as the length of the checkbox. @param self Not ::lh_null. */
void
lh_ui_checkbox_set_length(lh_ui_checkbox_t *self, lh_u16_t length);

/** @brief The changed of the checkbox. @param self Not ::lh_null. */
lh_ui_checkbox_changed_cb
lh_ui_checkbox_get_changed(const lh_ui_checkbox_t *self);

/** @brief The context of the checkbox. @param self Not ::lh_null. */
void *
lh_ui_checkbox_get_context(const lh_ui_checkbox_t *self);

/** @brief Store @p context as the context of the checkbox. @param self Not ::lh_null. */
void
lh_ui_checkbox_set_context(lh_ui_checkbox_t *self, void *context);

/** @brief Store @p text as the text of the checkbox. @param self Not ::lh_null. */
void
lh_ui_checkbox_set_text(lh_ui_checkbox_t *self, const char *text);

/** @brief Store @p checked as the checked of the checkbox. @param self Not ::lh_null. */
void
lh_ui_checkbox_set_checked(lh_ui_checkbox_t *self, lh_bool_t checked);

/** @brief Store @p changed as the changed of the checkbox. @param self Not ::lh_null. */
void
lh_ui_checkbox_set_changed(lh_ui_checkbox_t *self, lh_ui_checkbox_changed_cb changed);

void
lh_ui_checkbox_change_checked(lh_ui_checkbox_t *self, lh_bool_t checked);

void
lh_ui_checkbox_change_text(lh_ui_checkbox_t *self, const char *text, lh_u16_t length);

void
lh_ui_checkbox_bind_changed(lh_ui_checkbox_t *self, lh_ui_checkbox_changed_cb callback,
                            void *context);

void
lh_ui_checkbox_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                     const lh_math_rect_t *bounds, lh_bool_t focused);

void
lh_ui_checkbox_activate_object(lh_ui_object_t *object);

void
lh_ui_checkbox_init(lh_ui_checkbox_t *self, const lh_math_rect_t *bounds, const char *text,
                    lh_u16_t length, const lh_ui_style_t *style);

LH_COMPILER_EXTERN_C_END

#endif
