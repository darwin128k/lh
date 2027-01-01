/**
 * @file code.c
 * @brief Implementation of `lh/core/terminal/input/code.h`.
 */

#include <lh/core/terminal/input/code.h>

#include <lh/core/char/map.h>

lh_key_t
lh_terminal_input_code_get_key(lh_u32_t code)
{
    switch (code)
    {
    case lh_char_map_cr:
    case lh_char_map_lf:
        return lh_key_enter;
    case lh_char_map_ht:
        return lh_key_tab;
    case lh_char_map_bs:
    case lh_char_map_del:
        return lh_key_backspace;
    default:
        return lh_key_other;
    }
}

lh_void
lh_terminal_input_code_get_event(lh_input_event_t *event, lh_u32_t code, lh_bool_t alt,
                                 lh_tick_t time)
{
    const lh_key_t key = lh_terminal_input_code_get_key(code);
    lh_input_mods_t mods = lh_input_mods_if(alt, LH_INPUT_MODS_ALT);

    if (key != lh_key_other)
    {
        lh_input_event_init_key(event, key, lh_bool_true, lh_bool_false, 0U, time);
    }
    else
    {
        if (alt)
        {
            lh_input_event_init_key(event, key, lh_bool_true, lh_bool_false, 0U, time);
            lh_input_event_set_code(event, code);
        }
        else
        {
            lh_input_event_init_text(event, code, time);
        }
        mods |= lh_input_mods_if(code < lh_char_map_space, LH_INPUT_MODS_CONTROL);
    }
    lh_input_event_set_mods(event, mods);
}
