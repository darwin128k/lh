/**
 * @file phase.h
 * @brief What the next byte from a terminal belongs to.
 */

#ifndef LH_TERMINAL_INPUT_PHASE_H
#define LH_TERMINAL_INPUT_PHASE_H

/**
 * @brief Where ::lh_terminal_input_t stands between two bytes.
 */
typedef enum lh_terminal_input_phase
{
    lh_terminal_input_phase_text = 0, /**< A character, or the rest of one. */
    lh_terminal_input_phase_escape,   /**< `ESC` came: the key itself, Alt, or a sequence. */
    lh_terminal_input_phase_sequence, /**< After `ESC [`: numbers, then a letter. */
    lh_terminal_input_phase_single,   /**< After `ESC O`: one letter. */
    lh_terminal_input_phase_skipped,  /**< In a sequence that is no key, up to its letter. */
    lh_terminal_input_phase_dropped   /**< One more byte of a sequence that is no key. */
} lh_terminal_input_phase_t;          /**< What the next byte belongs to. */

#endif /* LH_TERMINAL_INPUT_PHASE_H */
