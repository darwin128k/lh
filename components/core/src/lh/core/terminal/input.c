/**
 * @file input.c
 * @brief Implementation of `lh/core/terminal/input.h`.
 */

#include <lh/core/terminal/input.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/attribute/unused.h>
#include <lh/core/char/digit.h>
#include <lh/core/str/utf8.h>
#include <lh/core/terminal/input/code.h>
#include <lh/core/terminal/input/sequence.h>

/** The control characters above ASCII: `0x80` up to here. */
#define LH_TERMINAL_INPUT_CONTROL_LAST 0x9FU

lh_terminal_input_phase_t
lh_terminal_input_get_phase(const lh_terminal_input_t *self)
{
    lh_assert_runtime_ref(self);
    return self->phase;
}

lh_void
lh_terminal_input_set_phase(lh_terminal_input_t *self, lh_terminal_input_phase_t phase)
{
    lh_assert_runtime_ref(self);
    self->phase = phase;
}

lh_bool_t
lh_terminal_input_has_alt(const lh_terminal_input_t *self)
{
    lh_assert_runtime_ref(self);
    return self->alt;
}

lh_void
lh_terminal_input_set_alt(lh_terminal_input_t *self, lh_bool_t alt)
{
    lh_assert_runtime_ref(self);
    self->alt = alt;
}

lh_bool_t
lh_terminal_input_is_returned(const lh_terminal_input_t *self)
{
    lh_assert_runtime_ref(self);
    return self->returned;
}

lh_void
lh_terminal_input_set_returned(lh_terminal_input_t *self, lh_bool_t returned)
{
    lh_assert_runtime_ref(self);
    self->returned = returned;
}

lh_uint_t *
lh_terminal_input_get_params_mut(lh_terminal_input_t *self)
{
    lh_assert_runtime_ref(self);
    return self->params;
}

lh_usize_t
lh_terminal_input_get_param(const lh_terminal_input_t *self)
{
    lh_assert_runtime_ref(self);
    return self->param;
}

lh_void
lh_terminal_input_set_param(lh_terminal_input_t *self, lh_usize_t param)
{
    lh_assert_runtime_ref(self);
    self->param = param;
}

lh_char_t *
lh_terminal_input_get_bytes_mut(lh_terminal_input_t *self)
{
    lh_assert_runtime_ref(self);
    return self->bytes;
}

lh_usize_t
lh_terminal_input_get_size(const lh_terminal_input_t *self)
{
    lh_assert_runtime_ref(self);
    return self->size;
}

lh_void
lh_terminal_input_set_size(lh_terminal_input_t *self, lh_usize_t size)
{
    lh_assert_runtime_ref(self);
    self->size = size;
}

lh_void
lh_terminal_input_init(lh_terminal_input_t *self)
{
    lh_terminal_input_set_phase(self, lh_terminal_input_phase_text);
    lh_terminal_input_set_alt(self, lh_bool_false);
    lh_terminal_input_set_returned(self, lh_bool_false);
    lh_terminal_input_set_param(self, 0U);
    lh_terminal_input_set_size(self, 0U);
}

lh_bool_t
lh_terminal_input_is_waiting(const lh_terminal_input_t *self)
{
    return lh_terminal_input_get_phase(self) != lh_terminal_input_phase_text ||
                   lh_terminal_input_get_size(self) != 0U
               ? lh_bool_true
               : lh_bool_false;
}

lh_void
lh_terminal_input_begin_sequence(lh_terminal_input_t *self)
{
    lh_uint_t *params = lh_terminal_input_get_params_mut(self);

    for (lh_usize_t i = 0U; i < LH_TERMINAL_INPUT_PARAMS_MAX; ++i)
    {
        params[i] = 0U;
    }
    lh_terminal_input_set_param(self, 0U);
}

lh_bool_t
lh_terminal_input_end_sequence(lh_terminal_input_t *self, lh_char_t letter, lh_tick_t time,
                               lh_input_event_t *event)
{
    const lh_uint_t *params = lh_terminal_input_get_params_mut(self);
    const lh_key_t key = lh_terminal_input_sequence_get_key(letter, params[0]);
    lh_input_mods_t mods = lh_terminal_input_sequence_get_mods(params[1]);

    lh_terminal_input_set_phase(self, lh_terminal_input_phase_text);
    if (key == lh_key_other)
    {
        return lh_bool_false;
    }
    /* Shift and Tab have a letter of their own and no number. */
    mods |= lh_input_mods_if(letter == lh_char_map_capital_z, LH_INPUT_MODS_SHIFT);
    lh_input_event_init_key(event, key, lh_bool_true, lh_bool_false, 0U, time);
    lh_input_event_set_mods(event, mods);
    return lh_bool_true;
}

lh_bool_t
lh_terminal_input_put_sequence(lh_terminal_input_t *self, lh_char_t ch, lh_tick_t time,
                               lh_input_event_t *event)
{
    const lh_usize_t param = lh_terminal_input_get_param(self);

    if (lh_char_is_digit(ch))
    {
        if (param < LH_TERMINAL_INPUT_PARAMS_MAX)
        {
            /* A number too long to be a key stays at what fitted. */
            LH_ATTRIBUTE_UNUSED(lh_char_digit_accumulate(
                lh_terminal_input_get_params_mut(self) + param, lh_char_to_digit(ch)));
        }
        return lh_bool_false;
    }
    if (ch == lh_char_map_semicolon)
    {
        if (param < LH_TERMINAL_INPUT_PARAMS_MAX)
        {
            lh_terminal_input_set_param(self, param + 1U);
        }
        return lh_bool_false;
    }
    if (ch < lh_char_map_at)
    {
        /* A mark such as `?`: an answer of the terminal and no key. */
        lh_terminal_input_set_phase(self, lh_terminal_input_phase_skipped);
        return lh_bool_false;
    }
    if (ch == lh_char_map_lbracket)
    {
        /* F1 to F5 on the console of Linux: `ESC [ [` and one letter more. */
        lh_terminal_input_set_phase(self, lh_terminal_input_phase_dropped);
        return lh_bool_false;
    }
    return lh_terminal_input_end_sequence(self, ch, time, event);
}

lh_bool_t
lh_terminal_input_put_text(lh_terminal_input_t *self, lh_char_t ch, lh_tick_t time,
                           lh_input_event_t *event)
{
    lh_char_t *bytes = lh_terminal_input_get_bytes_mut(self);
    lh_usize_t size = lh_terminal_input_get_size(self);

    if (size != 0U && !lh_str_utf8_is_continuation(lh_cast_static(lh_byte_t, ch)))
    {
        /* The character before was cut short; this byte starts the next one. */
        lh_terminal_input_set_alt(self, lh_bool_false);
        size = 0U;
    }
    bytes[size++] = ch;

    const lh_usize_t needed = lh_str_utf8_get_lead_size_v(lh_cast_static(lh_byte_t, bytes[0]));

    if (size < needed)
    {
        lh_terminal_input_set_size(self, size);
        return lh_bool_false;
    }

    const lh_bool_t alt = lh_terminal_input_has_alt(self);
    lh_u32_t code = 0U;
    lh_u32_t taken = 0U;

    lh_terminal_input_set_size(self, 0U);
    lh_terminal_input_set_alt(self, lh_bool_false);
    if (!lh_str_utf8_try_decode(bytes, size, 0U, lh_addr_of(code), lh_addr_of(taken)) ||
        (code > lh_char_map_del && code <= LH_TERMINAL_INPUT_CONTROL_LAST))
    {
        return lh_bool_false;
    }
    lh_terminal_input_code_get_event(event, code, alt, time);
    return lh_bool_true;
}

lh_bool_t
lh_terminal_input_put(lh_terminal_input_t *self, lh_char_t ch, lh_tick_t time,
                      lh_input_event_t *event)
{
    lh_terminal_input_phase_t phase = lh_terminal_input_get_phase(self);
    const lh_bool_t returned = lh_terminal_input_is_returned(self);

    lh_terminal_input_set_returned(self, ch == lh_char_map_cr ? lh_bool_true : lh_bool_false);
    if (ch == lh_char_map_esc)
    {
        /* A second one tells that the first was the key. */
        const lh_bool_t is_key = lh_terminal_input_finish(self, time, event);

        lh_terminal_input_set_phase(self, lh_terminal_input_phase_escape);
        return is_key;
    }
    if (phase != lh_terminal_input_phase_text && phase != lh_terminal_input_phase_escape &&
        (ch < lh_char_map_space || ch >= lh_char_map_del))
    {
        /* No sequence has such a byte: it was cut short, and this is something new. */
        phase = lh_terminal_input_phase_text;
    }
    lh_terminal_input_set_phase(self, lh_terminal_input_phase_text);
    switch (phase)
    {
    case lh_terminal_input_phase_escape:
        if (ch == lh_char_map_lbracket || ch == lh_char_map_capital_o)
        {
            lh_terminal_input_begin_sequence(self);
            lh_terminal_input_set_phase(self, ch == lh_char_map_lbracket
                                                  ? lh_terminal_input_phase_sequence
                                                  : lh_terminal_input_phase_single);
            return lh_bool_false;
        }
        lh_terminal_input_set_alt(self, lh_bool_true);
        return lh_terminal_input_put_text(self, ch, time, event);
    case lh_terminal_input_phase_sequence:
        lh_terminal_input_set_phase(self, phase);
        return lh_terminal_input_put_sequence(self, ch, time, event);
    case lh_terminal_input_phase_single:
        return lh_terminal_input_end_sequence(self, ch, time, event);
    case lh_terminal_input_phase_skipped:
        if (ch < lh_char_map_at)
        {
            lh_terminal_input_set_phase(self, phase);
        }
        return lh_bool_false;
    case lh_terminal_input_phase_dropped:
        return lh_bool_false;
    case lh_terminal_input_phase_text:
    default:
        if (returned && ch == lh_char_map_lf)
        {
            return lh_bool_false;
        }
        return lh_terminal_input_put_text(self, ch, time, event);
    }
}

lh_bool_t
lh_terminal_input_finish(lh_terminal_input_t *self, lh_tick_t time, lh_input_event_t *event)
{
    const lh_bool_t is_key = lh_terminal_input_get_phase(self) == lh_terminal_input_phase_escape
                                 ? lh_bool_true
                                 : lh_bool_false;

    lh_terminal_input_set_phase(self, lh_terminal_input_phase_text);
    lh_terminal_input_set_alt(self, lh_bool_false);
    lh_terminal_input_set_size(self, 0U);
    if (is_key)
    {
        lh_input_event_init_key(event, lh_key_escape, lh_bool_true, lh_bool_false, 0U, time);
    }
    return is_key;
}
