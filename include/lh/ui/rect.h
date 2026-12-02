/**
 * @file rect.h
 * @brief ::lh_ui_rect_t — a pixel-space rectangle shared by UI and renderers.
 */

#ifndef LH_UI_RECT_H
#define LH_UI_RECT_H

#include <lh/core/bool.h>
#include <lh/core/null.h>
#include <lh/ui/rect/fields.h>
#include <lh/core/compiler/extern/c.h>

/** @brief A rectangle with a signed origin and unsigned extent. */
typedef struct lh_ui_rect
{
    lh_ui_rect_fields(lh_s16_t, lh_s16_t, lh_u16_t, lh_u16_t);
} lh_ui_rect_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Rectangle origin x. @param self Not ::lh_null. */
lh_s16_t
lh_ui_rect_get_x(const lh_ui_rect_t *self);

/** @brief Rectangle origin y. @param self Not ::lh_null. */
lh_s16_t
lh_ui_rect_get_y(const lh_ui_rect_t *self);

/** @brief Rectangle width. @param self Not ::lh_null. */
lh_u16_t
lh_ui_rect_get_width(const lh_ui_rect_t *self);

/** @brief Rectangle height. @param self Not ::lh_null. */
lh_u16_t
lh_ui_rect_get_height(const lh_ui_rect_t *self);

/** @brief Store @p x as the x of the rect. @param self Not ::lh_null. */
void
lh_ui_rect_set_x(lh_ui_rect_t *self, lh_s16_t x);

/** @brief Store @p y as the y of the rect. @param self Not ::lh_null. */
void
lh_ui_rect_set_y(lh_ui_rect_t *self, lh_s16_t y);

/** @brief Store @p width as the width of the rect. @param self Not ::lh_null. */
void
lh_ui_rect_set_width(lh_ui_rect_t *self, lh_u16_t width);

/** @brief Store @p height as the height of the rect. @param self Not ::lh_null. */
void
lh_ui_rect_set_height(lh_ui_rect_t *self, lh_u16_t height);

/** @brief Set the rectangle fields. @param self Not ::lh_null. */
void
lh_ui_rect_set(lh_ui_rect_t *self, lh_s16_t x, lh_s16_t y, lh_u16_t width, lh_u16_t height);

/** @brief Whether the rectangle has no area. @param self Not ::lh_null. */
lh_bool_t
lh_ui_rect_is_empty(const lh_ui_rect_t *self);

/** @brief Set @p out to the smallest rectangle containing @p a and @p b. */
void
lh_ui_rect_union(lh_ui_rect_t *out, const lh_ui_rect_t *a, const lh_ui_rect_t *b);

/** @brief Set @p out to the intersection; return false for an empty intersection. */
lh_bool_t
lh_ui_rect_intersect(lh_ui_rect_t *out, const lh_ui_rect_t *a, const lh_ui_rect_t *b);

LH_COMPILER_EXTERN_C_END

#endif
