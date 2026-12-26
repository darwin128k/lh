/**
 * @file surface.h
 * @brief A non-owning packed pixel view for presenting a window surface.
 *
 * Pixels are top-down rows of straight-alpha R, G, B, A bytes, four bytes per
 * pixel. The stride is the byte distance between rows and may include padding.
 */

#ifndef LH_OS_WINDOW_SURFACE_H
#define LH_OS_WINDOW_SURFACE_H

#include <lh/core/bool.h>
#include <lh/core/byte/ptr.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/size.h>
#include <lh/os/window/surface/fields.h>

struct lh_os_window_surface
{
    /** Members: ::lh_os_window_surface_fields. */
    lh_os_window_surface_fields(const lh_byte_t *, lh_u32_t, lh_u32_t, lh_usize_t);
};
typedef struct lh_os_window_surface lh_os_window_surface_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The first byte of the surface's top row. @param self Surface; not null. */
const lh_byte_t *
lh_os_window_surface_get_pixels(const lh_os_window_surface_t *self);
/** @brief Store the first byte of the surface's top row. @param self Surface; not null. @param
 * pixels New non-owning pointer. */
lh_void
lh_os_window_surface_set_pixels(lh_os_window_surface_t *self, const lh_byte_t *pixels);
/** @brief The surface width in pixels. @param self Surface; not null. */
lh_u32_t
lh_os_window_surface_get_width(const lh_os_window_surface_t *self);
/** @brief Store the surface width. @param self Surface; not null. @param width New width. */
lh_void
lh_os_window_surface_set_width(lh_os_window_surface_t *self, lh_u32_t width);
/** @brief The surface height in pixels. @param self Surface; not null. */
lh_u32_t
lh_os_window_surface_get_height(const lh_os_window_surface_t *self);
/** @brief Store the surface height. @param self Surface; not null. @param height New height. */
lh_void
lh_os_window_surface_set_height(lh_os_window_surface_t *self, lh_u32_t height);
/** @brief The bytes between surface rows. @param self Surface; not null. */
lh_usize_t
lh_os_window_surface_get_stride(const lh_os_window_surface_t *self);
/** @brief Store the bytes between surface rows. @param self Surface; not null. @param stride New
 * stride. */
lh_void
lh_os_window_surface_set_stride(lh_os_window_surface_t *self, lh_usize_t stride);

/**
 * @brief Describe a non-owning packed pixel surface.
 * @param self Surface to initialize; not null.
 * @param pixels First byte of the top row; not owned.
 * @param width Width in pixels.
 * @param height Height in pixels.
 * @param stride Bytes between rows.
 */
lh_void
lh_os_window_surface_init(lh_os_window_surface_t *self, const lh_byte_t *pixels, lh_u32_t width,
                          lh_u32_t height, lh_usize_t stride);

/**
 * @brief Whether @p self describes pixels that can be read: there are some, and a row is
 *        not shorter than its pixels.
 * @param self The surface, or null, which is not valid.
 */
lh_bool_t
lh_os_window_surface_is_valid(const lh_os_window_surface_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_WINDOW_SURFACE_H */
