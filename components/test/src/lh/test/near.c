#include <lh/test/near.h>

#include <lh/core/cast/static.h>
#include <lh/core/str/format/text.h>

/** Room for the largest `double` with the digits below. */
#define LH_TEST_NEAR_TEXT_SIZE 336U

lh_bool_t
lh_test_near_tell(lh_test_t *self, lh_bool_t holds, double left, double right, lh_str_cptr file,
                  lh_uint_t line, lh_str_cptr expression)
{
    if (!holds)
    {
        lh_char_t texts[2][LH_TEST_NEAR_TEXT_SIZE];
        lh_test_failure_t failure;

        texts[0][lh_str_ptr_format_text(texts[0], LH_TEST_NEAR_TEXT_SIZE - 1u, "%.15f", left)] = 0;
        texts[1][lh_str_ptr_format_text(texts[1], LH_TEST_NEAR_TEXT_SIZE - 1u, "%.15f", right)] = 0;

        const lh_test_value_t left_value = lh_test_value_from_other(texts[0]);
        const lh_test_value_t right_value = lh_test_value_from_other(texts[1]);

        lh_test_failure_init(&failure, file, line, expression, &left_value, &right_value);
        lh_test_failure_set_places(&failure, self->places, self->places_count);
        lh_test_fail(self, &failure);
    }
    return holds;
}

lh_sllong_t
lh_test_near_get_thousandths(double number)
{
    const double limit = 1e15;

    /* A NaN is neither and ends as the lower limit. */
    return (lh_sllong_t)((number > limit ? limit : number > -limit ? number : -limit) * 1000.0);
}

lh_bool_t
lh_test_near_compare_at(lh_test_t *self, lh_test_relation_t relation, double left, double right,
                        lh_str_cptr file, lh_uint_t line, lh_str_cptr expression)
{
    lh_bool_t holds;

    switch (relation)
    {
    case lh_test_relation_eq:
        holds = left == right;
        break;
    case lh_test_relation_ne:
        holds = left != right;
        break;
    case lh_test_relation_lt:
        holds = left < right;
        break;
    case lh_test_relation_le:
        holds = left <= right;
        break;
    case lh_test_relation_gt:
        holds = left > right;
        break;
    case lh_test_relation_ge:
        holds = left >= right;
        break;
    default:
        holds = lh_bool_false;
        break;
    }
    return lh_test_near_tell(self, holds, left, right, file, line, expression);
}

lh_bool_t
lh_test_near_at(lh_test_t *self, double left, double right, double distance, lh_str_cptr file,
                lh_uint_t line, lh_str_cptr expression)
{
    /* Two infinities are equal and have no distance. */
    const lh_bool_t holds = left == right || (left - right <= distance && right - left <= distance);

    return lh_test_near_tell(self, holds, left, right, file, line, expression);
}

lh_bool_t
lh_test_near_float_at(lh_test_t *self, lh_float_t left, lh_float_t right, lh_str_cptr file,
                      lh_uint_t line, lh_str_cptr expression)
{
    union
    {
        lh_float_t number;
        lh_u32_t bits;
    } ends[2];

    lh_s64_t positions[2];

    ends[0].number = left;
    ends[1].number = right;
    /* The bits of a float are its position among them, counted from zero either way. */
    for (lh_usize_t i = 0u; i < 2u; ++i)
    {
        const lh_s64_t magnitude = ends[i].bits & 0x7FFFFFFFu;

        positions[i] = (ends[i].bits >> 31) != 0u ? -magnitude : magnitude;
    }

    const lh_s64_t steps = positions[0] - positions[1];
    const lh_bool_t holds = left == left && right == right && steps <= LH_TEST_NEAR_STEPS &&
                            steps >= -LH_TEST_NEAR_STEPS;

    return lh_test_near_tell(self, holds, left, right, file, line, expression);
}
