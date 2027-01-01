#include <lh/rail/context.h>
#include <lh/rail/context/initializer.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

struct state
{
    int opens;
    int closes;
    lh_ptr closed;
};

typedef struct state state_t;

lh_void
state_init(state_t *self)
{
    const state_t zero = {0};

    *self = zero;
}

lh_ptr
open_state(lh_ptr user)
{
    state_t *s = (state_t *)user;
    ++s->opens;
    return s;
}

lh_void
close_state(lh_ptr user, lh_ptr local)
{
    state_t *s = (state_t *)user;
    ++s->closes;
    s->closed = local;
}

lh_void
rail_context_initializer_holds_both_calls_and_the_pointer(lh_test_t *test)
{
    state_t s;

    state_init(&s);
    lh_rail_context_t context = lh_rail_context_initializer(open_state, close_state, &s);
    lh_test_check_eq(test, lh_rail_context_get_open_cb(&context), open_state);
    lh_test_check_eq(test, lh_rail_context_get_close_cb(&context), close_state);
    lh_test_check_eq(test, lh_rail_context_get_user(&context), &s);
}

lh_void
rail_context_init_fills_and_assign_copies(lh_test_t *test)
{
    state_t s;

    state_init(&s);
    lh_rail_context_t context;
    lh_rail_context_init(&context, open_state, close_state, &s);
    lh_rail_context_t copy;
    lh_rail_context_assign(&copy, &context);
    lh_test_check_eq(test, lh_rail_context_get_open_cb(&copy), open_state);
    lh_test_check_eq(test, lh_rail_context_get_close_cb(&copy), close_state);
    lh_test_check_eq(test, lh_rail_context_get_user(&copy), &s);
    lh_rail_context_set_open_cb(&copy, lh_null);
    lh_rail_context_set_close_cb(&copy, lh_null);
    lh_rail_context_set_user(&copy, lh_null);
    lh_test_check_eq(test, lh_rail_context_get_open_cb(&copy), lh_null);
    lh_test_check_eq(test, lh_rail_context_get_close_cb(&copy), lh_null);
    lh_test_check_eq(test, lh_rail_context_get_user(&copy), lh_null);
}

lh_void
rail_context_run_open_returns_local_and_close_receives_it(lh_test_t *test)
{
    state_t s;

    state_init(&s);
    lh_rail_context_t context = lh_rail_context_initializer(open_state, close_state, &s);
    lh_ptr local = lh_rail_context_run_open(&context);
    lh_test_check_eq(test, local, &s);
    lh_rail_context_run_close(&context, local);
    lh_test_check_eq(test, s.opens, 1);
    lh_test_check_eq(test, s.closes, 1);
    lh_test_check_eq(test, s.closed, &s);
}

lh_void
rail_context_run_empty_context_opens_nothing(lh_test_t *test)
{
    lh_rail_context_t context = lh_rail_context_initializer(lh_null, lh_null, lh_null);
    lh_test_check_eq(test, lh_rail_context_run_open(&context), lh_null);
    lh_rail_context_run_close(&context, lh_null);
}

lh_void
rail_context_death_rejects_null_context(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_rail_context_run_open(lh_null));
    lh_test_check_death_of_assert(test, lh_rail_context_set_user(lh_null, lh_null));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(rail_context_initializer, holds_both_calls_and_the_pointer),
    lh_test_entry_of(rail_context_init, fills_and_assign_copies),
    lh_test_entry_of(rail_context_run, open_returns_local_and_close_receives_it),
    lh_test_entry_of(rail_context_run, empty_context_opens_nothing),
    lh_test_entry_of(rail_context_death, rejects_null_context),
};

const lh_test_list_t lh_rail_context_tests = lh_test_list_initializer(entries);
