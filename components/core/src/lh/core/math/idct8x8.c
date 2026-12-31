/**
 * @file idct8x8.c
 * @brief Implementation of `lh/core/math/idct8x8.h` (integer Loeffler 12-bit IDCT).
 */

#include <lh/core/math/idct8x8.h>


lh_byte_t
lh_math_idct8x8_clamp_u8(lh_s32_t value)
{
    return lh_cast_static(lh_byte_t, lh_math_clamp(value, 0, 255));
}

lh_void
lh_math_idct8x8(const lh_s32_t coef[64], lh_byte_t *out, lh_usize_t out_stride)
{
    lh_s32_t workspace[64];

    for (lh_usize_t i = 0U; i < 8U; ++i)
    {
        const lh_s32_t *s = coef + i;
        lh_s32_t *d = workspace + i;

        if (s[8] == 0 && s[16] == 0 && s[24] == 0 && s[32] == 0 && s[40] == 0 && s[48] == 0 &&
            s[56] == 0)
        {
            const lh_s32_t dc = s[0] << 2;
            d[0] = dc;
            d[8] = dc;
            d[16] = dc;
            d[24] = dc;
            d[32] = dc;
            d[40] = dc;
            d[48] = dc;
            d[56] = dc;
            continue;
        }

        lh_s32_t p2 = s[16];
        lh_s32_t p3 = s[48];
        lh_s32_t p1 = (p2 + p3) * 2217;
        lh_s32_t t2 = p1 + p3 * -7567;
        lh_s32_t t3 = p1 + p2 * 3135;
        p2 = s[0];
        p3 = s[32];
        lh_s32_t t0 = (p2 + p3) << 12;
        lh_s32_t t1 = (p2 - p3) << 12;
        lh_s32_t x0 = t0 + t3 + 512;
        lh_s32_t x3 = t0 - t3 + 512;
        lh_s32_t x1 = t1 + t2 + 512;
        lh_s32_t x2 = t1 - t2 + 512;

        t0 = s[56];
        t1 = s[40];
        t2 = s[24];
        t3 = s[8];
        p3 = t0 + t2;
        lh_s32_t p4 = t1 + t3;
        lh_s32_t p5 = (t0 + t3) * -1606;
        p1 = t0 * 1223 + (p3 * -3685) + p5;
        p2 = t1 * 8407 + (p4 * -10497) + ((t1 + t2) * -8034);
        p3 = t2 * 12583 + (p3 * -3685) + ((t1 + t2) * -8034);
        p4 = t3 * 6149 + (p4 * -10497) + p5;

        t3 = p1 + p4;
        t2 = p2 + p3;
        t1 = p2 - p3;
        t0 = p1 - p4;
        d[0] = (x0 + t3) >> 10;
        d[56] = (x0 - t3) >> 10;
        d[8] = (x1 + t2) >> 10;
        d[48] = (x1 - t2) >> 10;
        d[16] = (x2 + t1) >> 10;
        d[40] = (x2 - t1) >> 10;
        d[24] = (x3 + t0) >> 10;
        d[32] = (x3 - t0) >> 10;
    }

    for (lh_usize_t i = 0U; i < 8U; ++i)
    {
        const lh_s32_t *s = workspace + i * 8U;
        lh_byte_t *d = out + i * out_stride;

        lh_s32_t p2 = s[2];
        lh_s32_t p3 = s[6];
        lh_s32_t p1 = (p2 + p3) * 2217;
        lh_s32_t t2 = p1 + p3 * -7567;
        lh_s32_t t3 = p1 + p2 * 3135;
        p2 = s[0];
        p3 = s[4];
        lh_s32_t t0 = (p2 + p3) << 12;
        lh_s32_t t1 = (p2 - p3) << 12;
        lh_s32_t x0 = t0 + t3 + 65536 + (128 << 17);
        lh_s32_t x3 = t0 - t3 + 65536 + (128 << 17);
        lh_s32_t x1 = t1 + t2 + 65536 + (128 << 17);
        lh_s32_t x2 = t1 - t2 + 65536 + (128 << 17);

        t0 = s[7];
        t1 = s[5];
        t2 = s[3];
        t3 = s[1];
        p3 = t0 + t2;
        lh_s32_t p4 = t1 + t3;
        lh_s32_t p5 = (t0 + t3) * -1606;
        p1 = t0 * 1223 + (p3 * -3685) + p5;
        p2 = t1 * 8407 + (p4 * -10497) + ((t1 + t2) * -8034);
        p3 = t2 * 12583 + (p3 * -3685) + ((t1 + t2) * -8034);
        p4 = t3 * 6149 + (p4 * -10497) + p5;

        const lh_s32_t b0 = p1 + p4;
        const lh_s32_t b1 = p2 + p3;
        const lh_s32_t b2 = p2 - p3;
        const lh_s32_t b3 = p1 - p4;

        d[0] = lh_math_idct8x8_clamp_u8((x0 + b0) >> 17);
        d[7] = lh_math_idct8x8_clamp_u8((x0 - b0) >> 17);
        d[1] = lh_math_idct8x8_clamp_u8((x1 + b1) >> 17);
        d[6] = lh_math_idct8x8_clamp_u8((x1 - b1) >> 17);
        d[2] = lh_math_idct8x8_clamp_u8((x2 + b2) >> 17);
        d[5] = lh_math_idct8x8_clamp_u8((x2 - b2) >> 17);
        d[3] = lh_math_idct8x8_clamp_u8((x3 + b3) >> 17);
        d[4] = lh_math_idct8x8_clamp_u8((x3 - b3) >> 17);
    }
}
