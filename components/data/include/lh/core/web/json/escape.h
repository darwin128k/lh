/**
 * @file escape.h
 * @brief JSON string escaping: which characters a string cannot hold as they
 *        are, and how much of a text goes before the first of them.
 *
 * RFC 8259 lets every byte stand for itself inside a string except `"`, `\`
 * and the control characters below 0x20. The writer has to escape these, and
 * the reader has to stop at them: `"` ends the string, `\` starts an escape
 * and a bare control character is an error. So both sides ask the same
 * question — how long is the plain run here — and copy that run at once.
 *
 * Example usage:
 * @code{.c}
 * lh_web_json_escape_get_plain_size(lh_str_view_lit("abc\"def")); // 3
 * lh_web_json_escape_get_plain_size(lh_str_view_lit("abc"));      // 3, the whole text
 * @endcode
 *
 * @see lh/core/web/json/reader.h
 * @see lh/core/web/json/writer.h
 */

#ifndef LH_WEB_JSON_ESCAPE_H
#define LH_WEB_JSON_ESCAPE_H

#include <lh/core/str.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief True when @p ch cannot stand for itself inside a string: `"`, `\`
 *        and every control character below 0x20.
 */
lh_bool_t
lh_web_json_escape_is_needed(lh_char_t ch);

/**
 * @brief How many characters @p text starts with before the first one that
 *        ::lh_web_json_escape_is_needed.
 *
 * Reads a machine word at a time, so a long plain string costs a fraction of
 * a cycle per byte.
 *
 * @param text Text to look at; may be empty.
 * @return Size of the plain run: `0` when the first character already needs an
 *         escape, the size of @p text when none does.
 */
lh_usize_t
lh_web_json_escape_get_plain_size(lh_str_view_t text);

LH_COMPILER_EXTERN_C_END

#endif /* LH_WEB_JSON_ESCAPE_H */
