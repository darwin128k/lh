#include <lh/test/list.h>

#include <lh/core/assert/runtime.h>

lh_usize_t
lh_test_list_get_count(const lh_test_list_t *self)
{
    lh_assert_runtime_ref(self);
    return self->count;
}

const lh_test_entry_t *
lh_test_list_get_entry(const lh_test_list_t *self, lh_usize_t index)
{
    lh_assert_runtime_ref(self);
    return &self->entries[index];
}
