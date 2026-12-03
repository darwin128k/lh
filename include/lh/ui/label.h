/**
 * @file label.h
 * @brief ::lh_ui_label_t — a text widget that paints through the scene painter.
 *
 * The label does not copy its UTF-8 text. The caller owns the string and keeps
 * it alive while the label can be painted.
 */

#ifndef LH_UI_LABEL_H
#define LH_UI_LABEL_H

#include <lh/ui/object.h>
#include <lh/ui/label/fields.h>
#include <lh/ui/painter.h>

typedef struct lh_ui_label
{
    lh_ui_label_fields(lh_ui_object_t, const char *, lh_u16_t);
} lh_ui_label_t;

LH_COMPILER_EXTERN_C_BEGIN

lh_ui_object_t *
lh_ui_label_get_object_mut(lh_ui_label_t *self);

const char *
lh_ui_label_get_text(const lh_ui_label_t *self);

lh_u16_t
lh_ui_label_get_length(const lh_ui_label_t *self);

/** @brief The object of the label. @param self Not ::lh_null. */
const lh_ui_object_t *
lh_ui_label_get_object(const lh_ui_label_t *self);

/** @brief Store @p length as the length of the label. @param self Not ::lh_null. */
void
lh_ui_label_set_length(lh_ui_label_t *self, lh_u16_t length);

/** @brief Store @p text as the text of the label. @param self Not ::lh_null. */
void
lh_ui_label_set_text(lh_ui_label_t *self, const char *text);

const lh_ui_object_t *
lh_ui_label_get_object_const(const lh_ui_label_t *self);

/**
 * @brief Measure this label with its style and update its preferred size.
 *
 * The painter must provide the matching font metrics. Call this after text or
 * style changes and before scene layout. Padding is included.
 * @return ::lh_bool_false when the painter cannot measure the font or size.
 */
lh_bool_t
lh_ui_label_measure(lh_ui_label_t *self, lh_ui_painter_t *painter);

/**
 * @brief Paint the label: its background and its text.
 *
 * The painter and the bounds are borrowed; the callback draws into the given
 * bounds and does not own anything.
 *
 * @param object  The label object; not ::lh_null.
 * @param painter The painter to draw with; not ::lh_null.
 * @param bounds  The bounds of the label in scene pixels; not ::lh_null.
 * @param focused Whether the label holds the focus.
 */
void
lh_ui_label_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                  const lh_math_rect_t *bounds, lh_bool_t focused);

/**
 * @brief Initialize a visible label; bounds are copied, text/style are borrowed.
 * @param self Not ::lh_null.
 * @param bounds Initial local bounds; not ::lh_null.
 * @param utf8 Caller-owned UTF-8 bytes; may be ::lh_null when @p length is 0.
 * @param length Bytes at @p utf8, not including a terminator.
 * @param style Caller-owned style; may be ::lh_null (label paints nothing).
 */
void
lh_ui_label_init(lh_ui_label_t *self, const lh_math_rect_t *bounds, const char *utf8, lh_u16_t length,
                 const lh_ui_style_t *style);

/**
 * @brief Replace the borrowed UTF-8 text and mark the label changed.
 *
 * The label compares only the pointer and the length with what it has: the same
 * buffer at the same length is taken as no change, and nothing is invalidated. A
 * caller that rewrites the text in place (a counter in a fixed buffer) marks the
 * label itself with ::lh_ui_object_invalidate.
 *
 * @param self   Not ::lh_null.
 * @param utf8   The text; borrowed, must outlive its use.
 * @param length Its bytes.
 */
void
lh_ui_label_change_text(lh_ui_label_t *self, const char *utf8, lh_u16_t length);

LH_COMPILER_EXTERN_C_END

#endif
