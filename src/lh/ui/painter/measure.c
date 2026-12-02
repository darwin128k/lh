/** @file measure.c @brief Optional UTF-8 measurement from painter glyph metrics. */

#include <lh/ui/painter.h>

#include <lh/core/str/utf8.h>

lh_bool_t
lh_ui_painter_try_measure_text_from_glyphs(lh_ui_painter_t *self, const char *utf8, lh_u16_t length,
                                           lh_u16_t font, lh_u16_t *width, lh_u16_t *height)
{
    const lh_ui_painter_ops_t *ops = lh_ui_painter_get_ops(self);
    lh_ui_painter_font_metrics_cb get_font_metrics = lh_ui_painter_ops_get_font_metrics(ops);
    lh_ui_painter_glyph_metrics_cb get_glyph_metrics = lh_ui_painter_ops_get_glyph_metrics(ops);
    void *context = lh_ui_painter_get_context(self);
    lh_u16_t ascent, descent, line_gap;
    lh_u32_t line_height, current_width = 0, maximum_width = 0, lines = 1;
    lh_u16_t offset = 0;
    lh_u16_t measured_width, measured_height;

    if (width == lh_null || height == lh_null || (utf8 == lh_null && length != 0) ||
        get_font_metrics == lh_null || get_glyph_metrics == lh_null ||
        !get_font_metrics(context, font, &ascent, &descent, &line_gap))
    {
        return lh_bool_false;
    }
    line_height = (lh_u32_t)ascent + descent + line_gap;
    while (offset < length)
    {
        lh_u32_t codepoint;
        lh_u32_t sequence_length;
        if (!lh_str_utf8_try_decode(utf8, length, offset, &codepoint, &sequence_length))
        {
            return lh_bool_false;
        }
        offset = (lh_u16_t)(offset + sequence_length);
        if (codepoint == '\n')
        {
            if (current_width > maximum_width)
            {
                maximum_width = current_width;
            }
            current_width = 0;
            ++lines;
        }
        else if (codepoint != '\r')
        {
            lh_u16_t advance, glyph_width, glyph_height;
            lh_s16_t bearing_x, bearing_y;
            if (!get_glyph_metrics(context, font, codepoint, &advance, &bearing_x, &bearing_y,
                                   &glyph_width, &glyph_height) ||
                current_width > lh_cast_static(lh_u32_t, LH_U16_T_MAX) - advance)
            {
                return lh_bool_false;
            }
            (void)bearing_x;
            (void)bearing_y;
            (void)glyph_width;
            (void)glyph_height;
            current_width += advance;
        }
    }
    if (current_width > maximum_width)
    {
        maximum_width = current_width;
    }
    if (maximum_width > LH_U16_T_MAX || (line_height != 0 && lines > LH_U16_T_MAX / line_height))
    {
        return lh_bool_false;
    }
    measured_width = (lh_u16_t)maximum_width;
    measured_height = (lh_u16_t)(line_height * lines);
    *width = measured_width;
    *height = measured_height;
    return lh_bool_true;
}
