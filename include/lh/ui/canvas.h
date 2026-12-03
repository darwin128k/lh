/**
 * @file canvas.h
 * @brief ::lh_ui_canvas_t — a caller-drawn object in a retained UI scene.
 *
 * The canvas owns no memory. Its draw callback receives the object's absolute
 * bounds and the shared painter. The scene installs the ancestor/viewport clip
 * on the painter before calling it; callbacks should draw through the painter
 * so backends can enforce that clip.
 */

#ifndef LH_UI_CANVAS_H
#define LH_UI_CANVAS_H

#include <lh/ui/canvas/draw/cb.h>
#include <lh/ui/canvas/fields.h>
#include <lh/ui/object.h>
#include <lh/ui/painter.h>

typedef struct lh_ui_canvas
{
    lh_ui_canvas_fields(lh_ui_object_t, lh_ui_canvas_draw_cb, void *);
} lh_ui_canvas_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Embedded object to attach to a parent or use as a scene root. */
lh_ui_object_t *
lh_ui_canvas_get_object_mut(lh_ui_canvas_t *self);

/** @brief Caller-owned drawing callback, or ::lh_null. */
lh_ui_canvas_draw_cb
lh_ui_canvas_get_draw(const lh_ui_canvas_t *self);

/** @brief Replace the borrowed callback without invalidating the canvas. */
void
lh_ui_canvas_set_draw_callback(lh_ui_canvas_t *self, lh_ui_canvas_draw_cb draw);

/** @brief Borrowed callback context. */
void *
lh_ui_canvas_get_context(const lh_ui_canvas_t *self);

/** @brief Replace the borrowed callback context without invalidating the canvas. */
void
lh_ui_canvas_set_context(lh_ui_canvas_t *self, void *context);

/** @brief Initialize an empty canvas with copied bounds and a borrowed callback/context. */
void
lh_ui_canvas_init(lh_ui_canvas_t *self, const lh_math_rect_t *bounds, lh_ui_canvas_draw_cb draw,
                  void *context);

/** @brief Replace the borrowed callback/context pair and invalidate the canvas. */
void
lh_ui_canvas_change_draw(lh_ui_canvas_t *self, lh_ui_canvas_draw_cb draw, void *context);

/** @brief Invoke the caller's draw callback through the scene painter. */
void
lh_ui_canvas_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                   const lh_math_rect_t *bounds, lh_bool_t focused);

LH_COMPILER_EXTERN_C_END

#endif
