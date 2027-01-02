/**
 * @file checked.c
 * @brief Checked lifecycle wrappers, separately linked from the fallible core.
 */

#include <lh/core/loader.h>
#include <lh/core/assert/runtime.h>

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
