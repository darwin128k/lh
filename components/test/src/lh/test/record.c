#include <lh/test/record.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/char/map.h>

lh_void
lh_test_record_init(lh_test_record_t *self, lh_char_t *text, lh_usize_t capacity)
{
    lh_assert_runtime_ref(self);
    self->text = text;
    self->capacity = capacity;
    self->writes = 0u;
    self->broken = lh_bool_false;
    lh_io_writer_init(&self->writer, lh_test_record_write, self);
    lh_test_record_clear(self);
}

lh_io_writer_t *
lh_test_record_get_writer(lh_test_record_t *self)
{
    lh_assert_runtime_ref(self);
    return &self->writer;
}

lh_str_cptr
lh_test_record_get_text(const lh_test_record_t *self)
{
    lh_assert_runtime_ref(self);
    return self->text;
}

lh_usize_t
lh_test_record_get_size(const lh_test_record_t *self)
{
    lh_assert_runtime_ref(self);
    return self->size;
}

lh_usize_t
lh_test_record_get_writes(const lh_test_record_t *self)
{
    lh_assert_runtime_ref(self);
    return self->writes;
}

lh_void
lh_test_record_set_broken(lh_test_record_t *self, lh_bool_t broken)
{
    lh_assert_runtime_ref(self);
    self->broken = broken;
}

lh_void
lh_test_record_clear(lh_test_record_t *self)
{
    lh_assert_runtime_ref(self);
    self->size = 0u;
    self->text[0] = lh_char_map_nul;
}

lh_ssize_t
lh_test_record_write(lh_self_ptr self, const lh_ptr buf, lh_usize_t size)
{
    lh_test_record_t *record = self;
    const lh_char_t *bytes = buf;

    ++record->writes;
    if (record->broken || size >= record->capacity - record->size)
    {
        return LH_IO_ERROR;
    }
    /* Written out, as in value.c: the bricks that copy are tested with this. */
    for (lh_usize_t i = 0u; i < size; ++i)
    {
        record->text[record->size + i] = bytes[i];
    }
    record->size += size;
    record->text[record->size] = lh_char_map_nul;
    return (lh_ssize_t)size;
}

lh_bool_t
lh_test_record_check_at(lh_test_t *test, lh_test_record_t *self, lh_str_cptr text, lh_str_cptr file,
                        lh_uint_t line, lh_str_cptr expression)
{
    const lh_bool_t holds = lh_test_compare_at(
        test, lh_test_relation_eq,
        lh_test_value_from_bytes(lh_test_record_get_text(self), lh_test_record_get_size(self)),
        lh_test_value_from_bytes(text, lh_test_text_get_size(text)), file, line, expression);

    lh_test_record_clear(self);
    return holds;
}
