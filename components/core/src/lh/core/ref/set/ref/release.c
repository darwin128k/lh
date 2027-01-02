/**
 * @file release.c
 * @brief Checked reference release.
 */

#include <lh/core/ref/set/ref.h>
#include <lh/core/assert/runtime.h>

lh_void
lh_ref_set_ref_release(lh_ref_set_ref_t *self)
{
    lh_runtime_check_if(!lh_ref_set_ref_try_release(self), lh_runtime_error_code_not_accepted);
}
