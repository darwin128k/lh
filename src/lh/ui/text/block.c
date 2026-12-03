/** @file block.c @brief Word-wrapped text widget. */

#include <lh/ui/text/block.h>

#include <lh/core/util/addr.h>
#include <lh/core/math.h>
#include <lh/core/util/interval.h>

lh_bool_t
lh_ui_text_block_next_line(const char *text, lh_u16_t length, lh_u32_t *offset,
                           lh_ui_painter_t *painter, lh_u16_t font, lh_u16_t maximum_width,
                           lh_u16_t *line_start, lh_u16_t *line_length)
{
    lh_u16_t start, paragraph_end, word_start, word_end, line_end;
    lh_u16_t measured_width, measured_height;

    if (text == lh_null || *offset > length)
    {
        return lh_bool_false;
    }
    if (*offset == length)
    {
        if (length == 0 || text[length - 1] != '\n')
        {
            return lh_bool_false;
        }
        *line_start = length;
        *line_length = 0;
        ++*offset;
        return lh_bool_true;
    }
    start = (lh_u16_t)*offset;
    while (start < length && (text[start] == ' ' || text[start] == '\t'))
    {
        ++start;
    }
    paragraph_end = start;
    while (paragraph_end < length && text[paragraph_end] != '\n')
    {
        ++paragraph_end;
    }
    if (start == paragraph_end)
    {
        *line_start = start;
        *line_length = 0;
        *offset = paragraph_end < length ? (lh_u32_t)paragraph_end + 1u : (lh_u32_t)length + 1u;
        return lh_bool_true;
    }

    line_end = start;
    word_start = start;
    while (word_start < paragraph_end)
    {
        word_end = word_start;
        while (word_end < paragraph_end && text[word_end] != ' ' && text[word_end] != '\t')
        {
            ++word_end;
        }
        if (!lh_ui_painter_try_measure_text(painter, text + start, (lh_u16_t)(word_end - start),
                                            font, &measured_width, &measured_height))
        {
            return lh_bool_false;
        }
        if (measured_width > maximum_width && line_end > start)
        {
            *line_start = start;
            *line_length = (lh_u16_t)(line_end - start);
            *offset = word_start;
            return lh_bool_true;
        }
        line_end = word_end;
        word_start = word_end;
        while (word_start < paragraph_end && (text[word_start] == ' ' || text[word_start] == '\t'))
        {
            ++word_start;
        }
    }
    *line_start = start;
    *line_length = (lh_u16_t)(line_end - start);
    *offset = paragraph_end < length ? (lh_u32_t)paragraph_end + 1u : (lh_u32_t)length + 1u;
    return lh_bool_true;
}

static const lh_ui_object_class_t lh_ui_text_block_class = {lh_ui_text_block_paint,
                                                            lh_null,
                                                            lh_null,
                                                            lh_null,
                                                            lh_null,
                                                            lh_null,
                                                            lh_null,
                                                            lh_null,
                                                            lh_null,
                                                            lh_null};

lh_ui_object_t *
lh_ui_text_block_get_object_mut(lh_ui_text_block_t *self)
{
    return &self->object;
}

const char *
lh_ui_text_block_get_text(const lh_ui_text_block_t *self)
{
    return self->text;
}

lh_u16_t
lh_ui_text_block_get_length(const lh_ui_text_block_t *self)
{
    return self->length;
}

const lh_ui_object_t *
lh_ui_text_block_get_object(const lh_ui_text_block_t *self)
{
    return lh_addr_of(self->object);
}

void
lh_ui_text_block_set_length(lh_ui_text_block_t *self, lh_u16_t length)
{
    self->length = length;
}

void
lh_ui_text_block_set_text(lh_ui_text_block_t *self, const char *text)
{
    self->text = text;
}

lh_bool_t
lh_ui_text_block_measure_lines(const lh_ui_text_block_t *self, lh_ui_painter_t *painter,
                               lh_u16_t font, lh_u16_t maximum_width, lh_u16_t *line_count,
                               lh_u16_t *line_height)
{
    lh_u32_t offset = 0;
    lh_u16_t start, length, width;

    *line_count = 0;
    if (!lh_ui_painter_try_measure_text(painter, lh_ui_text_block_get_text(self), 0, font, &width,
                                        line_height))
    {
        return lh_bool_false;
    }
    if (lh_ui_text_block_get_length(self) == 0)
    {
        return lh_bool_true;
    }
    while (lh_ui_text_block_next_line(lh_ui_text_block_get_text(self),
                                      lh_ui_text_block_get_length(self), &offset, painter, font,
                                      maximum_width, &start, &length))
    {
        if (*line_count == LH_U16_T_MAX)
        {
            return lh_bool_false;
        }
        ++*line_count;
    }
    return (lh_bool_t)(offset > lh_ui_text_block_get_length(self) &&
                       (lh_u32_t)*line_count * *line_height <= LH_U16_T_MAX);
}

const lh_ui_object_t *
lh_ui_text_block_get_object_const(const lh_ui_text_block_t *self)
{
    return lh_ui_text_block_get_object(self);
}

void
lh_ui_text_block_paint_lines(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                             const lh_math_rect_t *bounds, lh_ui_style_state_t state, lh_u16_t font)
{
    const lh_ui_text_block_t *self = (const lh_ui_text_block_t *)object;
    const lh_ui_style_t *style = lh_ui_object_get_style(object);
    lh_math_rect_t content, line_bounds;
    lh_u8_t top, right, bottom, left;
    lh_u16_t line_height, line_start, line_length, unused_width;
    lh_u32_t offset;
    lh_s32_t y;
    lh_s32_t x = (lh_s32_t)lh_math_rect_get_x(bounds);
    lh_s32_t content_y;
    lh_u32_t foreground, background;

    if (style == lh_null)
    {
        return;
    }
    lh_ui_style_get_colors(style, state, &foreground, &background);
    lh_ui_style_get_padding(style, &top, &right, &bottom, &left);
    if (background != 0)
    {
        lh_ui_painter_fill_rect(painter, bounds, background);
    }
    x += left;
    content_y = (lh_s32_t)lh_math_rect_get_y(bounds) + top;
    x = lh_math_clamp(x, LH_S16_T_MIN, LH_S16_T_MAX);
    content_y = lh_math_clamp(content_y, LH_S16_T_MIN, LH_S16_T_MAX);
    lh_math_rect_init(&content, (lh_s16_t)x, (lh_s16_t)content_y,
                   lh_math_rect_get_width(bounds) > (lh_u16_t)(left + right)
                       ? (lh_u16_t)(lh_math_rect_get_width(bounds) - left - right)
                       : 0,
                   lh_math_rect_get_height(bounds) > (lh_u16_t)(top + bottom)
                       ? (lh_u16_t)(lh_math_rect_get_height(bounds) - top - bottom)
                       : 0);
    if (!lh_ui_painter_try_measure_text(painter, lh_ui_text_block_get_text(self), 0, font,
                                        &unused_width, &line_height))
    {
        lh_ui_painter_draw_text(painter, &content, lh_ui_text_block_get_text(self),
                                lh_ui_text_block_get_length(self), font, foreground,
                                lh_ui_style_resolve_align(style));
        return;
    }
    y = lh_math_rect_get_y(&content);
    offset = 0;
    while (lh_ui_text_block_next_line(lh_ui_text_block_get_text(self),
                                      lh_ui_text_block_get_length(self), &offset, painter, font,
                                      lh_math_rect_get_width(&content), &line_start, &line_length))
    {
        if (lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX, y))
        {
            lh_math_rect_init(&line_bounds, lh_math_rect_get_x(&content), (lh_s16_t)y,
                           lh_math_rect_get_width(&content), line_height);
            lh_ui_painter_draw_text(painter, &line_bounds,
                                    lh_ui_text_block_get_text(self) + line_start, line_length, font,
                                    foreground, lh_ui_style_resolve_align(style));
        }
        if (y <= LH_S16_T_MAX - line_height)
        {
            y += line_height;
        }
        else
        {
            /* past the last row a 16-bit rectangle can start on: nothing more is drawn */
            y = lh_cast_static(lh_s32_t, LH_S16_T_MAX) + 1;
        }
    }
}

void
lh_ui_text_block_init(lh_ui_text_block_t *self, const lh_math_rect_t *bounds, const char *utf8,
                      lh_u16_t length, const lh_ui_style_t *style)
{
    lh_ui_object_init(lh_ui_text_block_get_object_mut(self), bounds);
    lh_ui_object_set_class(lh_ui_text_block_get_object_mut(self), &lh_ui_text_block_class);
    lh_ui_object_change_style(lh_ui_text_block_get_object_mut(self), style);
    lh_ui_text_block_set_text(self, utf8);
    lh_ui_text_block_set_length(self, length);
}

void
lh_ui_text_block_change_text(lh_ui_text_block_t *self, const char *utf8, lh_u16_t length)
{
    if (lh_ui_text_block_get_text(self) == utf8 && lh_ui_text_block_get_length(self) == length)
    {
        return;
    }
    lh_ui_text_block_set_text(self, utf8);
    lh_ui_text_block_set_length(self, length);
    lh_ui_object_invalidate(lh_ui_text_block_get_object_mut(self));
}

lh_bool_t
lh_ui_text_block_measure(lh_ui_text_block_t *self, lh_ui_painter_t *painter)
{
    const lh_ui_style_t *style = lh_ui_object_get_style(lh_ui_text_block_get_object_mut(self));
    const lh_math_rect_t *bounds = lh_ui_object_get_bounds(lh_ui_text_block_get_object_mut(self));
    lh_u8_t top, right, bottom, left;
    lh_u16_t line_count, line_height, content_width, ascent, descent, line_gap;
    lh_u32_t height, baseline;

    if (style == lh_null)
    {
        return lh_bool_false;
    }
    lh_ui_style_get_padding(style, &top, &right, &bottom, &left);
    content_width = lh_math_rect_get_width(bounds) > (lh_u16_t)(left + right)
                        ? (lh_u16_t)(lh_math_rect_get_width(bounds) - left - right)
                        : 0;
    if (!lh_ui_text_block_measure_lines(self, painter, lh_ui_style_resolve_font(style),
                                        content_width, &line_count, &line_height))
    {
        return lh_bool_false;
    }
    height = (lh_u32_t)line_count * line_height + top + bottom;
    if (height > LH_U16_T_MAX)
    {
        return lh_bool_false;
    }
    lh_ui_object_set_preferred_size(lh_ui_text_block_get_object_mut(self),
                                    lh_math_rect_get_width(bounds), (lh_u16_t)height);
    if (lh_ui_painter_try_get_font_metrics(painter, lh_ui_style_resolve_font(style), &ascent,
                                           &descent, &line_gap))
    {
        (void)descent;
        (void)line_gap;
        baseline = (lh_u32_t)top + ascent;
        lh_ui_object_change_baseline(
            lh_ui_text_block_get_object_mut(self),
            baseline < LH_UI_OBJECT_NO_BASELINE ? (lh_u16_t)baseline : LH_UI_OBJECT_NO_BASELINE);
    }
    else
    {
        lh_ui_object_change_baseline(lh_ui_text_block_get_object_mut(self),
                                     LH_UI_OBJECT_NO_BASELINE);
    }
    return lh_bool_true;
}

void
lh_ui_text_block_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                       const lh_math_rect_t *bounds, lh_bool_t focused)
{
    const lh_ui_style_t *style = lh_ui_object_get_style(object);
    if (style == lh_null)
    {
        return;
    }
    lh_ui_text_block_paint_lines(object, painter, bounds,
                                 lh_ui_object_get_style_state(object, focused),
                                 lh_ui_style_resolve_font(style));
}
