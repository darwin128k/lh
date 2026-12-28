/**
 * @file font.h
 * @brief Portable system font discovery facade over ::lh_os_font_backend_t:
 *        ::lh_os_font_t.
 *
 * Holds a non-owning pointer to a backend table and its opaque context.
 * Compiles and runs identically with or without an operating system: an
 * uninstalled backend or a missing slot safely returns ::lh_bool_false.
 */

#ifndef LH_OS_FONT_H
#define LH_OS_FONT_H

#include <lh/os/font/backend.h>
#include <lh/os/font/fields.h>

/**
 * @struct lh_os_font
 * @brief Non-owning handle pairing a font discovery backend table with its context.
 */
struct lh_os_font
{
    /** Members: ::lh_os_font_fields. */
    lh_os_font_fields(lh_os_font_backend_t, lh_ptr);
};

/** @copybrief lh_os_font */
typedef struct lh_os_font lh_os_font_t;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Installed backend table of @p self (level 1), or ::lh_null.
 *
 * @param self Font discovery instance; checked by ::lh_assert_runtime_ref.
 */
const lh_os_font_backend_t *
lh_os_font_get_backend(const lh_os_font_t *self);

/**
 * @brief Store the backend table of @p self (level 1).
 *
 * @param self    Font discovery instance; checked by ::lh_assert_runtime_ref.
 * @param backend Non-owning backend table, or ::lh_null to detach.
 */
lh_void
lh_os_font_set_backend(lh_os_font_t *self, const lh_os_font_backend_t *backend);

/**
 * @brief Opaque backend context of @p self (level 1), or ::lh_null.
 *
 * @param self Font discovery instance; checked by ::lh_assert_runtime_ref.
 */
lh_ptr
lh_os_font_get_context(const lh_os_font_t *self);

/**
 * @brief Store the opaque backend context of @p self (level 1).
 *
 * @param self    Font discovery instance; checked by ::lh_assert_runtime_ref.
 * @param context Caller-owned backend context passed to every slot call.
 */
lh_void
lh_os_font_set_context(lh_os_font_t *self, lh_ptr context);

/**
 * @brief Initialize @p self with @p backend and @p context (level 2).
 *
 * @param self    Font discovery instance; checked by ::lh_assert_runtime_ref.
 * @param backend Non-owning backend table, or ::lh_null.
 * @param context Caller-owned backend context, or ::lh_null.
 */
lh_void
lh_os_font_init(lh_os_font_t *self, const lh_os_font_backend_t *backend, lh_ptr context);

/**
 * @brief Locate a system TrueType font file matching @p family and @p style (level 2).
 *
 * @param self     Font discovery instance; checked by ::lh_assert_runtime_ref.
 * @param family   Requested font family.
 * @param style    Requested font style.
 * @param out_path Caller-owned string receiving the UTF-8 path; checked by
 *                 ::lh_assert_runtime_ref.
 * @return ::lh_bool_true when a matching font file was found; ::lh_bool_false otherwise.
 */
lh_bool_t
lh_os_font_try_find(const lh_os_font_t *self, lh_os_font_family_t family, lh_os_font_style_t style,
                    lh_str_t *out_path);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_FONT_H */
