/**
 * @file box.h
 * @brief The box of an object: its shadow, background and border, painted from
 *        its style, and the rectangle left inside for its content.
 *
 * Every object of `lh/ui` is a box first, as in CSS: the shadow under it, the
 * background filling it, the border along its edges, then the padding, and only
 * inside both what the object itself shows -- a button's text, a check box's mark, a slider's
 * track. The box is the same for every object, so it is painted here, from the
 * style, once, and an object's paint callback draws only its content into the
 * rectangle ::lh_ui_box_try_paint_object hands back.
 *
 * The bricks stand alone too: ::lh_ui_box_paint_border lays a border of any width,
 * ::lh_ui_box_get_inner and ::lh_ui_box_get_content take a rectangle in by a border
 * or by a style's padding, ::lh_ui_box_paint paints a box from a style without an
 * object. Nothing here keeps state; the painter, the style and the rectangles stay
 * the caller's.
 */

#ifndef LH_UI_BOX_H
#define LH_UI_BOX_H

#include <lh/ui/object.h>
#include <lh/ui/painter.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The rectangle inside a border of @p width pixels along every edge of
 *        @p bounds.
 *
 * A border wider than half the box leaves nothing inside: the width and the height
 * of @p inner stop at 0, and its corner is where the border's would meet.
 *
 * @param bounds The box; not checked.
 * @param width  The border's width in pixels.
 * @param inner  Receives the rectangle inside; not checked.
 */
void
lh_ui_box_get_inner(const lh_math_rect_t *bounds, lh_u8_t width, lh_math_rect_t *inner);

/**
 * @brief The width of the border @p style draws: its width when its colour has
 *        alpha, 0 when it has none (no border is drawn, and it takes no room).
 *
 * @param style The style, read through its parents; not checked.
 * @return The border's width in pixels, or 0.
 */
lh_u8_t
lh_ui_box_get_border_width(const lh_ui_style_t *style);

/**
 * @brief How far the content sits in from each side of a box of @p style: the
 *        border (::lh_ui_box_get_border_width) plus the padding, as in CSS.
 *
 * What ::lh_ui_box_get_content takes off a box, and what a widget adds to its
 * content's size to measure the box it needs.
 *
 * @param style  The style, read through its parents; not checked.
 * @param top    Receives the top inset; not checked.
 * @param right  Receives the right inset; not checked.
 * @param bottom Receives the bottom inset; not checked.
 * @param left   Receives the left inset; not checked.
 */
void
lh_ui_box_get_insets(const lh_ui_style_t *style, lh_u16_t *top, lh_u16_t *right, lh_u16_t *bottom,
                     lh_u16_t *left);

/**
 * @brief Lay a border of @p width pixels in @p rgba along the four edges of
 *        @p bounds, as four rectangles that do not overlap.
 *
 * The top and bottom edges span the whole width, the left and right ones the rows
 * between them, so a translucent colour is laid once on every pixel. A border wider
 * than half the box fills it. Nothing is drawn for a width of 0.
 *
 * @param painter The painter; not checked.
 * @param bounds  The box; not checked.
 * @param width   The border's width in pixels.
 * @param rgba    Its colour, `0xRRGGBBAA`.
 */
void
lh_ui_box_paint_border(lh_ui_painter_t *painter, const lh_math_rect_t *bounds, lh_u8_t width,
                       lh_u32_t rgba);

/**
 * @brief The rectangle left for the content of @p bounds once the border and the
 *        padding of @p style (::lh_ui_box_get_insets) are taken off its four sides.
 *
 * Insets wider than the box leave an empty rectangle (width or height 0).
 *
 * @param bounds  The box; not checked.
 * @param style   Its style, whose border and padding are read through its
 *                parents; not checked.
 * @param content Receives the content's rectangle; may be @p bounds; not checked.
 */
void
lh_ui_box_get_content(const lh_math_rect_t *bounds, const lh_ui_style_t *style,
                      lh_math_rect_t *content);

/**
 * @brief Paint the box @p bounds from @p style in @p state: the shadow (when
 *        @p shadow), the background, then the border.
 *
 * The background is the style's colour for @p state; 0 paints none. Under a
 * visible border (::lh_ui_box_get_border_width) it fills only the rectangle
 * inside the border (::lh_ui_box_get_inner), so a translucent border is not laid
 * over the background. The shadow is the style's, through
 * ::lh_ui_painter_draw_shadow.
 *
 * @param painter The painter; not checked.
 * @param bounds  The box; not checked.
 * @param style   The style, read through its parents; not checked.
 * @param state   Which of the style's colours.
 * @param shadow  Whether to paint the style's shadow.
 */
void
lh_ui_box_paint(lh_ui_painter_t *painter, const lh_math_rect_t *bounds, const lh_ui_style_t *style,
                lh_ui_style_state_t state, lh_bool_t shadow);

/**
 * @brief How far the content of @p object sits in from each side of its box: the
 *        insets of its style (::lh_ui_box_get_insets), or 0 on every side for an
 *        object with no style.
 *
 * What a container takes off its bounds before it places its children.
 *
 * @param object The object; not checked.
 * @param top    Receives the top inset; not checked.
 * @param right  Receives the right inset; not checked.
 * @param bottom Receives the bottom inset; not checked.
 * @param left   Receives the left inset; not checked.
 */
void
lh_ui_box_get_object_insets(const lh_ui_object_t *object, lh_u16_t *top, lh_u16_t *right,
                            lh_u16_t *bottom, lh_u16_t *left);

/**
 * @brief Paint the box of @p object at @p bounds and give the rectangle for its
 *        content: what an object's paint callback calls first.
 *
 * The style, the state (::lh_ui_object_get_style_state) and whether the shadow is
 * painted (::lh_ui_object_is_style_shadow_enabled) are the object's own;
 * ::lh_ui_box_paint paints, ::lh_ui_box_get_content measures.
 *
 * @param painter The painter; not checked.
 * @param object  The object; not checked.
 * @param bounds  Where it is painted; not checked.
 * @param focused Whether it has the focus.
 * @param content Receives the content's rectangle; untouched on failure.
 * @return ::lh_bool_false, nothing painted, for an object with no style;
 *         ::lh_bool_true otherwise.
 */
lh_bool_t
lh_ui_box_try_paint_object(lh_ui_painter_t *painter, const lh_ui_object_t *object,
                           const lh_math_rect_t *bounds, lh_bool_t focused,
                           lh_math_rect_t *content);

/**
 * @brief The content of @p object's box at @p bounds: @p bounds less the border
 *        and the padding of its style (::lh_ui_box_get_content), or @p bounds
 *        itself for an object with no style.
 *
 * Where an object lays what it draws inside its box, and where its pointer
 * handler measures, so both see the same rectangle.
 *
 * @param object  The object; not checked.
 * @param bounds  Where the object is; not checked.
 * @param content Receives the rectangle; may be @p bounds; not checked.
 */
void
lh_ui_box_get_object_content(const lh_ui_object_t *object, const lh_math_rect_t *bounds,
                             lh_math_rect_t *content);

/**
 * @brief The content of @p object's box in its own coordinates: its bounds from a
 *        corner at 0, 0, less the border and padding of its style
 *        (::lh_ui_box_get_content); the whole of them for an object with no style.
 *
 * Where a container lays its children.
 *
 * @param object  The object; not checked.
 * @param content Receives the rectangle; not checked.
 */
void
lh_ui_box_get_local_content(const lh_ui_object_t *object, lh_math_rect_t *content);

/**
 * @brief Paint the box of @p object and nothing else: the paint slot of an object
 *        whose look is its box alone -- a layout, a container.
 *
 * ::lh_ui_box_try_paint_object, the content's rectangle left unused; an object with
 * no style paints nothing.
 *
 * @param object  The object; not checked.
 * @param painter The painter; not checked.
 * @param bounds  Where it is painted; not checked.
 * @param focused Whether it has the focus.
 */
void
lh_ui_box_paint_object(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                       const lh_math_rect_t *bounds, lh_bool_t focused);

/**
 * @brief Centre every child of @p object in its content
 *        (::lh_ui_box_get_local_content), each keeping its own size; a child larger
 *        than the content along an axis starts at the content's edge on it.
 *        Collapsed children are left as they are.
 *
 * The layout slot of an overlay that shows its content in the middle -- a dialog.
 *
 * @param object The object; not checked.
 */
void
lh_ui_box_arrange_center(lh_ui_object_t *object);

/**
 * @brief Lay every child of @p object over the whole of its content
 *        (::lh_ui_box_get_local_content). Collapsed children are left as they are.
 *
 * The layout slot of a wrapper whose child (or children, stacked) fill it -- a drag
 * handle around a title row.
 *
 * @param object The object; not checked.
 */
void
lh_ui_box_arrange_fill(lh_ui_object_t *object);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_BOX_H */
