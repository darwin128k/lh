/**
 * @file test.c
 * @brief The state of a running test: checks are counted and told to the report.
 */

#include <lh/core/attribute/unused.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/** More failures than a test below makes. */
#define TEST_STATE_SEEN_MAX 4U

struct test_state_seen
{
    lh_uint_t line;
    lh_str_cptr expression;
    lh_bool_t has_values;
};

typedef struct test_state_seen test_state_seen_t;

/* A test inside the test, and the failures its report was told. */
struct test_state
{
    test_state_seen_t failures[TEST_STATE_SEEN_MAX];
    lh_usize_t failures_count;
    lh_test_entry_t entry;
    lh_test_report_t report;
    lh_test_t test;
};

typedef struct test_state test_state_t;

lh_void
test_state_remember(lh_self_ptr self, const lh_test_entry_t *entry,
                    const lh_test_failure_t *failure)
{
    test_state_t *state = self;
    const lh_usize_t index = state->failures_count++;

    LH_ATTRIBUTE_UNUSED(entry);
    if (index < TEST_STATE_SEEN_MAX)
    {
        state->failures[index].line = lh_test_failure_get_line(failure);
        state->failures[index].expression = lh_test_failure_get_expression(failure);
        state->failures[index].has_values = lh_test_failure_get_left(failure) != lh_null &&
                                            lh_test_failure_get_right(failure) != lh_null;
    }
}

lh_void
test_state_init(test_state_t *self)
{
    const lh_test_entry_t entry = {"suite", "name", lh_null};

    self->failures_count = 0U;
    self->entry = entry;
    lh_test_report_init(&self->report, lh_null, test_state_remember, lh_null, lh_null, lh_null,
                        self);
    lh_test_init(&self->test, &self->entry, &self->report);
}

lh_void
test_state_a_check_that_holds_is_silent(lh_test_t *test)
{
    test_state_t state;

    test_state_init(&state);
    lh_test_check(test, lh_test_check_at(&state.test, lh_bool_true, "a.c", 1, "x"));
    lh_test_check(test,
                  lh_test_compare_at(&state.test, lh_test_relation_lt, lh_test_value_from_sint(1),
                                     lh_test_value_from_sint(2), "a.c", 2, "y"));
    lh_test_check_eq(test, state.failures_count, 0U);
    lh_test_check_eq(test, lh_test_get_outcome(&state.test), lh_test_outcome_passed);
}

lh_void
test_state_every_failure_is_counted_and_told(lh_test_t *test)
{
    test_state_t state;

    test_state_init(&state);
    lh_test_check(test, !lh_test_check_at(&state.test, lh_bool_false, "a.c", 7, "x"));
    lh_test_check(test,
                  !lh_test_compare_at(&state.test, lh_test_relation_eq, lh_test_value_from_sint(1),
                                      lh_test_value_from_sint(2), "a.c", 8, "y"));
    lh_test_require_eq(test, state.failures_count, 2U);
    lh_test_check_eq(test, state.failures[0].line, 7U);
    lh_test_check_text_eq(test, state.failures[0].expression, "x");
    lh_test_check(test, !state.failures[0].has_values);
    lh_test_check_eq(test, state.failures[1].line, 8U);
    lh_test_check(test, state.failures[1].has_values);
    lh_test_check_eq(test, lh_test_get_failures(&state.test), 2U);
    lh_test_check_eq(test, lh_test_get_outcome(&state.test), lh_test_outcome_failed);
}

lh_void
test_state_a_skip_does_not_hide_a_failure(lh_test_t *test)
{
    test_state_t state;

    test_state_init(&state);
    lh_test_skip(&state.test, lh_null);
    lh_test_check_eq(test, lh_test_get_outcome(&state.test), lh_test_outcome_skipped);
    LH_ATTRIBUTE_UNUSED(lh_test_check_at(&state.test, lh_bool_false, "a.c", 1, "x"));
    lh_test_check_eq(test, lh_test_get_outcome(&state.test), lh_test_outcome_failed);
}

lh_void
test_state_an_empty_report_is_silent(lh_test_t *test)
{
    test_state_t state;

    test_state_init(&state);
    lh_test_report_init(&state.report, lh_null, lh_null, lh_null, lh_null, lh_null, lh_null);
    lh_test_check(test, !lh_test_check_at(&state.test, lh_bool_false, "a.c", 1, "x"));
    lh_test_check_eq(test, lh_test_get_failures(&state.test), 1U);
}

/* A label met before closes what was entered after it: an inner loop that is over. */
lh_void
test_state_a_place_entered_again_takes_the_inner_ones_with_it(lh_test_t *test)
{
    test_state_t state;

    test_state_init(&state);
    lh_test_enter(&state.test, "row", lh_test_value_from_sint(1));
    lh_test_enter(&state.test, "column", lh_test_value_from_sint(2));
    lh_test_check_eq(test, state.test.places_count, 2U);
    lh_test_enter(&state.test, "row", lh_test_value_from_sint(3));
    lh_test_require_eq(test, state.test.places_count, 1U);
    lh_test_check_eq(test, lh_test_place_get_value(&state.test.places[0])->data.sint, 3);
}

lh_void
test_state_a_place_too_many_is_left_out(lh_test_t *test)
{
    static const lh_str_cptr labels[] = {"a", "b", "c", "d", "e", "f"};
    test_state_t state;

    test_state_init(&state);
    for (lh_usize_t i = 0U; i < sizeof(labels) / sizeof(labels[0]); ++i)
    {
        lh_test_enter(&state.test, labels[i], lh_test_value_from_uint(i));
    }
    lh_test_check_eq(test, state.test.places_count, LH_TEST_PLACES_MAX);
    lh_test_check_text_eq(
        test, lh_test_place_get_label(&state.test.places[LH_TEST_PLACES_MAX - 1U]), "d");
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(test_state, a_check_that_holds_is_silent),
    lh_test_entry_of(test_state, every_failure_is_counted_and_told),
    lh_test_entry_of(test_state, a_skip_does_not_hide_a_failure),
    lh_test_entry_of(test_state, an_empty_report_is_silent),
    lh_test_entry_of(test_state, a_place_entered_again_takes_the_inner_ones_with_it),
    lh_test_entry_of(test_state, a_place_too_many_is_left_out),
};

const lh_test_list_t lh_test_tests = lh_test_list_initializer(entries);
