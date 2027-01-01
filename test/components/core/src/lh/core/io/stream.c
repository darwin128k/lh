#include <string.h>

#include <lh/core/io/stream.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

struct loopback_buffer
{
    char data[64];
    lh_usize_t write_pos;
    lh_usize_t read_pos;
};

typedef struct loopback_buffer loopback_buffer_t;

lh_ssize_t
loopback_read(lh_self_ptr self, lh_ptr buf, lh_usize_t size)
{
    loopback_buffer_t *lb = (loopback_buffer_t *)self;
    lh_usize_t available = lb->write_pos - lb->read_pos;
    lh_usize_t to_copy = size < available ? size : available;
    memcpy(buf, lb->data + lb->read_pos, to_copy);
    lb->read_pos += to_copy;
    return (lh_ssize_t)to_copy;
}

lh_ssize_t
loopback_write(lh_self_ptr self, const lh_ptr buf, lh_usize_t size)
{
    loopback_buffer_t *lb = (loopback_buffer_t *)self;
    memcpy(lb->data + lb->write_pos, buf, size);
    lb->write_pos += size;
    return (lh_ssize_t)size;
}

lh_void
io_stream_make_roundtrip_via_getters(lh_test_t *test)
{
    loopback_buffer_t lb = {0};
    lh_io_reader_t reader = {0};
    lh_io_writer_t writer = {0};
    lh_io_reader_init(&reader, &loopback_read, &lb);
    lh_io_writer_init(&writer, &loopback_write, &lb);

    lh_io_stream_t stream;

    lh_io_stream_init(lh_addr_of(stream), &reader, &writer);

    lh_io_reader_t got_reader;

    lh_io_stream_get_reader(&stream, lh_addr_of(got_reader));
    lh_io_writer_t got_writer;

    lh_io_stream_get_writer(&stream, lh_addr_of(got_writer));
    lh_test_check_eq(test, lh_io_reader_get_read_cb(&got_reader), &loopback_read);
    lh_test_check_eq(test, lh_io_writer_get_write_cb(&got_writer), &loopback_write);
}

lh_void
io_stream_write_read_roundtrips_through_the_same_stream(lh_test_t *test)
{
    loopback_buffer_t lb = {0};
    lh_io_reader_t reader = {0};
    lh_io_writer_t writer = {0};
    lh_io_reader_init(&reader, &loopback_read, &lb);
    lh_io_writer_init(&writer, &loopback_write, &lb);

    lh_io_stream_t stream;

    lh_io_stream_init(lh_addr_of(stream), &reader, &writer);

    lh_ssize_t written = lh_io_stream_write(&stream, "ping", 4);
    lh_test_require_eq(test, written, 4);

    char buf[8] = {0};
    lh_ssize_t n = lh_io_stream_read(&stream, buf, sizeof(buf));
    lh_test_require_eq(test, n, 4);
    lh_test_check_chars_eq(test, buf, (size_t)n, "ping");
}

lh_void
io_stream_set_reader_replaces_only_reader(lh_test_t *test)
{
    loopback_buffer_t lb = {0};
    lh_io_reader_t reader = {0};
    lh_io_writer_t writer = {0};
    lh_io_reader_init(&reader, &loopback_read, &lb);
    lh_io_writer_init(&writer, &loopback_write, &lb);
    lh_io_stream_t stream;

    lh_io_stream_init(lh_addr_of(stream), &reader, &writer);

    lh_io_reader_t new_reader = {0};
    lh_io_reader_deinit(&new_reader);
    lh_io_stream_set_reader(&stream, &new_reader);

    lh_io_writer_t got_writer;

    lh_io_stream_get_writer(&stream, lh_addr_of(got_writer));
    lh_test_check_eq(test, lh_io_writer_get_write_cb(&got_writer), &loopback_write);

    lh_io_reader_t got_reader;

    lh_io_stream_get_reader(&stream, lh_addr_of(got_reader));
    lh_test_check_eq(test, lh_io_reader_get_read_cb(&got_reader), lh_null);
}

lh_void
io_stream_assign_copies_both_halves(lh_test_t *test)
{
    loopback_buffer_t lb = {0};
    lh_io_reader_t reader = {0};
    lh_io_writer_t writer = {0};
    lh_io_reader_init(&reader, &loopback_read, &lb);
    lh_io_writer_init(&writer, &loopback_write, &lb);
    lh_io_stream_t a;

    lh_io_stream_init(lh_addr_of(a), &reader, &writer);
    lh_io_stream_t b = {0};
    lh_io_stream_assign(&b, &a);

    lh_ssize_t written = lh_io_stream_write(&b, "hi", 2);
    lh_test_require_eq(test, written, 2);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(io_stream_make, roundtrip_via_getters),
    lh_test_entry_of(io_stream_write_read, roundtrips_through_the_same_stream),
    lh_test_entry_of(io_stream_set_reader, replaces_only_reader),
    lh_test_entry_of(io_stream_assign, copies_both_halves),
};

const lh_test_list_t lh_core_io_stream_tests = lh_test_list_initializer(entries);
