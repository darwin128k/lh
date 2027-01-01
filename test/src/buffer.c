#include <lh/test/buffer.h>

#include <lh/core/null.h>

#include <stdlib.h>
#include <string.h>

lh_void
lh_test_buffer_init(lh_test_buffer_t *self, lh_usize_t size, lh_byte_t value)
{
    self->data = lh_null;
    self->size = 0u;
    lh_test_buffer_resize(self, size);
    memset(self->data, value, size);
}

lh_void
lh_test_buffer_init_from(lh_test_buffer_t *self, const lh_void *begin, lh_usize_t size)
{
    lh_test_buffer_init(self, size, 0u);
    if (size != 0u)
    {
        memcpy(self->data, begin, size);
    }
}

lh_void
lh_test_buffer_deinit(lh_test_buffer_t *self)
{
    free(self->data);
    self->data = lh_null;
    self->size = 0u;
}

lh_void
lh_test_buffer_resize(lh_test_buffer_t *self, lh_usize_t size)
{
    /* One byte for nothing: an empty block has an address too. */
    lh_byte_t *data = realloc(self->data, size != 0u ? size : 1u);

    if (data == lh_null)
    {
        abort();
    }
    if (size > self->size)
    {
        memset(data + self->size, 0, size - self->size);
    }
    self->data = data;
    self->size = size;
}

lh_void
lh_test_buffer_append(lh_test_buffer_t *self, const lh_void *begin, lh_usize_t size)
{
    const lh_usize_t old_size = self->size;

    if (size != 0u)
    {
        lh_test_buffer_resize(self, old_size + size);
        memcpy(self->data + old_size, begin, size);
    }
}

lh_void
lh_test_buffer_append_text(lh_test_buffer_t *self, const char *text)
{
    lh_test_buffer_append(self, text, strlen(text));
}

lh_void
lh_test_buffer_append_byte(lh_test_buffer_t *self, lh_byte_t value)
{
    lh_test_buffer_append(self, &value, 1u);
}

lh_bool_t
lh_test_buffer_is_equal(const lh_test_buffer_t *self, const lh_test_buffer_t *other)
{
    return self->size == other->size &&
           (self->size == 0u || memcmp(self->data, other->data, self->size) == 0);
}
