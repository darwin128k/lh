#include <lh/core/null.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

// What this pins is the compiler's, not a value. C++ has no implicit conversion
// from `void *` to any pointer type, and a zero typed as `void *` is not a null
// pointer constant there either, so the C spelling of `lh_null` (::LH_PTR_T_MIN)
// reaches both declarations below only through a cast - measured on this
// toolchain, every `-std` from c++11 to c++23: `invalid conversion from 'void*'
// to 'int (*)(int)'`. That is why the allocator initializers carried a
// reinterpret_cast on every callback argument, and why 27 tests had to spell
// `reinterpret_cast<T *>(lh_null)` where they now write `lh_null`. The values
// are trivially null either way; the compiler is what this test holds.
lh_void
util_null_initializes_a_function_pointer_without_a_cast(lh_test_t *test)
{
    int (*fn)(int) = lh_null;
    lh_test_check(test, lh_null_eq(fn));
}

lh_void
util_null_initializes_typed_object_pointers_without_a_cast(lh_test_t *test)
{
    lh_ptr anything = lh_null;
    const lh_byte_t *bytes = lh_null;
    lh_test_check(test, lh_null_eq(anything));
    lh_test_check(test, lh_null_eq(bytes));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(util_null, initializes_a_function_pointer_without_a_cast),
    lh_test_entry_of(util_null, initializes_typed_object_pointers_without_a_cast),
};

const lh_test_list_t lh_core_util_null_tests = lh_test_list_initializer(entries);
