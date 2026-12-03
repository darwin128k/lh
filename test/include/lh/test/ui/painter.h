/** @file painter.h @brief No-op UI painter callbacks for tests. */
#ifndef LH_TEST_UI_PAINTER_H
#define LH_TEST_UI_PAINTER_H

#include <lh/ui/painter.h>

static inline void
lh_test_ui_painter_ignore_clip(void *, const lh_math_rect_t *)
{
}

static inline void
lh_test_ui_painter_ignore_fill(void *, const lh_math_rect_t *, lh_u32_t)
{
}

static inline void
lh_test_ui_painter_ignore_text(void *, const lh_math_rect_t *, const char *, lh_u16_t, lh_u16_t,
                               lh_u32_t, lh_u8_t)
{
}

static inline void
lh_test_ui_painter_ignore_image(void *, const lh_math_rect_t *, lh_u16_t)
{
}

static inline lh_bool_t
lh_test_ui_painter_ignore_measure(void *, const char *, lh_u16_t, lh_u16_t, lh_u16_t *, lh_u16_t *)
{
    return lh_bool_false;
}

static inline lh_ui_painter_ops_t
lh_test_ui_painter_get_noop_ops(void)
{
    lh_ui_painter_ops_t ops = {lh_test_ui_painter_ignore_clip,  lh_test_ui_painter_ignore_fill,
                               lh_test_ui_painter_ignore_text,  lh_test_ui_painter_ignore_measure,
                               lh_test_ui_painter_ignore_image, nullptr};
    return ops;
}

#endif
