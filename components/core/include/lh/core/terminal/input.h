/**
 * @file input.h
 * @brief ::lh_terminal_input_t -- what is typed at a terminal, as input events.
 *
 * A terminal sends bytes: a letter in UTF-8, Ctrl+C as `0x03`, the left arrow as `ESC [ D`.
 * Here they become the ::lh_input_event_t that a window gives, so the same code can take
 * keys from both, and a board from a serial line.
 *
 * Bytes come one at a time and a key may be cut anywhere between them. Everything kept in
 * between is in the struct: no heap, no clock, no reading of its own.
 *
 * **The Escape key** is the one thing that bytes alone do not tell: it sends the `ESC` that
 * every sequence starts with. When ::lh_terminal_input_is_waiting and nothing came for a
 * moment (some 50 ms), the caller says so with ::lh_terminal_input_finish.
 *
 * What a terminal does not tell is not in the events: a key going up, a repetition, a
 * modifier alone. The space bar comes as text. Keys without a ::lh_key_t, such as F1, and
 * answers of the terminal are read over and give no event.
 *
 * @code{.c}
 * lh_input_event_t event;
 *
 * if (lh_terminal_input_put(&input, byte, now, &event))
 * {
 *     on_input(context, &event);
 * }
 * @endcode
 */

#ifndef LH_TERMINAL_INPUT_H
#define LH_TERMINAL_INPUT_H

#include <lh/core/input/event.h>
#include <lh/core/size.h>
#include <lh/core/terminal/input/fields.h>
#include <lh/core/terminal/input/phase.h>

/**
 * @def LH_TERMINAL_INPUT_PARAMS_MAX
 * @brief How many numbers of a sequence are kept: which key, and the modifiers.
 */
#define LH_TERMINAL_INPUT_PARAMS_MAX 2U

/**
 * @def LH_TERMINAL_INPUT_BYTES_MAX
 * @brief The longest character in UTF-8, in bytes.
 */
#define LH_TERMINAL_INPUT_BYTES_MAX 4U

/**
 * @struct lh_terminal_input
 * @brief A key that has not come whole yet.
 */
struct lh_terminal_input
{
    /** Members: ::lh_terminal_input_fields. */
    lh_terminal_input_fields(lh_terminal_input_phase_t, lh_uint_t, LH_TERMINAL_INPUT_PARAMS_MAX,
                             LH_TERMINAL_INPUT_BYTES_MAX);
};
/** @copybrief lh_terminal_input */
typedef struct lh_terminal_input lh_terminal_input_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief What the next byte belongs to (level 1). */
lh_terminal_input_phase_t
lh_terminal_input_get_phase(const lh_terminal_input_t *self);

/** @brief Store what the next byte belongs to (level 1). */
lh_void
lh_terminal_input_set_phase(lh_terminal_input_t *self, lh_terminal_input_phase_t phase);

/** @brief Whether Alt is held for the character being read (level 1). */
lh_bool_t
lh_terminal_input_has_alt(const lh_terminal_input_t *self);

/** @brief Store whether Alt is held for the character being read (level 1). */
lh_void
lh_terminal_input_set_alt(lh_terminal_input_t *self, lh_bool_t alt);

/** @brief Whether the last byte was a carriage return (level 1). */
lh_bool_t
lh_terminal_input_is_returned(const lh_terminal_input_t *self);

/** @brief Store whether the last byte was a carriage return (level 1). */
lh_void
lh_terminal_input_set_returned(lh_terminal_input_t *self, lh_bool_t returned);

/** @brief The numbers of the sequence, ::LH_TERMINAL_INPUT_PARAMS_MAX of them (level 1). */
lh_uint_t *
lh_terminal_input_get_params_mut(lh_terminal_input_t *self);

/** @brief Which number is being read; ::LH_TERMINAL_INPUT_PARAMS_MAX for one too many (level 1). */
lh_usize_t
lh_terminal_input_get_param(const lh_terminal_input_t *self);

/** @brief Store which number is being read (level 1). */
lh_void
lh_terminal_input_set_param(lh_terminal_input_t *self, lh_usize_t param);

/** @brief The bytes of the character, room for ::LH_TERMINAL_INPUT_BYTES_MAX (level 1). */
lh_char_t *
lh_terminal_input_get_bytes_mut(lh_terminal_input_t *self);

/** @brief How many bytes of the character have come (level 1). */
lh_usize_t
lh_terminal_input_get_size(const lh_terminal_input_t *self);

/** @brief Store how many bytes of the character have come (level 1). */
lh_void
lh_terminal_input_set_size(lh_terminal_input_t *self, lh_usize_t size);

/**
 * @brief Start, or forget a key that came in part.
 */
lh_void
lh_terminal_input_init(lh_terminal_input_t *self);

/**
 * @brief Whether a key came in part, so that only the next byte or a pause decides it.
 */
lh_bool_t
lh_terminal_input_is_waiting(const lh_terminal_input_t *self);

/**
 * @brief Begin the numbers of a sequence.
 */
lh_void
lh_terminal_input_begin_sequence(lh_terminal_input_t *self);

/**
 * @brief Take the last byte of a sequence and end it.
 *
 * @param self   The input; its numbers are read.
 * @param letter The last byte.
 * @param time   When it came.
 * @param event  Filled when the sequence is a key.
 * @return Whether @p event was filled.
 */
lh_bool_t
lh_terminal_input_end_sequence(lh_terminal_input_t *self, lh_char_t letter, lh_tick_t time,
                               lh_input_event_t *event);

/**
 * @brief Take one byte after `ESC [`.
 *
 * @return Whether @p event was filled, by the last byte of a sequence that is a key.
 */
lh_bool_t
lh_terminal_input_put_sequence(lh_terminal_input_t *self, lh_char_t ch, lh_tick_t time,
                               lh_input_event_t *event);

/**
 * @brief Take one byte of a character.
 *
 * Bytes that are no UTF-8 are left out, and so are the control characters above ASCII: a
 * terminal that got one back would obey it.
 *
 * @return Whether @p event was filled, by the last byte of a character.
 */
lh_bool_t
lh_terminal_input_put_text(lh_terminal_input_t *self, lh_char_t ch, lh_tick_t time,
                           lh_input_event_t *event);

/**
 * @brief Take one byte from the terminal.
 *
 * @param self  The input; checked by ::lh_assert_runtime_ref.
 * @param ch    The byte.
 * @param time  When it came, for the event; `0` where there is no clock.
 * @param event Filled when the byte completes a key or a character, otherwise left alone.
 * @return Whether @p event was filled. One byte never makes more than one event.
 */
lh_bool_t
lh_terminal_input_put(lh_terminal_input_t *self, lh_char_t ch, lh_tick_t time,
                      lh_input_event_t *event);

/**
 * @brief Say that nothing more came for a moment.
 *
 * A lone `ESC` is then the Escape key. Anything else that came in part is forgotten.
 *
 * @param self  The input.
 * @param time  When, for the event.
 * @param event Filled for the Escape key, otherwise left alone.
 * @return Whether @p event was filled.
 */
lh_bool_t
lh_terminal_input_finish(lh_terminal_input_t *self, lh_tick_t time, lh_input_event_t *event);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TERMINAL_INPUT_H */
