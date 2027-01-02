/**
 * @file loader.c
 * @brief Shared loading transitions and rollback over concrete ownership.
 */

#include <lh/core/loader.h>
#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>

const lh_loader_t *
lh_loader_get_identity(const lh_loader_t *self)
{
    lh_assert_runtime_ref(self);
    return self->identity;
}

lh_void
lh_loader_set_identity(lh_loader_t *self, const lh_loader_t *value)
{
    lh_assert_runtime_ref(self);
    self->identity = value;
}

const lh_loader_backend_t *
lh_loader_get_backend(const lh_loader_t *self)
{
    lh_assert_runtime_ref(self);
    return self->backend;
}

lh_void
lh_loader_set_backend(lh_loader_t *self, const lh_loader_backend_t *value)
{
    lh_assert_runtime_ref(self);
    self->backend = value;
}

lh_self_ptr
lh_loader_get_context(const lh_loader_t *self)
{
    lh_assert_runtime_ref(self);
    return self->context;
}

lh_void
lh_loader_set_context(lh_loader_t *self, lh_self_ptr value)
{
    lh_assert_runtime_ref(self);
    self->context = value;
}

lh_bool_t
lh_loader_get_busy(const lh_loader_t *self)
{
    lh_assert_runtime_ref(self);
    return self->busy;
}

lh_void
lh_loader_set_busy(lh_loader_t *self, lh_bool_t value)
{
    lh_assert_runtime_ref(self);
    self->busy = value;
}

lh_void
lh_loader_init(lh_loader_t *self, const lh_loader_backend_t *backend, lh_self_ptr context)
{
    lh_loader_set_identity(self, self);
    lh_loader_set_backend(self, backend);
    lh_loader_set_context(self, context);
    lh_loader_set_busy(self, lh_bool_false);
}

lh_bool_t
lh_loader_is_valid(const lh_loader_t *self)
{
    return lh_null_ne(self) && lh_ptr_eq(lh_loader_get_identity(self), self) &&
           lh_loader_backend_is_valid(lh_loader_get_backend(self));
}

lh_loader_state_t
lh_loader_get_state(const lh_loader_t *self)
{
    lh_return_if(!lh_loader_is_valid(self), lh_loader_state_invalid);
    lh_loader_state_cb const query = lh_loader_backend_get_state_cb(lh_loader_get_backend(self));
    const lh_loader_state_t state = query(lh_loader_get_context(self));
    return state >= lh_loader_state_empty && state <= lh_loader_state_cleanup
               ? state
               : lh_loader_state_invalid;
}

lh_loader_result_t
lh_loader_get_entry_result(const lh_loader_t *self)
{
    lh_return_if(!lh_loader_is_valid(self), lh_loader_result_invalid);
    return lh_loader_get_busy(self) ? lh_loader_result_busy : lh_loader_result_ok;
}

lh_loader_result_t
lh_loader_try_prepare(lh_loader_t *self, const lh_ptr request)
{
    const lh_loader_result_t entry = lh_loader_get_entry_result(self);
    lh_return_if(entry != lh_loader_result_ok, entry);
    lh_return_if(lh_loader_get_state(self) != lh_loader_state_empty, lh_loader_result_invalid);

    lh_loader_set_busy(self, lh_bool_true);
    const lh_bool_t ok = lh_loader_backend_get_prepare_cb(lh_loader_get_backend(self))(
        lh_loader_get_context(self), request);
    lh_loader_set_busy(self, lh_bool_false);

    const lh_loader_state_t state = lh_loader_get_state(self);
    if (ok)
    {
        return state == lh_loader_state_prepared ? lh_loader_result_ok : lh_loader_result_invalid;
    }
    return state == lh_loader_state_empty || state == lh_loader_state_prepared ||
                   state == lh_loader_state_cleanup
               ? lh_loader_result_prepare_failed
               : lh_loader_result_invalid;
}

lh_loader_result_t
lh_loader_try_activate(lh_loader_t *self)
{
    const lh_loader_result_t entry = lh_loader_get_entry_result(self);
    lh_return_if(entry != lh_loader_result_ok, entry);
    lh_return_if(lh_loader_get_state(self) != lh_loader_state_prepared, lh_loader_result_invalid);

    lh_loader_action_cb const activate =
        lh_loader_backend_get_activate_cb(lh_loader_get_backend(self));
    lh_return_if(lh_null_eq(activate), lh_loader_result_ok);

    lh_loader_set_busy(self, lh_bool_true);
    const lh_bool_t ok = activate(lh_loader_get_context(self));
    lh_loader_set_busy(self, lh_bool_false);

    const lh_loader_state_t state = lh_loader_get_state(self);
    if (ok)
    {
        return state == lh_loader_state_active ? lh_loader_result_ok : lh_loader_result_invalid;
    }
    return state == lh_loader_state_prepared || state == lh_loader_state_cleanup
               ? lh_loader_result_activate_failed
               : lh_loader_result_invalid;
}

lh_loader_result_t
lh_loader_try_deactivate(lh_loader_t *self)
{
    const lh_loader_result_t entry = lh_loader_get_entry_result(self);
    lh_return_if(entry != lh_loader_result_ok, entry);
    const lh_loader_state_t before = lh_loader_get_state(self);
    lh_return_if(before == lh_loader_state_invalid, lh_loader_result_invalid);
    lh_return_if(before != lh_loader_state_active, lh_loader_result_ok);

    lh_loader_action_cb const deactivate =
        lh_loader_backend_get_deactivate_cb(lh_loader_get_backend(self));
    lh_return_if(lh_null_eq(deactivate), lh_loader_result_invalid);

    lh_loader_set_busy(self, lh_bool_true);
    const lh_bool_t ok = deactivate(lh_loader_get_context(self));
    lh_loader_set_busy(self, lh_bool_false);

    const lh_loader_state_t after = lh_loader_get_state(self);
    lh_return_if(after == lh_loader_state_invalid, lh_loader_result_invalid);
    if (!ok)
    {
        return lh_loader_result_deactivate_failed;
    }
    return after == lh_loader_state_prepared || after == lh_loader_state_cleanup ||
                   after == lh_loader_state_empty
               ? lh_loader_result_ok
               : lh_loader_result_invalid;
}

lh_loader_result_t
lh_loader_try_release(lh_loader_t *self)
{
    const lh_loader_result_t entry = lh_loader_get_entry_result(self);
    lh_return_if(entry != lh_loader_result_ok, entry);
    const lh_loader_state_t before = lh_loader_get_state(self);
    lh_return_if(before == lh_loader_state_empty, lh_loader_result_ok);
    lh_return_if(before != lh_loader_state_prepared && before != lh_loader_state_cleanup,
                 lh_loader_result_invalid);

    lh_loader_set_busy(self, lh_bool_true);
    const lh_bool_t ok =
        lh_loader_backend_get_release_cb(lh_loader_get_backend(self))(lh_loader_get_context(self));
    lh_loader_set_busy(self, lh_bool_false);

    const lh_loader_state_t after = lh_loader_get_state(self);
    lh_return_if(after == lh_loader_state_active || after == lh_loader_state_invalid,
                 lh_loader_result_invalid);
    if (!ok)
    {
        return lh_loader_result_release_failed;
    }
    return after == lh_loader_state_empty ? lh_loader_result_ok : lh_loader_result_invalid;
}

lh_loader_result_t
lh_loader_try_unload(lh_loader_t *self)
{
    const lh_loader_result_t result = lh_loader_try_deactivate(self);
    return result == lh_loader_result_ok ? lh_loader_try_release(self) : result;
}

lh_loader_result_t
lh_loader_try_load(lh_loader_t *self, const lh_ptr request)
{
    lh_loader_result_t result = lh_loader_try_prepare(self, request);
    if (result == lh_loader_result_ok)
    {
        result = lh_loader_try_activate(self);
    }
    if (result == lh_loader_result_prepare_failed || result == lh_loader_result_activate_failed)
    {
        const lh_loader_result_t rollback = lh_loader_try_unload(self);
        if (rollback != lh_loader_result_ok)
        {
            return rollback;
        }
    }
    return result;
}

lh_void
lh_loader_prepare(lh_loader_t *self, const lh_ptr request)
{
    const lh_loader_result_t result = lh_loader_try_prepare(self, request);
    lh_runtime_check_if(result != lh_loader_result_ok, lh_runtime_error_code_not_accepted);
}

lh_void
lh_loader_activate(lh_loader_t *self)
{
    const lh_loader_result_t result = lh_loader_try_activate(self);
    lh_runtime_check_if(result != lh_loader_result_ok, lh_runtime_error_code_not_accepted);
}

lh_void
lh_loader_deactivate(lh_loader_t *self)
{
    const lh_loader_result_t result = lh_loader_try_deactivate(self);
    lh_runtime_check_if(result != lh_loader_result_ok, lh_runtime_error_code_not_accepted);
}

lh_void
lh_loader_release(lh_loader_t *self)
{
    const lh_loader_result_t result = lh_loader_try_release(self);
    lh_runtime_check_if(result != lh_loader_result_ok, lh_runtime_error_code_not_accepted);
}

lh_void
lh_loader_load(lh_loader_t *self, const lh_ptr request)
{
    const lh_loader_result_t result = lh_loader_try_load(self, request);
    lh_runtime_check_if(result != lh_loader_result_ok, lh_runtime_error_code_not_accepted);
}

lh_void
lh_loader_unload(lh_loader_t *self)
{
    const lh_loader_result_t result = lh_loader_try_unload(self);
    lh_runtime_check_if(result != lh_loader_result_ok, lh_runtime_error_code_not_accepted);
}
