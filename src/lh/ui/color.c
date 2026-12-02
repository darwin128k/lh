/** @file color.c @brief Integer interpolation of packed RGBA colours. */

#include <lh/ui/color.h>

lh_u32_t
lh_ui_color_mix(lh_u32_t first, lh_u32_t last, lh_u8_t amount)
{
    lh_u32_t result = 0;
    lh_u8_t inverse = (lh_u8_t)(255 - amount);

    for (lh_u8_t channel = 0; channel < 4; ++channel)
    {
        lh_u16_t weighted = (lh_u16_t)(first >> 24) * inverse +
                            (lh_u16_t)(last >> 24) * amount;
        result = (result << 8) | ((weighted + 127u) / 255u);
        first <<= 8;
        last <<= 8;
    }
    return result;
}

void
lh_ui_color_make_ramp(lh_u32_t *palette, lh_u8_t count, lh_u32_t first, lh_u32_t last)
{
    if (count == 0)
    {
        return;
    }

    palette[0] = first;
    lh_u8_t intervals = (lh_u8_t)(count - 1);
    for (lh_u8_t i = 1; i < count; ++i)
    {
        lh_u8_t amount = (lh_u8_t)(((lh_u16_t)i * 255u + intervals / 2u) / intervals);
        palette[i] = lh_ui_color_mix(first, last, amount);
    }
}
