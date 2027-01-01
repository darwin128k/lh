/**
 * @file code.h
 * @brief What one character typed at a terminal is as an input event.
 */

#ifndef LH_TERMINAL_INPUT_CODE_H
#define LH_TERMINAL_INPUT_CODE_H

#include <lh/core/input/event.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The key that sends @p code: Enter, Tab or Backspace.
 *
 * A terminal cannot tell them from Ctrl+M, Ctrl+J, Ctrl+I and Ctrl+H. Backspace is `0x08`
 * on some terminals and `0x7F` on others, so it is both.
 *
 * @return The key, ::lh_key_other for every other character.
 */
lh_key_t
lh_terminal_input_code_get_key(lh_u32_t code);

/**
 * @brief Make the event of the character @p code.
 *
 * - Enter, Tab and Backspace are ::lh_input_kind_key_down with their key;
 * - Ctrl and a letter is ::lh_input_kind_text with the control character, `0x03` for
 *   Ctrl+C, and ::LH_INPUT_MODS_CONTROL;
 * - with Alt it is ::lh_input_kind_key_down of ::lh_key_other with the character in `code`
 *   and ::LH_INPUT_MODS_ALT, so that no text field types it;
 * - anything else is ::lh_input_kind_text.
 *
 * @param event The event to fill.
 * @param code  The code point.
 * @param alt   Whether Alt was held.
 * @param time  When it was typed.
 */
lh_void
lh_terminal_input_code_get_event(lh_input_event_t *event, lh_u32_t code, lh_bool_t alt,
                                 lh_tick_t time);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TERMINAL_INPUT_CODE_H */
