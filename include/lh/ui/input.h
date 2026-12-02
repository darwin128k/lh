/**
 * @file input.h
 * @brief ::lh_ui_input_t — device-independent actions pressed or held this frame.
 */

#ifndef LH_UI_INPUT_H
#define LH_UI_INPUT_H

#include <lh/core/bool.h>
#include <lh/ui/input/action.h>
#include <lh/ui/input/text/action.h>
#include <lh/ui/input/fields.h>
#include <lh/ui/input/pointer.h>
#include <lh/core/compiler/extern/c.h>

typedef struct lh_ui_input
{
    lh_ui_input_fields(lh_u8_t, lh_u32_t, lh_u8_t);
} lh_ui_input_t;

LH_COMPILER_EXTERN_C_BEGIN

lh_u8_t
lh_ui_input_get_pressed(const lh_ui_input_t *self);

lh_u8_t
lh_ui_input_get_held(const lh_ui_input_t *self);

/** @brief Unicode scalar for this frame, or zero when no text was entered. */
lh_u32_t
lh_ui_input_get_text_codepoint(const lh_ui_input_t *self);

/** @brief Set actions that began this frame (edge-triggered actions). */
void
lh_ui_input_set_pressed(lh_ui_input_t *self, lh_u8_t actions);

/** @brief Set actions currently held; scenes use directional holds for repeat. */
void
lh_ui_input_set_held(lh_ui_input_t *self, lh_u8_t actions);

/** @brief Editing command this frame, or ::LH_UI_TEXT_ACTION_NONE. */
lh_u8_t
lh_ui_input_get_text_action(const lh_ui_input_t *self);

/** @brief Store @p text_codepoint as the text codepoint of the input. @param self Not ::lh_null. */
void
lh_ui_input_set_text_codepoint(lh_ui_input_t *self, lh_u32_t text_codepoint);

/** @brief Store @p text_action as the text action of the input. @param self Not ::lh_null. */
void
lh_ui_input_set_text_action(lh_ui_input_t *self, lh_u8_t text_action);

/** @brief Set one Unicode scalar text event; invalid scalars become no event. */
void
lh_ui_input_set_text_codepoint_v(lh_ui_input_t *self, lh_u32_t codepoint);

/** @brief Set one platform-neutral text editing command; unknown values become none. */
void
lh_ui_input_set_text_action_v(lh_ui_input_t *self, lh_u8_t action);

void
lh_ui_input_init(lh_ui_input_t *self);

lh_bool_t
lh_ui_input_is_pressed(const lh_ui_input_t *self, lh_u8_t actions);

LH_COMPILER_EXTERN_C_END

#endif
