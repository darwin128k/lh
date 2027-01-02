/**
 * @file backend.c
 * @brief Loading backend slots and structural contract validation.
 */

#include <lh/core/loader/backend.h>
#include <lh/core/assert/runtime.h>

lh_loader_state_cb
lh_loader_backend_get_state_cb(const lh_loader_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->state;
}

lh_void
lh_loader_backend_set_state_cb(lh_loader_backend_t *self, lh_loader_state_cb callback)
{
    lh_assert_runtime_ref(self);
    self->state = callback;
}

lh_loader_prepare_cb
lh_loader_backend_get_prepare_cb(const lh_loader_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->prepare;
}

lh_void
lh_loader_backend_set_prepare_cb(lh_loader_backend_t *self, lh_loader_prepare_cb callback)
{
    lh_assert_runtime_ref(self);
    self->prepare = callback;
}

lh_loader_action_cb
lh_loader_backend_get_activate_cb(const lh_loader_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->activate;
}

lh_void
lh_loader_backend_set_activate_cb(lh_loader_backend_t *self, lh_loader_action_cb callback)
{
    lh_assert_runtime_ref(self);
    self->activate = callback;
}

lh_loader_action_cb
lh_loader_backend_get_deactivate_cb(const lh_loader_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->deactivate;
}

lh_void
lh_loader_backend_set_deactivate_cb(lh_loader_backend_t *self, lh_loader_action_cb callback)
{
    lh_assert_runtime_ref(self);
    self->deactivate = callback;
}

lh_loader_action_cb
lh_loader_backend_get_release_cb(const lh_loader_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->release;
}

lh_void
lh_loader_backend_set_release_cb(lh_loader_backend_t *self, lh_loader_action_cb callback)
{
    lh_assert_runtime_ref(self);
    self->release = callback;
}

lh_void
lh_loader_backend_init(lh_loader_backend_t *self, lh_loader_state_cb state,
                       lh_loader_prepare_cb prepare, lh_loader_action_cb activate,
                       lh_loader_action_cb deactivate, lh_loader_action_cb release)
{
    lh_loader_backend_set_state_cb(self, state);
    lh_loader_backend_set_prepare_cb(self, prepare);
    lh_loader_backend_set_activate_cb(self, activate);
    lh_loader_backend_set_deactivate_cb(self, deactivate);
    lh_loader_backend_set_release_cb(self, release);
}

lh_bool_t
lh_loader_backend_is_valid(const lh_loader_backend_t *self)
{
    return lh_null_ne(self) && lh_null_ne(lh_loader_backend_get_state_cb(self)) &&
           lh_null_ne(lh_loader_backend_get_prepare_cb(self)) &&
           lh_null_ne(lh_loader_backend_get_release_cb(self)) &&
           lh_null_eq(lh_loader_backend_get_activate_cb(self)) ==
               lh_null_eq(lh_loader_backend_get_deactivate_cb(self));
}
