/**
 * @file acquire.c
 * @brief Checked reference acquisition.
 */

#include <lh/core/ref/set.h>
#include <lh/core/assert/runtime.h>

lh_void
lh_ref_set_acquire(lh_ref_set_t *self, const lh_ptr key, lh_ref_set_ref_t *ref)
{
    lh_runtime_check_if(!lh_ref_set_try_acquire(self, key, ref),
                        lh_runtime_error_code_not_accepted);
}
