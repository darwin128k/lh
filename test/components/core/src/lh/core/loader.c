/**
 * @file loader.c
 * @brief Verify the abstract loading workflow using independent backend objects.
 */

#include <lh/core/loader.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

struct loader_fixture
{
    lh_loader_t *model;
    lh_loader_state_t state;
    lh_loader_state_t fail_prepare;
    lh_bool_t fail_activate;
    lh_bool_t fail_deactivate;
    lh_bool_t fail_release;
    lh_bool_t drop_on_failure;
    lh_bool_t wrong_state;
    lh_loader_result_t reentry;
    lh_uint_t trace;
    const lh_ptr request;
};

typedef struct loader_fixture loader_fixture_t;

lh_loader_state_t
loader_fixture_state(const lh_self_ptr self)
{
    const loader_fixture_t *fixture = self;
    return fixture->state;
}

lh_bool_t
loader_fixture_prepare(lh_self_ptr self, const lh_ptr request)
{
    loader_fixture_t *fixture = self;
    fixture->trace = fixture->trace * 10U + 1U;
    fixture->request = request;
    fixture->reentry = lh_loader_try_unload(fixture->model);
    if (fixture->wrong_state)
    {
        fixture->state = lh_loader_state_active;
        return lh_bool_true;
    }
    fixture->state = fixture->fail_prepare;
    return fixture->fail_prepare == lh_loader_state_prepared;
}

lh_bool_t
loader_fixture_activate(lh_self_ptr self)
{
    loader_fixture_t *fixture = self;
    fixture->trace = fixture->trace * 10U + 2U;
    fixture->reentry = lh_loader_try_release(fixture->model);
    if (fixture->fail_activate)
    {
        return lh_bool_false;
    }
    fixture->state = lh_loader_state_active;
    return lh_bool_true;
}

lh_bool_t
loader_fixture_deactivate(lh_self_ptr self)
{
    loader_fixture_t *fixture = self;
    fixture->trace = fixture->trace * 10U + 3U;
    if (fixture->fail_deactivate)
    {
        return lh_bool_false;
    }
    fixture->state = lh_loader_state_prepared;
    return lh_bool_true;
}

lh_bool_t
loader_fixture_release(lh_self_ptr self)
{
    loader_fixture_t *fixture = self;
    fixture->trace = fixture->trace * 10U + 4U;
    if (fixture->fail_release)
    {
        fixture->state = fixture->drop_on_failure ? lh_loader_state_empty : lh_loader_state_cleanup;
        return lh_bool_false;
    }
    fixture->state = lh_loader_state_empty;
    return lh_bool_true;
}

lh_void
loader_fixture_init(loader_fixture_t *fixture, lh_loader_t *model, lh_loader_backend_t *backend,
                    lh_bool_t activation)
{
    *fixture = (loader_fixture_t){0};
    fixture->model = model;
    fixture->fail_prepare = lh_loader_state_prepared;
    lh_loader_backend_init(backend, loader_fixture_state, loader_fixture_prepare,
                           activation ? loader_fixture_activate : lh_null,
                           activation ? loader_fixture_deactivate : lh_null,
                           loader_fixture_release);
    lh_loader_init(model, backend, fixture);
}

lh_void
loader_active_object_and_reverse_order(lh_test_t *test)
{
    lh_loader_t model;
    lh_loader_backend_t backend;
    loader_fixture_t fixture;
    loader_fixture_init(&fixture, &model, &backend, lh_bool_true);
    lh_uint_t opaque_request = 42U;
    lh_test_check_eq(test, lh_loader_get_state(&model), lh_loader_state_empty);
    lh_test_check_eq(test, lh_loader_try_load(&model, &opaque_request), lh_loader_result_ok);
    lh_test_check_eq(test, fixture.request, &opaque_request);
    lh_test_check_eq(test, fixture.trace, 12U);
    lh_test_check_eq(test, fixture.reentry, lh_loader_result_busy);
    lh_test_check_eq(test, lh_loader_get_state(&model), lh_loader_state_active);
    lh_test_check_eq(test, lh_loader_try_load(&model, lh_null), lh_loader_result_invalid);
    lh_test_check_eq(test, lh_loader_try_release(&model), lh_loader_result_invalid);
    lh_test_check_eq(test, lh_loader_try_unload(&model), lh_loader_result_ok);
    lh_test_check_eq(test, fixture.trace, 1234U);
    lh_test_check_eq(test, lh_loader_get_state(&model), lh_loader_state_empty);
    lh_test_check_eq(test, lh_loader_try_unload(&model), lh_loader_result_ok);
    lh_test_check_eq(test, fixture.trace, 1234U);
}

lh_void
loader_library_without_activation(lh_test_t *test)
{
    lh_loader_t model;
    lh_loader_backend_t backend;
    loader_fixture_t fixture;
    loader_fixture_init(&fixture, &model, &backend, lh_bool_false);
    lh_test_check_eq(test, lh_loader_try_load(&model, lh_null), lh_loader_result_ok);
    lh_test_check_eq(test, lh_loader_get_state(&model), lh_loader_state_prepared);
    lh_test_check_eq(test, fixture.trace, 1U);
    lh_test_check_eq(test, lh_loader_try_unload(&model), lh_loader_result_ok);
    lh_test_check_eq(test, fixture.trace, 14U);
    lh_test_check_eq(test, lh_loader_get_state(&model), lh_loader_state_empty);
}

lh_void
loader_failed_preparation_and_activation(lh_test_t *test)
{
    lh_loader_t model;
    lh_loader_backend_t backend;
    loader_fixture_t fixture;
    loader_fixture_init(&fixture, &model, &backend, lh_bool_true);
    fixture.fail_prepare = lh_loader_state_empty;
    lh_test_check_eq(test, lh_loader_try_load(&model, lh_null), lh_loader_result_prepare_failed);
    lh_test_check_eq(test, fixture.trace, 1U);
    fixture.trace = 0U;
    fixture.fail_prepare = lh_loader_state_cleanup;
    lh_test_check_eq(test, lh_loader_try_load(&model, lh_null), lh_loader_result_prepare_failed);
    lh_test_check_eq(test, fixture.trace, 14U);
    lh_test_check_eq(test, lh_loader_get_state(&model), lh_loader_state_empty);

    fixture.trace = 0U;
    fixture.fail_prepare = lh_loader_state_prepared;
    fixture.fail_activate = lh_bool_true;
    lh_test_check_eq(test, lh_loader_try_load(&model, lh_null), lh_loader_result_activate_failed);
    lh_test_check_eq(test, fixture.trace, 124U);
    lh_test_check_eq(test, lh_loader_get_state(&model), lh_loader_state_empty);
}

lh_void
loader_failed_stop_and_release_retry(lh_test_t *test)
{
    lh_loader_t model;
    lh_loader_backend_t backend;
    loader_fixture_t fixture;
    loader_fixture_init(&fixture, &model, &backend, lh_bool_true);
    lh_test_require_eq(test, lh_loader_try_load(&model, lh_null), lh_loader_result_ok);
    fixture.fail_deactivate = lh_bool_true;
    lh_test_check_eq(test, lh_loader_try_unload(&model), lh_loader_result_deactivate_failed);
    lh_test_check_eq(test, fixture.trace, 123U);
    lh_test_check_eq(test, lh_loader_get_state(&model), lh_loader_state_active);
    fixture.fail_deactivate = lh_bool_false;
    fixture.fail_release = lh_bool_true;
    lh_test_check_eq(test, lh_loader_try_unload(&model), lh_loader_result_release_failed);
    lh_test_check_eq(test, fixture.trace, 12334U);
    lh_test_check_eq(test, lh_loader_get_state(&model), lh_loader_state_cleanup);
    fixture.fail_release = lh_bool_false;
    lh_test_check_eq(test, lh_loader_try_unload(&model), lh_loader_result_ok);
    lh_test_check_eq(test, fixture.trace, 123344U);
    lh_test_check_eq(test, lh_loader_get_state(&model), lh_loader_state_empty);
}

lh_void
loader_rollback_failure_retains_owned_object(lh_test_t *test)
{
    lh_loader_t model;
    lh_loader_backend_t backend;
    loader_fixture_t fixture;
    loader_fixture_init(&fixture, &model, &backend, lh_bool_true);
    fixture.fail_activate = lh_bool_true;
    fixture.fail_release = lh_bool_true;
    lh_test_check_eq(test, lh_loader_try_load(&model, lh_null), lh_loader_result_release_failed);
    lh_test_check_eq(test, fixture.trace, 124U);
    lh_test_check_eq(test, lh_loader_get_state(&model), lh_loader_state_cleanup);
    lh_test_check_eq(test, lh_loader_try_load(&model, lh_null), lh_loader_result_invalid);
    fixture.fail_release = lh_bool_false;
    lh_test_check_eq(test, lh_loader_try_unload(&model), lh_loader_result_ok);
    lh_test_check_eq(test, fixture.trace, 1244U);
}

lh_void
loader_invalid_tables_copies_and_backend_transitions(lh_test_t *test)
{
    lh_loader_t model;
    lh_loader_backend_t backend;
    loader_fixture_t fixture;
    loader_fixture_init(&fixture, &model, &backend, lh_bool_true);
    lh_test_check_eq(test, lh_loader_try_load(lh_null, lh_null), lh_loader_result_invalid);
    lh_loader_t copied = model;
    lh_test_check_eq(test, lh_loader_try_load(&copied, lh_null), lh_loader_result_invalid);
    lh_loader_backend_set_deactivate_cb(&backend, lh_null);
    lh_test_check(test, !lh_loader_backend_is_valid(&backend));
    lh_test_check_eq(test, lh_loader_try_load(&model, lh_null), lh_loader_result_invalid);
    lh_test_check_eq(test, fixture.trace, 0U);
    lh_loader_backend_set_deactivate_cb(&backend, loader_fixture_deactivate);
    fixture.wrong_state = lh_bool_true;
    lh_test_check_eq(test, lh_loader_try_load(&model, lh_null), lh_loader_result_invalid);
    lh_test_check_eq(test, lh_loader_get_state(&model), lh_loader_state_active);
    lh_test_check_eq(test, fixture.trace, 1U);
    lh_test_check_eq(test, lh_loader_try_unload(&model), lh_loader_result_ok);
}

lh_void
loader_failed_release_with_no_owned_handle(lh_test_t *test)
{
    lh_loader_t model;
    lh_loader_backend_t backend;
    loader_fixture_t fixture;
    loader_fixture_init(&fixture, &model, &backend, lh_bool_false);
    lh_test_require_eq(test, lh_loader_try_load(&model, lh_null), lh_loader_result_ok);
    fixture.fail_release = lh_bool_true;
    fixture.drop_on_failure = lh_bool_true;
    lh_test_check_eq(test, lh_loader_try_unload(&model), lh_loader_result_release_failed);
    lh_test_check_eq(test, lh_loader_get_state(&model), lh_loader_state_empty);
    lh_test_check_eq(test, fixture.trace, 14U);
    lh_test_check_eq(test, lh_loader_try_unload(&model), lh_loader_result_ok);
    lh_test_check_eq(test, fixture.trace, 14U);
}

lh_void
loader_explicit_steps_and_checked_forms(lh_test_t *test)
{
    lh_loader_t model;
    lh_loader_backend_t backend;
    loader_fixture_t fixture;
    loader_fixture_init(&fixture, &model, &backend, lh_bool_true);
    lh_loader_prepare(&model, lh_null);
    lh_loader_activate(&model);
    lh_loader_deactivate(&model);
    lh_loader_release(&model);
    lh_test_check_eq(test, fixture.trace, 1234U);
    fixture.trace = 0U;
    lh_loader_load(&model, lh_null);
    lh_loader_unload(&model);
    lh_test_check_eq(test, fixture.trace, 1234U);
    lh_test_check_death(test, lh_loader_prepare(lh_null, lh_null));
    lh_test_check_death(test, lh_loader_activate(lh_null));
    lh_test_check_death(test, lh_loader_deactivate(lh_null));
    lh_test_check_death(test, lh_loader_release(lh_null));
    lh_test_check_death(test, lh_loader_load(lh_null, lh_null));
    lh_test_check_death(test, lh_loader_unload(lh_null));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(loader, active_object_and_reverse_order),
    lh_test_entry_of(loader, library_without_activation),
    lh_test_entry_of(loader, failed_preparation_and_activation),
    lh_test_entry_of(loader, failed_stop_and_release_retry),
    lh_test_entry_of(loader, rollback_failure_retains_owned_object),
    lh_test_entry_of(loader, invalid_tables_copies_and_backend_transitions),
    lh_test_entry_of(loader, failed_release_with_no_owned_handle),
    lh_test_entry_of(loader, explicit_steps_and_checked_forms),
};

const lh_test_list_t lh_core_loader_tests = lh_test_list_initializer(entries);
