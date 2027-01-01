#include <string.h>

#include <lh/core/io/reader.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

struct memory_source
{
    const char *data;
    lh_usize_t size;
    lh_usize_t pos;
};

typedef struct memory_source memory_source_t;

lh_ssize_t
memory_source_read(lh_self_ptr self, lh_ptr buf, lh_usize_t size)
{
    memory_source_t *src = (memory_source_t *)self;
    lh_usize_t remaining = src->size - src->pos;
    lh_usize_t to_copy = size < remaining ? size : remaining;
    memcpy(buf, src->data + src->pos, to_copy);
    src->pos += to_copy;
    return (lh_ssize_t)to_copy;
}

lh_ssize_t
read_pending(lh_self_ptr self, lh_ptr buf, lh_usize_t size)
{
    (lh_void) self;
    (lh_void) buf;
    (lh_void) size;
    return LH_IO_PENDING;
}

lh_ssize_t
read_error(lh_self_ptr self, lh_ptr buf, lh_usize_t size)
{
    (lh_void) self;
    (lh_void) buf;
    (lh_void) size;
    return LH_IO_ERROR;
}

lh_void
io_reader_set_roundtrip_via_getters(lh_test_t *test)
{
    memory_source_t src = {"hello", 5, 0};
    lh_io_reader_t reader = {0};
    lh_io_reader_set(&reader, &memory_source_read, &src);

    lh_test_check_eq(test, lh_io_reader_get_read_cb(&reader), &memory_source_read);
    lh_test_check_eq(test, lh_io_reader_get_context(&reader), (lh_ptr)&src);
}

lh_void
io_reader_read_reads_full_buffer(lh_test_t *test)
{
    memory_source_t src = {"hello", 5, 0};
    lh_io_reader_t reader = {0};
    lh_io_reader_init(&reader, &memory_source_read, &src);

    char buf[16] = {0};
    lh_ssize_t n = lh_io_reader_read(&reader, buf, sizeof(buf));
    lh_test_require_eq(test, n, 5);
    lh_test_check_chars_eq(test, buf, (size_t)n, "hello");
}

lh_void
io_reader_read_reads_in_chunks(lh_test_t *test)
{
    memory_source_t src = {"hello", 5, 0};
    lh_io_reader_t reader = {0};
    lh_io_reader_init(&reader, &memory_source_read, &src);

    char buf[2] = {0};
    lh_test_check_eq(test, lh_io_reader_read(&reader, buf, 2), 2);
    lh_test_check_chars_eq(test, buf, 2, "he");
    lh_test_check_eq(test, lh_io_reader_read(&reader, buf, 2), 2);
    lh_test_check_chars_eq(test, buf, 2, "ll");
    lh_test_check_eq(test, lh_io_reader_read(&reader, buf, 2), 1);
    lh_test_check_eq(test, buf[0], 'o');
    lh_test_check_eq(test, lh_io_reader_read(&reader, buf, 2), 0); /* end of stream */
}

lh_void
io_reader_drain_discards_until_end_and_preserves_errors(lh_test_t *test)
{
    memory_source_t src = {"hello", 5, 0};
    lh_io_reader_t reader = {0};
    lh_io_reader_init(&reader, &memory_source_read, &src);
    char scratch[2];
    lh_test_check_eq(test, lh_io_reader_drain(&reader, scratch, sizeof(scratch)), 0);
    lh_test_check_eq(test, src.pos, 5u);
    lh_io_reader_init(&reader, read_pending, lh_null);
    lh_test_check_eq(test, lh_io_reader_drain(&reader, scratch, sizeof(scratch)), LH_IO_PENDING);
    lh_io_reader_init(&reader, read_error, lh_null);
    lh_test_check_eq(test, lh_io_reader_drain(&reader, scratch, sizeof(scratch)), LH_IO_ERROR);
}

lh_void
io_reader_deinit_clears_callback_and_context(lh_test_t *test)
{
    memory_source_t src = {"hi", 2, 0};
    lh_io_reader_t reader = {0};
    lh_io_reader_init(&reader, &memory_source_read, &src);
    lh_io_reader_deinit(&reader);

    lh_test_check_eq(test, lh_io_reader_get_read_cb(&reader), lh_null);
    lh_test_check_eq(test, lh_io_reader_get_context(&reader), lh_null);
}

lh_void
io_reader_assign_copies_callback_and_context(lh_test_t *test)
{
    memory_source_t src = {"abc", 3, 0};
    lh_io_reader_t a = {0};
    lh_io_reader_t b = {0};
    lh_io_reader_init(&a, &memory_source_read, &src);
    lh_io_reader_assign(&b, &a);

    char buf[8] = {0};
    lh_ssize_t n = lh_io_reader_read(&b, buf, sizeof(buf));
    lh_test_require_eq(test, n, 3);
    lh_test_check_chars_eq(test, buf, (size_t)n, "abc");
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(io_reader_set, roundtrip_via_getters),
    lh_test_entry_of(io_reader_read, reads_full_buffer),
    lh_test_entry_of(io_reader_read, reads_in_chunks),
    lh_test_entry_of(io_reader_drain, discards_until_end_and_preserves_errors),
    lh_test_entry_of(io_reader_deinit, clears_callback_and_context),
    lh_test_entry_of(io_reader_assign, copies_callback_and_context),
};

const lh_test_list_t lh_core_io_reader_tests = lh_test_list_initializer(entries);
