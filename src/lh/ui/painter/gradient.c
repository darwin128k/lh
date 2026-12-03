/** @file gradient.c @brief Paint vertical colour bands through rectangle fills. */

#include <lh/ui/painter.h>
#include <lh/core/numeric/fixed/limits.h>

void
lh_ui_painter_fill_gradient(lh_ui_painter_t *self, const lh_math_rect_t *bounds,
                            const lh_u32_t *palette, lh_u8_t color_count)
{
    lh_u16_t height = lh_math_rect_get_height(bounds);
    lh_u16_t width = lh_math_rect_get_width(bounds);
    lh_s16_t x = lh_math_rect_get_x(bounds);
    lh_s32_t y = lh_math_rect_get_y(bounds);
    lh_math_rect_t band;
    lh_u32_t pending_color = 0;
    lh_s32_t pending_y = 0;
    lh_u16_t pending_height = 0;
    lh_bool_t has_pending = lh_bool_false;

    if (color_count == 0 || height == 0 || width == 0)
    {
        return;
    }
    if (color_count == 1)
    {
        lh_ui_painter_fill_rect(self, bounds, palette[0]);
        return;
    }

    lh_u16_t base_height = height / color_count;
    lh_u8_t remainder = (lh_u8_t)(height % color_count);
    lh_u16_t error = 0;

    for (lh_u8_t i = 0; i < color_count && y <= LH_S16_T_MAX; ++i)
    {
        lh_u16_t band_height = base_height;
        error += remainder;
        if (error >= color_count)
        {
            error -= color_count;
            ++band_height;
        }
        if (band_height != 0)
        {
            if (has_pending && palette[i] == pending_color)
            {
                pending_height = (lh_u16_t)(pending_height + band_height);
            }
            else
            {
                if (has_pending)
                {
                    lh_math_rect_init(&band, x, (lh_s16_t)pending_y, width, pending_height);
                    lh_ui_painter_fill_rect(self, &band, pending_color);
                }
                pending_color = palette[i];
                pending_y = y;
                pending_height = band_height;
                has_pending = lh_bool_true;
            }
            y += band_height;
        }
    }
    if (has_pending)
    {
        lh_math_rect_init(&band, x, (lh_s16_t)pending_y, width, pending_height);
        lh_ui_painter_fill_rect(self, &band, pending_color);
    }
}
