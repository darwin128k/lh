/**
 * @file sequence.h
 * @brief Which key and which modifiers a sequence from a terminal means.
 *
 * Terminals agree on the arrows and not on the rest: Home is `ESC [ H`, `ESC O H`,
 * `ESC [ 1 ~` or `ESC [ 7 ~`. All of them are known here, so nobody has to ask which
 * terminal it is.
 */

#ifndef LH_TERMINAL_INPUT_SEQUENCE_H
#define LH_TERMINAL_INPUT_SEQUENCE_H

#include <lh/core/char.h>
#include <lh/core/input/mods.h>
#include <lh/core/key.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The key of a sequence.
 *
 * @param letter The last byte of the sequence.
 * @param number Its first number, `0` when it has none; read only for `~`.
 * @return The key, ::lh_key_other for a sequence that is none of ::lh_key_t.
 */
lh_key_t
lh_terminal_input_sequence_get_key(lh_char_t letter, lh_uint_t number);

/**
 * @brief The modifiers of a sequence.
 *
 * @param number Its second number: one more than the sum of Shift `1`, Alt `2`,
 *               Control `4` and Meta `8`; `0` when it has none.
 * @return A set of `LH_INPUT_MODS_*`.
 */
lh_input_mods_t
lh_terminal_input_sequence_get_mods(lh_uint_t number);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TERMINAL_INPUT_SEQUENCE_H */
