/**
 * @file invalid.c
 * @brief Retain LH's checked null-pointer diagnostic for assembly entry points.
 * No valid operation invokes this function.
 */

#include <lh/core/assert.h>
#include <lh/core/ptr.h>

/**
 * @brief Report a violated non-null pointer precondition.
 * @param ptr Invalid pointer supplied by an assembly entry.
 * @return Null when assertions are disabled; the invalid call has no contract.
 */
lh_ptr
lh_memory_std_backend_invalid(lh_ptr ptr)
{
    lh_assert_runtime_ref(ptr);
    (void)ptr;
    return lh_null;
}
