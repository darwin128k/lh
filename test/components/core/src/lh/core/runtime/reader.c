#include <lh/core/library/fallback.h>
#include <lh/core/runtime/reader.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/thread.h>

lh_ssize_t
test_read(lh_self_ptr self, lh_ptr buf, lh_usize_t size)
{
    (lh_void) self;
    (lh_void) buf;
    return (lh_ssize_t)size;
}

lh_void
look_up_read_cb(lh_ptr context)
{
    lh_io_reader_read_cb *seen = context;

    *seen = lh_io_reader_get_read_cb(lh_runtime_reader_get_mut());
}

/* The read callback a fresh thread finds in its own slot. */
lh_io_reader_read_cb
read_cb_on_new_thread(lh_void)
{
    lh_io_reader_read_cb seen = lh_null;

    lh_test_thread_run(look_up_read_cb, &seen);
    return seen;
}

/* One object for the whole program: a change on one thread is seen on all. */
lh_void
runtime_reader_get_is_the_same_object_read_only(lh_test_t *test)
{
    lh_test_check_eq(test, lh_runtime_reader_get(), lh_runtime_reader_get_mut());
}

lh_void
runtime_reader_is_one_slot_for_every_thread(lh_test_t *test)
{
    lh_io_reader_t saved;
    lh_io_reader_assign(&saved, lh_runtime_reader_get());
    lh_io_reader_init(lh_runtime_reader_get_mut(), test_read, lh_null);
    lh_test_check_eq(test, read_cb_on_new_thread(), test_read);
    lh_io_reader_assign(lh_runtime_reader_get_mut(), &saved);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(runtime_reader_get, is_the_same_object_read_only),
    lh_test_entry_of(runtime_reader, is_one_slot_for_every_thread),
};

const lh_test_list_t lh_core_runtime_reader_tests = lh_test_list_initializer(entries);
