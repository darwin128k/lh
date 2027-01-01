#include <lh/test/entry.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/char/map.h>
#include <lh/core/util/str/ptr.h>

lh_str_cptr
lh_test_entry_get_suite(const lh_test_entry_t *self)
{
    lh_assert_runtime_ref(self);
    return self->suite;
}

lh_str_cptr
lh_test_entry_get_name(const lh_test_entry_t *self)
{
    lh_assert_runtime_ref(self);
    return self->name;
}

lh_test_fn *
lh_test_entry_get_fn(const lh_test_entry_t *self)
{
    lh_assert_runtime_ref(self);
    return self->fn;
}

lh_char_t
lh_test_entry_get_char(const lh_test_entry_t *self, lh_usize_t index)
{
    lh_str_cptr suite = lh_test_entry_get_suite(self);
    const lh_usize_t length = lh_str_ptr_len(suite);

    if (index < length)
    {
        return suite[index];
    }
    return index == length ? lh_char_map_period : lh_test_entry_get_name(self)[index - length - 1u];
}
