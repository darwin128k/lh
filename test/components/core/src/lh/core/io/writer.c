#include <string.h>

#include <lh/core/io/writer.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

struct memory_sink
{
    char data[64];
    lh_usize_t size;
};

typedef struct memory_sink memory_sink_t;

lh_ssize_t
memory_sink_write(lh_self_ptr self, const lh_ptr buf, lh_usize_t size)
{
    memory_sink_t *sink = (memory_sink_t *)self;
    memcpy(sink->data + sink->size, buf, size);
    sink->size += size;
    return (lh_ssize_t)size;
}

lh_void
io_writer_set_roundtrip_via_getters(lh_test_t *test)
{
    memory_sink_t sink = {0};
    lh_io_writer_t writer = {0};
    lh_io_writer_set(&writer, &memory_sink_write, &sink);

    lh_test_check_eq(test, lh_io_writer_get_write_cb(&writer), &memory_sink_write);
    lh_test_check_eq(test, lh_io_writer_get_context(&writer), (lh_ptr)&sink);
}

lh_void
io_writer_write_writes_full_buffer(lh_test_t *test)
{
    memory_sink_t sink = {0};
    lh_io_writer_t writer = {0};
    lh_io_writer_init(&writer, &memory_sink_write, &sink);

    lh_ssize_t n = lh_io_writer_write(&writer, "hello", 5);
    lh_test_require_eq(test, n, 5);
    lh_test_check_chars_eq(test, sink.data, sink.size, "hello");
}

lh_void
io_writer_write_writes_in_multiple_calls(lh_test_t *test)
{
    memory_sink_t sink = {0};
    lh_io_writer_t writer = {0};
    lh_io_writer_init(&writer, &memory_sink_write, &sink);

    lh_io_writer_write(&writer, "foo", 3);
    lh_io_writer_write(&writer, "bar", 3);
    lh_test_check_chars_eq(test, sink.data, sink.size, "foobar");
}

lh_void
io_writer_deinit_clears_callback_and_context(lh_test_t *test)
{
    memory_sink_t sink = {0};
    lh_io_writer_t writer = {0};
    lh_io_writer_init(&writer, &memory_sink_write, &sink);
    lh_io_writer_deinit(&writer);

    lh_test_check_eq(test, lh_io_writer_get_write_cb(&writer), lh_null);
    lh_test_check_eq(test, lh_io_writer_get_context(&writer), lh_null);
}

lh_ssize_t
memory_sink_write_at_most_two(lh_self_ptr self, const lh_ptr buf, lh_usize_t size)
{
    memory_sink_t *sink = (memory_sink_t *)self;
    const lh_usize_t n = size > 2U ? 2U : size;

    memcpy(sink->data + sink->size, buf, n);
    sink->size += n;
    return (lh_ssize_t)n;
}

lh_void
io_writer_write_all_repeats_until_the_buffer_is_gone(lh_test_t *test)
{
    memory_sink_t sink = {0};
    lh_io_writer_t writer = {0};
    lh_io_writer_init(&writer, &memory_sink_write_at_most_two, &sink);

    lh_test_check_eq(test, lh_io_writer_write_all(&writer, "abcdef", 6), lh_bool_true);
    lh_test_check_chars_eq(test, sink.data, sink.size, "abcdef");
}

lh_void
io_writer_assign_copies_callback_and_context(lh_test_t *test)
{
    memory_sink_t sink = {0};
    lh_io_writer_t a = {0};
    lh_io_writer_t b = {0};
    lh_io_writer_init(&a, &memory_sink_write, &sink);
    lh_io_writer_assign(&b, &a);

    lh_io_writer_write(&b, "xyz", 3);
    lh_test_check_chars_eq(test, sink.data, sink.size, "xyz");
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(io_writer_set, roundtrip_via_getters),
    lh_test_entry_of(io_writer_write, writes_full_buffer),
    lh_test_entry_of(io_writer_write, writes_in_multiple_calls),
    lh_test_entry_of(io_writer_deinit, clears_callback_and_context),
    lh_test_entry_of(io_writer_write_all, repeats_until_the_buffer_is_gone),
    lh_test_entry_of(io_writer_assign, copies_callback_and_context),
};

const lh_test_list_t lh_core_io_writer_tests = lh_test_list_initializer(entries);
