/**
 * @file text.h
 * @brief Is every byte of a cell printable ASCII? — how XPORT tells text from numbers.
 *
 * The NAMESTR record of a SAS XPORT v5 variable says how many bytes the
 * variable takes, not whether those bytes are text or a number, and the files
 * the public-health data is published in leave that out. The reader decides by
 * looking at the data: a column whose cells are all printable ASCII is text,
 * anything else is an IBM System/360 number (::lh_xpt_ibm_get_value).
 *
 * "Printable" is the closed range `0x20..0x7E`, space included and `DEL`
 * excluded. One cell is not enough to decide — the first byte of a number
 * lands in that range by chance — so the caller checks a run of cells; the
 * first byte outside the range is enough to call the column numeric.
 *
 * The brick owns nothing: it reads the bytes of the view it is given and
 * answers. It sits under ::lh_xpt_scan_variable_kind, which walks the
 * observations of one column.
 */

#ifndef LH_XPT_TEXT_H
#define LH_XPT_TEXT_H

#include <lh/core/memory/view.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief True when every byte of @p self is printable ASCII (`0x20..0x7E`).
 *
 * @param self Valid view over the bytes to test; an empty view has no byte
 *             outside the range and is printable.
 * @return ::lh_bool_true when no byte falls outside `0x20..0x7E`,
 *         ::lh_bool_false as soon as one does.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_bool_t
lh_xpt_text_is_printable(const lh_memory_view_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_XPT_TEXT_H */
