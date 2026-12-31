/**
 * @file kind.h
 * @brief What an ::lh_xpt_variable_t column holds: numbers or text.
 */

#ifndef LH_XPT_VARIABLE_KIND_H
#define LH_XPT_VARIABLE_KIND_H

#include <lh/core/numeric/fixed/types.h>

/**
 * @typedef lh_xpt_variable_kind_t
 * @brief Discriminator of ::lh_xpt_variable_t. Alias for ::lh_u8_t; values are
 *        the `lh_xpt_variable_kind_*` constants below.
 */
typedef lh_u8_t lh_xpt_variable_kind_t;

/**
 * @def lh_xpt_variable_kind_numeric
 * @brief The column holds IBM System/360 numbers (::lh_xpt_ibm_get_value), one
 *        missing-value dot included.
 */
#define lh_xpt_variable_kind_numeric 0U

/**
 * @def lh_xpt_variable_kind_character
 * @brief The column holds text, padded with spaces up to the variable length.
 */
#define lh_xpt_variable_kind_character 1U

#endif /* LH_XPT_VARIABLE_KIND_H */
