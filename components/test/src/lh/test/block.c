#include <lh/test/block.h>

#include <lh/core/assert/runtime.h>

lh_test_block_t
lh_test_block_from(const lh_void *begin, lh_usize_t size)
{
    lh_test_block_t block;

    lh_test_block_clear(&block);
    lh_test_block_append(&block, begin, size);
    return block;
}

lh_test_block_t
lh_test_block_from_byte(lh_byte_t value, lh_usize_t count)
{
    lh_test_block_t block;

    lh_test_block_clear(&block);
    for (lh_usize_t i = 0u; i < count && !block.cut; ++i)
    {
        lh_test_block_append_byte(&block, value);
    }
    return block;
}

lh_memory_view_t
lh_test_block_get_view(const lh_test_block_t *self)
{
    lh_memory_view_t view;

    lh_assert_runtime_ref(self);
    lh_memory_view_init(&view, self->data, self->size);
    return view;
}

lh_void
lh_test_block_clear(lh_test_block_t *self)
{
    lh_assert_runtime_ref(self);
    self->size = 0u;
    self->cut = lh_bool_false;
}

lh_void
lh_test_block_resize(lh_test_block_t *self, lh_usize_t size)
{
    lh_assert_runtime_ref(self);
    if (size < self->size)
    {
        self->size = size;
    }
    while (self->size < size && !self->cut)
    {
        lh_test_block_append_byte(self, 0u);
    }
}

lh_void
lh_test_block_append(lh_test_block_t *self, const lh_void *begin, lh_usize_t size)
{
    const lh_byte_t *bytes = begin;

    for (lh_usize_t i = 0u; i < size; ++i)
    {
        lh_test_block_append_byte(self, bytes[i]);
    }
}

lh_void
lh_test_block_append_byte(lh_test_block_t *self, lh_byte_t value)
{
    lh_assert_runtime_ref(self);
    if (self->size >= LH_TEST_BLOCK_CAPACITY)
    {
        self->cut = lh_bool_true;
        return;
    }
    self->data[self->size] = value;
    ++self->size;
}

lh_bool_t
lh_test_block_check_at(lh_test_t *test, lh_test_block_t left, lh_test_block_t right,
                       lh_str_cptr file, lh_uint_t line, lh_str_cptr expression)
{
    const lh_bool_t whole =
        lh_test_check_at(test, !left.cut && !right.cut ? lh_bool_true : lh_bool_false, file, line,
                         "the blocks fit in LH_TEST_BLOCK_CAPACITY");

    return lh_test_compare_at(
               test, lh_test_relation_eq, lh_test_value_from_bytes(left.data, left.size),
               lh_test_value_from_bytes(right.data, right.size), file, line, expression) &&
           whole;
}
