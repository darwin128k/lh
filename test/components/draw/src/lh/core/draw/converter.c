/**
 * @file converter.c
 * @brief A colour converter between the machine and a backend.
 */

#include <lh/core/draw/converter.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/* Adds the context's number to the colour; drops colour 0. */
lh_bool_t
add(lh_ptr context, lh_u32_t color, lh_u32_t *out)
{
    if (color == 0U)
    {
        return lh_bool_false;
    }
    *out = color + *(lh_u32_t *)context;
    return lh_bool_true;
}

lh_void
converter_fill(lh_ptr unused, const lh_math_rect_t *unused_2, lh_u32_t unused_3)
{
    (lh_void) unused;
    (lh_void) unused_2;
    (lh_void) unused_3;
}

lh_void
draw_converter_holds_its_call_and_the_next_backend(lh_test_t *test)
{
    lh_draw_backend_t next;
    lh_draw_backend_init(&next);
    lh_draw_backend_set_fill_rect(&next, &converter_fill);
    lh_u32_t step = 10U;
    int next_context = 0;
    lh_draw_converter_t converter;
    lh_draw_converter_init(&converter, &add, &step, &next, &next_context);

    lh_test_check_eq(test, lh_draw_converter_get_convert(&converter), &add);
    lh_test_check_eq(test, lh_draw_converter_get_context(&converter), &step);
    lh_test_check_eq(test, lh_draw_converter_get_next(&converter), &next);
    lh_test_check_eq(test, lh_draw_converter_get_next_context(&converter), &next_context);
}

lh_void
draw_converter_converts_through_its_call(lh_test_t *test)
{
    lh_draw_backend_t next;
    lh_draw_backend_init(&next);
    lh_draw_backend_set_fill_rect(&next, &converter_fill);
    lh_u32_t step = 10U;
    lh_draw_converter_t converter;
    lh_draw_converter_init(&converter, &add, &step, &next, lh_null);
    lh_u32_t out = 0U;

    lh_test_check(test, lh_draw_converter_try_convert(&converter, 5U, &out));
    lh_test_check_eq(test, out, 15u);
    lh_test_check(test, !lh_draw_converter_try_convert(&converter, 0U, &out));
    lh_test_check_eq(test, out, 15u);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_converter, holds_its_call_and_the_next_backend),
    lh_test_entry_of(draw_converter, converts_through_its_call),
};

const lh_test_list_t lh_core_draw_converter_tests = lh_test_list_initializer(entries);
