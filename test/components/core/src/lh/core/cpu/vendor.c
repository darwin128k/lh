#include <lh/core/cpu/vendor.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
cpu_vendor_is_intel_returns_a_valid_bool(lh_test_t *test)
{
    const lh_bool_t result = lh_cpu_vendor_is_intel();
    lh_test_check(test, result == lh_bool_true || result == lh_bool_false);
}

lh_void
cpu_vendor_is_amd_returns_a_valid_bool(lh_test_t *test)
{
    const lh_bool_t result = lh_cpu_vendor_is_amd();
    lh_test_check(test, result == lh_bool_true || result == lh_bool_false);
}

lh_void
cpu_vendor_never_both_intel_and_amd(lh_test_t *test)
{
    // No real CPU identifies as both vendors — this would only trip if one of
    // the two detectors misdecoded the CPUID vendor string.
    lh_test_check(test, !(lh_cpu_vendor_is_intel() && lh_cpu_vendor_is_amd()));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(cpu_vendor, is_intel_returns_a_valid_bool),
    lh_test_entry_of(cpu_vendor, is_amd_returns_a_valid_bool),
    lh_test_entry_of(cpu_vendor, never_both_intel_and_amd),
};

const lh_test_list_t lh_core_cpu_vendor_tests = lh_test_list_initializer(entries);
