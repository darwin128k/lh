/**
 * @file palette.c
 * @brief Colours a pixel names by index.
 */

#include <lh/core/draw/palette.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/* Black, white, red and red again. */
static const lh_u32_t colors[] = {0x000000FFU, 0xFFFFFFFFU, 0xFF0000FFU, 0xFF0000FFU};

lh_void
draw_palette_looks_at_the_callers_colours(lh_test_t *test)
{
    lh_draw_palette_t palette;
    lh_draw_palette_init(&palette, colors, 4U);

    lh_test_check_eq(test, lh_draw_palette_get_colors(&palette), colors);
    lh_test_check_eq(test, lh_draw_palette_get_count(&palette), 4u);
    lh_test_check_eq(test, lh_draw_palette_get_color(&palette, 1U), 0xFFFFFFFFu);

    lh_draw_palette_set_count(&palette, 2U);
    lh_test_check_eq(test, lh_draw_palette_get_count(&palette), 2u);
}

lh_void
draw_palette_finds_a_colour_it_holds_and_only_that(lh_test_t *test)
{
    lh_draw_palette_t palette;
    lh_draw_palette_init(&palette, colors, 4U);
    lh_usize_t index = 99U;

    lh_test_check(test, lh_draw_palette_try_find(&palette, 0xFF0000FFU, &index));
    lh_test_check_eq(test, index, 2u); /* the first of two */
    lh_test_check(test, lh_draw_palette_try_find(&palette, 0x00000000U, &index));
    lh_test_check_eq(test, index, 0u); /* alpha is not compared */
    index = 99U;
    lh_test_check(test, !lh_draw_palette_try_find(&palette, 0xFE0000FFU, &index));
    lh_test_check_eq(test, index, 99u);
}

lh_void
draw_palette_finds_the_exact_colour_or_the_nearest(lh_test_t *test)
{
    lh_draw_palette_t palette;
    lh_draw_palette_init(&palette, colors, 4U);

    lh_test_check_eq(test, lh_draw_palette_find_nearest(&palette, 0xFFFFFFFFU), 1u);
    lh_test_check_eq(test, lh_draw_palette_find_nearest(&palette, 0xE01010FFU),
                     2u); /* the first of a tie */
    lh_test_check_eq(test, lh_draw_palette_find_nearest(&palette, 0x202020FFU), 0u);
    lh_test_check_eq(test, lh_draw_palette_find_nearest(&palette, 0xD0D0D0FFU), 1u);
    lh_test_check_eq(test, lh_draw_palette_find_nearest(&palette, 0xFFFFFF00U),
                     1u); /* alpha is not compared */
}

lh_void
draw_palette_converts_a_colour_to_its_index_unless_it_is_mostly_clear(lh_test_t *test)
{
    lh_draw_palette_t palette;
    lh_draw_palette_init(&palette, colors, 4U);
    lh_u32_t index = 99U;

    lh_test_check(test, lh_draw_palette_try_convert(&palette, 0xF01010FFU, &index));
    lh_test_check_eq(test, index, 2u);
    lh_test_check(test, lh_draw_palette_try_convert(&palette, 0xFFFFFF80U, &index));
    lh_test_check_eq(test, index, 1u);

    index = 99U;
    lh_test_check(test, !lh_draw_palette_try_convert(&palette, 0xFFFFFF7FU, &index));
    lh_test_check_eq(test, index, 99u);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_palette, looks_at_the_callers_colours),
    lh_test_entry_of(draw_palette, finds_a_colour_it_holds_and_only_that),
    lh_test_entry_of(draw_palette, finds_the_exact_colour_or_the_nearest),
    lh_test_entry_of(draw_palette, converts_a_colour_to_its_index_unless_it_is_mostly_clear),
};

const lh_test_list_t lh_core_draw_palette_tests = lh_test_list_initializer(entries);
