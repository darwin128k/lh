/**
 * @file sequence.c
 * @brief Implementation of `lh/core/terminal/input/sequence.h`.
 */

#include <lh/core/terminal/input/sequence.h>

#include <lh/core/char/map.h>

/** The bits of the second number, once the one on top is taken off. */
#define LH_TERMINAL_INPUT_SEQUENCE_SHIFT 1U
#define LH_TERMINAL_INPUT_SEQUENCE_ALT 2U
#define LH_TERMINAL_INPUT_SEQUENCE_CONTROL 4U
#define LH_TERMINAL_INPUT_SEQUENCE_META 8U

lh_key_t
lh_terminal_input_sequence_get_key(lh_char_t letter, lh_uint_t number)
{
    switch (letter)
    {
    case lh_char_map_capital_a:
        return lh_key_up;
    case lh_char_map_capital_b:
        return lh_key_down;
    case lh_char_map_capital_c:
        return lh_key_right;
    case lh_char_map_capital_d:
        return lh_key_left;
    case lh_char_map_capital_f:
        return lh_key_end;
    case lh_char_map_capital_h:
        return lh_key_home;
    case lh_char_map_capital_m: /* Enter of the number pad, after ESC O. */
        return lh_key_enter;
    case lh_char_map_capital_z: /* Shift and Tab. */
        return lh_key_tab;
    case lh_char_map_tilde:
        break;
    default:
        return lh_key_other;
    }
    switch (number)
    {
    case 1U:
    case 7U:
        return lh_key_home;
    case 3U:
        return lh_key_delete;
    case 4U:
    case 8U:
        return lh_key_end;
    case 5U:
        return lh_key_page_up;
    case 6U:
        return lh_key_page_down;
    default:
        return lh_key_other;
    }
}

lh_input_mods_t
lh_terminal_input_sequence_get_mods(lh_uint_t number)
{
    const lh_uint_t held = number == 0U ? 0U : number - 1U;
    lh_input_mods_t mods = LH_INPUT_MODS_NONE;

    mods |= lh_input_mods_if((held & LH_TERMINAL_INPUT_SEQUENCE_SHIFT) != 0U, LH_INPUT_MODS_SHIFT);
    mods |= lh_input_mods_if((held & LH_TERMINAL_INPUT_SEQUENCE_ALT) != 0U, LH_INPUT_MODS_ALT);
    mods |=
        lh_input_mods_if((held & LH_TERMINAL_INPUT_SEQUENCE_CONTROL) != 0U, LH_INPUT_MODS_CONTROL);
    mods |= lh_input_mods_if((held & LH_TERMINAL_INPUT_SEQUENCE_META) != 0U, LH_INPUT_MODS_META);
    return mods;
}
