/**
 * @file fields.h
 * @brief Member fields of ::lh_terminal_input_t.
 */

#ifndef LH_TERMINAL_INPUT_FIELDS_H
#define LH_TERMINAL_INPUT_FIELDS_H

/**
 * @def lh_terminal_input_fields(phase_type, param_type, params_max, bytes_max)
 * @brief What is kept between two bytes:
 *
 * - `phase` -- what the next byte belongs to;
 * - `alt` -- `ESC` came before the character that is being read;
 * - `returned` -- the last byte was a carriage return, whose line feed is no second Enter;
 * - `params`, `param` -- the numbers of a sequence, and which one is being read;
 * - `bytes`, `size` -- the character read so far.
 *
 * @param phase_type ::lh_terminal_input_phase_t.
 * @param param_type ::lh_uint_t.
 * @param params_max ::LH_TERMINAL_INPUT_PARAMS_MAX.
 * @param bytes_max  ::LH_TERMINAL_INPUT_BYTES_MAX.
 */
#define lh_terminal_input_fields(phase_type, param_type, params_max, bytes_max)                    \
    phase_type phase;                                                                              \
    lh_bool_t alt;                                                                                 \
    lh_bool_t returned;                                                                            \
    param_type params[params_max];                                                                 \
    lh_usize_t param;                                                                              \
    lh_char_t bytes[bytes_max];                                                                    \
    lh_usize_t size

#endif /* LH_TERMINAL_INPUT_FIELDS_H */
