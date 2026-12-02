/** @file canvas.c @brief Caller-drawn retained UI object. */

#include <lh/ui/code.h>

#include <lh/ui/canvas.h>

#if defined(LH_UI_CODE_BANKED)
#    define LH_UI_CANVAS_BANKED LH_UI_CODE_BANK_0_NOINLINE
#    define LH_UI_CANVAS_DATA LH_UI_DATA_BANK_0
#else
#    define LH_UI_CANVAS_BANKED
#    define LH_UI_CANVAS_DATA
#endif

static const lh_ui_object_class_t lh_ui_canvas_class LH_UI_CANVAS_DATA = {lh_ui_canvas_paint,
                                                                          lh_null,
                                                                          lh_null,
                                                                          lh_null,
                                                                          lh_null,
                                                                          lh_null,
                                                                          lh_null,
                                                                          lh_null,
                                                                          lh_null,
                                                                          lh_null};

LH_UI_CANVAS_BANKED lh_ui_object_t *
lh_ui_canvas_get_object(lh_ui_canvas_t *self)
{
    return &self->object;
}

LH_UI_CANVAS_BANKED lh_ui_canvas_draw_cb
lh_ui_canvas_get_draw(const lh_ui_canvas_t *self)
{
    return self->draw;
}

LH_UI_CANVAS_BANKED void *
lh_ui_canvas_get_context(const lh_ui_canvas_t *self)
{
    return self->context;
}

LH_UI_CANVAS_BANKED void
lh_ui_canvas_set_draw_callback(lh_ui_canvas_t *self, lh_ui_canvas_draw_cb draw)
{
    self->draw = draw;
}

LH_UI_CANVAS_BANKED void
lh_ui_canvas_set_context(lh_ui_canvas_t *self, void *context)
{
    self->context = context;
}

LH_UI_CANVAS_BANKED void
lh_ui_canvas_init(lh_ui_canvas_t *self, const lh_ui_rect_t *bounds, lh_ui_canvas_draw_cb draw,
                  void *context)
{
    lh_ui_object_init(lh_ui_canvas_get_object(self), bounds);
    lh_ui_canvas_set_draw_callback(self, draw);
    lh_ui_canvas_set_context(self, context);
    lh_ui_object_set_class(lh_ui_canvas_get_object(self), &lh_ui_canvas_class);
}

LH_UI_CANVAS_BANKED void
lh_ui_canvas_set_draw(lh_ui_canvas_t *self, lh_ui_canvas_draw_cb draw, void *context)
{
    if (lh_ui_canvas_get_draw(self) == draw && lh_ui_canvas_get_context(self) == context)
    {
        return;
    }
    lh_ui_canvas_set_draw_callback(self, draw);
    lh_ui_canvas_set_context(self, context);
    lh_ui_object_invalidate(lh_ui_canvas_get_object(self));
}

LH_UI_CANVAS_BANKED void
lh_ui_canvas_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                   const lh_ui_rect_t *bounds, lh_bool_t focused)
{
    const lh_ui_canvas_t *self = (const lh_ui_canvas_t *)object;
    lh_ui_canvas_draw_cb draw = lh_ui_canvas_get_draw(self);
    if (draw != lh_null)
    {
        draw(lh_ui_canvas_get_context(self), painter, bounds, focused);
    }
}
