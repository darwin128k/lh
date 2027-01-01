#include <lh/core/cpu/cache.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
cpu_cache_l3_size_is_zero_or_plausible(lh_test_t *test)
{
    // 0 means "unknown". Anything else must look like a real L3: at least
    // 256KB, at most 1GB, and a whole number of 64-byte lines — a misdecoded
    // CPUID field lands far outside that.
    const lh_usize_t size = lh_cpu_cache_get_l3_size();
    if (size != 0U)
    {
        lh_test_check_ge(test, size, (lh_usize_t)(256U * 1024U));
        lh_test_check_le(test, size, (lh_usize_t)1024U * 1024U * 1024U);
        lh_test_check_eq(test, size % 64U, 0U);
    }
}

lh_void
cpu_cache_l3_size_is_stable(lh_test_t *test)
{
    lh_test_check_eq(test, lh_cpu_cache_get_l3_size(), lh_cpu_cache_get_l3_size());
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(cpu_cache, l3_size_is_zero_or_plausible),
    lh_test_entry_of(cpu_cache, l3_size_is_stable),
};

const lh_test_list_t lh_core_cpu_cache_tests = lh_test_list_initializer(entries);
