/**
 * @file layer.h
 * @brief Backend-private: the pixels of a translucent window, as Windows keeps them.
 *
 * A `WS_EX_LAYERED` window is not painted: it is given a whole bitmap with alpha, and
 * the system mixes it with the desktop and lets presses through where it is transparent.
 * The bitmap is kept between presents, so that a present of a damaged part needs only
 * that part copied.
 */

#ifndef LH_SRC_OS_SYSTEM_WIN_WINDOW_LAYER_H
#define LH_SRC_OS_SYSTEM_WIN_WINDOW_LAYER_H

#include <lh/os/system/win/gdi32.h>
#include <lh/os/system/win/window/layer/fields.h>
#include <lh/os/window/surface.h>

/** @brief The bitmap of one translucent window; all zero before the first present. */
struct lh_os_system_win_layer
{
    /** Members: ::lh_os_system_win_layer_fields. */
    lh_os_system_win_layer_fields;
};
/** @copybrief lh_os_system_win_layer */
typedef struct lh_os_system_win_layer lh_os_system_win_layer_t;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Have @p self hold @p width x @p height pixels.
 *
 * Nothing happens when it does already; otherwise the new ones are all transparent.
 *
 * @param self The layer; not null.
 * @return False, and @p self empty, when the system has no bitmap to give.
 */
lh_bool_t
lh_os_system_win_layer_try_resize(lh_os_system_win_layer_t *self, int width, int height);

/**
 * @brief Copy the pixels of @p surface from (@p x0, @p y0) up to (@p x1, @p y1),
 *        multiplied by their alpha.
 *
 * @param self    The layer; the rectangle is inside it.
 * @param surface The surface; the rectangle is inside it too.
 */
lh_void
lh_os_system_win_layer_copy(lh_os_system_win_layer_t *self, const lh_os_window_surface_t *surface,
                            int x0, int y0, int x1, int y1);

/**
 * @brief Show @p self as the window @p hwnd.
 *
 * @return True when the system took it.
 */
lh_bool_t
lh_os_system_win_layer_show(const lh_os_system_win_layer_t *self, lh_os_system_win_hwnd_t hwnd);

/** @brief Give the bitmap back; @p self is empty again. @param self The layer; not null. */
lh_void
lh_os_system_win_layer_deinit(lh_os_system_win_layer_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_SRC_OS_SYSTEM_WIN_WINDOW_LAYER_H */
