/**
 * @file backend.c
 * @brief The contract under the machine.
 */

#include <lh/core/draw/backend.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
backend_fill(lh_ptr unused, const lh_math_rect_t *unused_2, lh_u32_t unused_3)
{
    (lh_void) unused;
    (lh_void) unused_2;
    (lh_void) unused_3;
}

lh_void
begin(lh_ptr unused, const lh_math_rect_t *unused_2)
{
    (lh_void) unused;
    (lh_void) unused_2;
}

lh_void
end(lh_ptr unused)
{
    (lh_void) unused;
}

lh_void
draw_backend_starts_empty_and_needs_only_fill_rect(lh_test_t *test)
{
    lh_draw_backend_t backend;
    lh_draw_backend_init(&backend);

    lh_test_check_eq(test, lh_draw_backend_get_begin(&backend), lh_null);
    lh_test_check_eq(test, lh_draw_backend_get_fill_rect(&backend), lh_null);
    lh_test_check_eq(test, lh_draw_backend_get_end(&backend), lh_null);
    lh_test_check(test, !lh_draw_backend_is_complete(&backend));

    lh_draw_backend_set_begin(&backend, &begin);
    lh_draw_backend_set_end(&backend, &end);
    lh_test_check(test, !lh_draw_backend_is_complete(&backend));
    lh_draw_backend_set_fill_rect(&backend, &backend_fill);
    lh_test_check(test, lh_draw_backend_is_complete(&backend));
    lh_test_check_eq(test, lh_draw_backend_get_begin(&backend), &begin);
    lh_test_check_eq(test, lh_draw_backend_get_end(&backend), &end);
}

/* What the calling bricks passed on, to check they reach the slots. */
struct seen
{
    int begins;
    int fills;
    int ends;
    lh_u32_t color;
};

typedef struct seen seen_t;

lh_void
seen_init(seen_t *self)
{
    const seen_t zero = {0};

    *self = zero;
}

lh_void
count_begin(lh_ptr context, const lh_math_rect_t *unused)
{
    (lh_void) unused;
    ++((seen_t *)context)->begins;
}

lh_void
count_fill(lh_ptr context, const lh_math_rect_t *unused, lh_u32_t color)
{
    (lh_void) unused;
    ++((seen_t *)context)->fills;
    ((seen_t *)context)->color = color;
}

lh_void
count_end(lh_ptr context)
{
    ++((seen_t *)context)->ends;
}

lh_void
draw_backend_calls_its_slots_and_skips_the_empty_optional_ones(lh_test_t *test)
{
    lh_draw_backend_t backend;
    lh_draw_backend_init(&backend);
    lh_draw_backend_set_fill_rect(&backend, &count_fill);
    lh_math_rect_t rect;
    lh_math_rect_init(&rect, 0, 0, 1, 1);
    seen_t s;

    seen_init(&s);

    lh_draw_backend_begin(&backend, &s, &rect);
    lh_draw_backend_fill_rect(&backend, &s, &rect, 7U);
    lh_draw_backend_end(&backend, &s);
    lh_test_check_eq(test, s.begins, 0);
    lh_test_check_eq(test, s.fills, 1);
    lh_test_check_eq(test, s.color, 7u);
    lh_test_check_eq(test, s.ends, 0);

    lh_draw_backend_set_begin(&backend, &count_begin);
    lh_draw_backend_set_end(&backend, &count_end);
    lh_draw_backend_begin(&backend, &s, &rect);
    lh_draw_backend_end(&backend, &s);
    lh_test_check_eq(test, s.begins, 1);
    lh_test_check_eq(test, s.ends, 1);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_backend, starts_empty_and_needs_only_fill_rect),
    lh_test_entry_of(draw_backend, calls_its_slots_and_skips_the_empty_optional_ones),
};

const lh_test_list_t lh_core_draw_backend_tests = lh_test_list_initializer(entries);
