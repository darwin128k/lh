/**
 * @file backend.h
 * @brief The contract under system font discovery: ::lh_os_font_backend_t.
 *
 * What ::lh_os_font_t needs from below: locating a TrueType font file for a
 * generic family (`ui`, `serif`, `mono`) and style (`regular`, `bold`,
 * `italic`, `bold_italic`). On desktop operating systems the system backend
 * (`lh/os/font/backend/system.h`) searches the OS font directories / system
 * font registry; on an embedded board a host can plug in a custom ROM/flash
 * font table or leave slots ::lh_null.
 */

#ifndef LH_OS_FONT_BACKEND_H
#define LH_OS_FONT_BACKEND_H

#include <lh/os/font/backend/fields.h>
#include <lh/os/font/backend/find/fn.h>

/**
 * @struct lh_os_font_backend
 * @brief The slots a font discovery backend fills.
 */
struct lh_os_font_backend
{
    /** Members: ::lh_os_font_backend_fields. */
    lh_os_font_backend_fields(lh_os_font_backend_find_fn);
};

/** @copybrief lh_os_font_backend */
typedef struct lh_os_font_backend lh_os_font_backend_t;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The `find` slot of @p self (level 1).
 *
 * @param self The table; checked by ::lh_assert_runtime_ref.
 * @return The call, or ::lh_null when not provided.
 */
lh_os_font_backend_find_fn *
lh_os_font_backend_get_find(const lh_os_font_backend_t *self);

/**
 * @brief Store the `find` slot of @p self (level 1).
 *
 * @param self The table; checked by ::lh_assert_runtime_ref.
 * @param fn   The call, or ::lh_null when not provided.
 */
lh_void
lh_os_font_backend_set_find(lh_os_font_backend_t *self, lh_os_font_backend_find_fn *fn);

/**
 * @brief Clear all slots of @p self to ::lh_null (level 2).
 *
 * @param self The table; checked by ::lh_assert_runtime_ref.
 */
lh_void
lh_os_font_backend_init(lh_os_font_backend_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_FONT_BACKEND_H */
