/**
 * @file style.h
 * @brief Colour and attributes of the text that follows.
 *
 * Each call changes one thing and leaves the others; ::lh_terminal_style_reset ends them
 * all. A program that stops without it leaves its colours to the next one.
 *
 * @code{.c}
 * lh_terminal_style_set_foreground(writer, lh_terminal_style_color_red);
 * lh_io_writer_write_all(writer, "failed", 6U);
 * lh_terminal_style_reset(writer);
 * @endcode
 */

#ifndef LH_TERMINAL_STYLE_H
#define LH_TERMINAL_STYLE_H

#include <lh/core/terminal/sequence.h>
#include <lh/core/terminal/style/attribute.h>
#include <lh/core/terminal/style/color.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The number of SGR that draws the text in @p color; ten more is the background.
 *
 * @param color One of the sixteen; checked by ::lh_assert_runtime_ifn.
 */
lh_uint_t
lh_terminal_style_get_color_code(lh_terminal_style_color_t color);

/**
 * @brief Draw the text in @p color.
 * @return ::lh_bool_true when it was written whole.
 */
lh_bool_t
lh_terminal_style_set_foreground(lh_io_writer_t *writer, lh_terminal_style_color_t color);

/**
 * @brief Draw @p color behind the text.
 * @return ::lh_bool_true when it was written whole.
 */
lh_bool_t
lh_terminal_style_set_background(lh_io_writer_t *writer, lh_terminal_style_color_t color);

/**
 * @brief Add @p attribute to those already on.
 * @return ::lh_bool_true when it was written whole.
 */
lh_bool_t
lh_terminal_style_add_attribute(lh_io_writer_t *writer, lh_terminal_style_attribute_t attribute);

/**
 * @brief The terminal's own colours and no attribute.
 * @return ::lh_bool_true when it was written whole.
 */
lh_bool_t
lh_terminal_style_reset(lh_io_writer_t *writer);

/**
 * @brief Write a number of SGR, the sequence for all of the above, as it is.
 *
 * For what has no name here, such as the end of a single attribute.
 *
 * @return ::lh_bool_true when it was written whole.
 */
lh_bool_t
lh_terminal_style_write(lh_io_writer_t *writer, lh_uint_t code);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TERMINAL_STYLE_H */
