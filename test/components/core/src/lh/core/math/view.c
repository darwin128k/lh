#include <float.h>
#include <math.h>
#include <string.h>

#include <lh/core/math/slice/initializer.h>
#include <lh/core/math/vec4.h>
#include <lh/core/math/view/initializer.h>
#include <lh/core/util/addr.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/near.h>

#include <float.h>

/* A row-major 3 x 4 matrix: element (r, c) is r * 10 + c. */
static const lh_float_t matrix[] = {0.0f,  1.0f,  2.0f,  3.0f,  10.0f, 11.0f,
                                    12.0f, 13.0f, 20.0f, 21.0f, 22.0f, 23.0f};

lh_math_slice_t
whole(lh_void)
{
    lh_math_slice_t s;

    lh_math_slice_init(lh_addr_of(s), matrix, 12U);
    return s;
}

lh_math_view_t
view_of(lh_usize_t offset, lh_usize_t stride, lh_usize_t count)
{
    const lh_math_slice_t s = whole();
    lh_math_view_t v;

    lh_math_view_init(lh_addr_of(v), lh_addr_of(s), offset, stride, count);
    return v;
}

lh_void
math_view_span_is_the_elements_between_the_first_and_the_last(lh_test_t *test)
{
    lh_test_check_eq(test, lh_math_view_get_span(1U, 0U), 0U);
    lh_test_check_eq(test, lh_math_view_get_span(4U, 0U), 0U);
    lh_test_check_eq(test, lh_math_view_get_span(4U, 1U), 1U);
    lh_test_check_eq(test, lh_math_view_get_span(1U, 4U), 4U);
    lh_test_check_eq(test, lh_math_view_get_span(4U, 3U), 9U);
}

lh_void
math_view_a_row_is_stride_one(lh_test_t *test)
{
    const lh_math_view_t row = view_of(4U, 1U, 4U);

    lh_test_check_real_eq(test, lh_math_view_get_size(lh_addr_of(row)), 4U);
    lh_test_check(test, !lh_math_view_is_empty(lh_addr_of(row)));
    for (lh_usize_t c = 0U; c < 4U; ++c)
    {
        lh_test_check_real_eq(test, lh_math_view_get_at(lh_addr_of(row), c), 10.0f + (lh_float_t)c);
    }
}

lh_void
math_view_a_column_is_stride_four_and_reaches_the_last_row(lh_test_t *test)
{
    const lh_math_view_t column = view_of(3U, 4U, 3U);

    lh_test_check_real_eq(test, lh_math_view_get_size(lh_addr_of(column)), 3U);
    lh_test_check_real_eq(test, lh_math_view_get_at(lh_addr_of(column), 0U), 3.0f);
    lh_test_check_real_eq(test, lh_math_view_get_at(lh_addr_of(column), 1U), 13.0f);
    lh_test_check_real_eq(test, lh_math_view_get_at(lh_addr_of(column), 2U), 23.0f);
}

lh_void
math_view_init_by_slice_is_every_element(lh_test_t *test)
{
    const lh_math_slice_t s = whole();
    lh_math_view_t v;

    lh_math_view_init_by_slice(lh_addr_of(v), lh_addr_of(s));
    lh_test_check_real_eq(test, lh_math_view_get_size(lh_addr_of(v)), 12U);
    lh_test_check_real_eq(test, lh_math_view_get_at(lh_addr_of(v), 0U), 0.0f);
    lh_test_check_real_eq(test, lh_math_view_get_at(lh_addr_of(v), 11U), 23.0f);
}

lh_void
math_view_empty_views(lh_test_t *test)
{
    const lh_math_view_t none = view_of(12U, 3U, 0U);

    lh_math_slice_t empty;
    lh_math_slice_init_empty(lh_addr_of(empty));
    lh_math_view_t v;
    lh_math_view_init_by_slice(lh_addr_of(v), lh_addr_of(empty));
    lh_test_check(test, lh_math_view_is_empty(lh_addr_of(v)));
    lh_test_check_real_eq(test, lh_math_view_get_size(lh_addr_of(v)), 0U);
    lh_test_check(test, lh_math_view_is_empty(lh_addr_of(none)));
    lh_test_check_real_eq(test, lh_math_view_dot(lh_addr_of(v), lh_addr_of(none)), 0.0f);
    lh_test_check_real_eq(test, lh_math_view_length(lh_addr_of(v)), 0.0f);
}

lh_void
math_view_dot_length_sq_and_length(lh_test_t *test)
{
    const lh_math_view_t row = view_of(0U, 1U, 3U);    /* 0, 1, 2 */
    const lh_math_view_t column = view_of(1U, 4U, 3U); /* 1, 11, 21 */
    const lh_float_t three_four[] = {3.0f, 4.0f};

    lh_test_check_real_eq(test, lh_math_view_dot(lh_addr_of(row), lh_addr_of(column)),
                          0.0f * 1.0f + 1.0f * 11.0f + 2.0f * 21.0f);
    lh_test_check_real_eq(test, lh_math_view_length_sq(lh_addr_of(row)), 5.0f);
    lh_math_slice_t s;
    lh_math_slice_init(lh_addr_of(s), three_four, 2U);
    lh_math_view_t v;
    lh_math_view_init_by_slice(lh_addr_of(v), lh_addr_of(s));
    lh_test_check_real_eq(test, lh_math_view_length_sq(lh_addr_of(v)), 25.0f);
    lh_test_check_real_eq(test, lh_math_view_length(lh_addr_of(v)), 5.0f);
}

lh_void
expect_sum_eq(lh_test_t *test, float got, float want)
{
    /* The core stores intermediates as float; the reference expression may be
       evaluated in extended precision on x87/68881. A relative tolerance
       catches real regressions without failing on 1-2 ULP differences. */
    lh_test_check_near(test, got, want, 1e-5f * (1.0f + fabs(want)));
}

lh_void
math_view_vector_dot_and_length_are_the_hand_written_sums(lh_test_t *test)
{
    const float values[] = {0.1f,  -2.75f, 3.3333333f, 1e-20f,   -0.0f,
                            7e10f, 0.5f,   -1.25f,     123.456f, 1e-3f};

    for (lh_usize_t i_x = 0; i_x < sizeof(values) / sizeof(values[0]); ++i_x)
    {
        const float x = values[i_x];

        for (lh_usize_t i_y = 0; i_y < sizeof(values) / sizeof(values[0]); ++i_y)
        {
            const float y = values[i_y];

            const float zs[] = {0.1f, -0.0f, 9.75f};

            for (lh_usize_t i_z = 0; i_z < sizeof(zs) / sizeof(zs[0]); ++i_z)
            {
                const float z = zs[i_z];

                const float w = x * 0.5f - z;
                lh_math_vec2_t a2;
                lh_math_vec2_t b2;
                lh_math_vec3_t a3;
                lh_math_vec3_t b3;
                lh_math_vec4_t a4;
                lh_math_vec4_t b4;

                lh_math_vec2_init(lh_addr_of(a2), x, y);
                lh_math_vec2_init(lh_addr_of(b2), y, z);
                lh_math_vec3_init(lh_addr_of(a3), x, y, z);
                lh_math_vec3_init(lh_addr_of(b3), z, x, y);
                lh_math_vec4_init(lh_addr_of(a4), x, y, z, w);
                lh_math_vec4_init(lh_addr_of(b4), w, z, y, x);

                expect_sum_eq(test, lh_math_vec2_dot(a2, b2), x * y + y * z);
                expect_sum_eq(test, lh_math_vec3_dot(a3, b3), x * z + y * x + z * y);
                expect_sum_eq(test, lh_math_vec4_dot(a4, b4), x * w + y * z + z * y + w * x);
                expect_sum_eq(test, lh_math_vec2_length_sq(a2), x * x + y * y);
                expect_sum_eq(test, lh_math_vec3_length_sq(a3), x * x + y * y + z * z);
                expect_sum_eq(test, lh_math_vec4_length_sq(a4), x * x + y * y + z * z + w * w);
                expect_sum_eq(test, lh_math_vec3_length(a3), sqrt(x * x + y * y + z * z));
            }
        }
    }
}

lh_void
math_view_death_get_at_past_the_end(lh_test_t *test)
{
    const lh_math_view_t column = view_of(3U, 4U, 3U);

    lh_test_check_death_of_assert(test, lh_math_view_get_at(lh_addr_of(column), 3U));
}

lh_void
math_view_death_a_view_past_its_slice_or_with_stride_zero(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, view_of(3U, 4U, 4U));
    lh_test_check_death_of_assert(test, view_of(0U, 0U, 2U));
}

lh_void
math_view_death_dot_of_different_sizes(lh_test_t *test)
{
    const lh_math_view_t a = view_of(0U, 1U, 2U);
    const lh_math_view_t b = view_of(0U, 1U, 3U);

    lh_test_check_death_of_assert(test, lh_math_view_dot(lh_addr_of(a), lh_addr_of(b)));
}

lh_void
math_view_initializer_fills_slice_stride_and_count(lh_test_t *test)
{
    static const lh_float_t data[4] = {1.0f, 2.0f, 3.0f, 4.0f};
    const lh_math_view_t view =
        lh_math_view_initializer(lh_math_slice_initializer(&data[0], &data[3]), 2, 2);

    lh_test_check_eq(test, view.slice.first, &data[0]);
    lh_test_check_eq(test, view.slice.second, &data[3]);
    lh_test_check_eq(test, view.stride, 2u);
    lh_test_check_eq(test, view.count, 2u);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(math_view, span_is_the_elements_between_the_first_and_the_last),
    lh_test_entry_of(math_view, a_row_is_stride_one),
    lh_test_entry_of(math_view, a_column_is_stride_four_and_reaches_the_last_row),
    lh_test_entry_of(math_view, init_by_slice_is_every_element),
    lh_test_entry_of(math_view, empty_views),
    lh_test_entry_of(math_view, dot_length_sq_and_length),
    lh_test_entry_of(math_view, vector_dot_and_length_are_the_hand_written_sums),
    lh_test_entry_of(math_view_death, get_at_past_the_end),
    lh_test_entry_of(math_view_death, a_view_past_its_slice_or_with_stride_zero),
    lh_test_entry_of(math_view_death, dot_of_different_sizes),
    lh_test_entry_of(math_view_initializer, fills_slice_stride_and_count),
};

const lh_test_list_t lh_core_math_view_tests = lh_test_list_initializer(entries);
