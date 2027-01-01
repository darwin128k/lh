#include <lh/core/library/fallback.h>
#include <lh/core/runtime/writer.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/thread.h>

lh_ssize_t
test_write(lh_self_ptr self, const lh_ptr buf, lh_usize_t size)
{
    (lh_void) self;
    (lh_void) buf;
    return (lh_ssize_t)size;
}

lh_void
look_up_write_cb(lh_ptr context)
{
    lh_io_writer_write_cb *seen = context;

    *seen = lh_io_writer_get_write_cb(lh_runtime_writer_get_mut());
}

/* The write callback a fresh thread finds in its own slot. */
lh_io_writer_write_cb
write_cb_on_new_thread(lh_void)
{
    lh_io_writer_write_cb seen = lh_null;

    lh_test_thread_run(look_up_write_cb, &seen);
    return seen;
}

/* One object for the whole program: a change on one thread is seen on all. */
lh_void
runtime_writer_get_is_the_same_object_read_only(lh_test_t *test)
{
    lh_test_check_eq(test, lh_runtime_writer_get(), lh_runtime_writer_get_mut());
}

lh_void
runtime_writer_is_one_slot_for_every_thread(lh_test_t *test)
{
    lh_io_writer_t saved;
    lh_io_writer_assign(&saved, lh_runtime_writer_get());
    lh_io_writer_init(lh_runtime_writer_get_mut(), test_write, lh_null);
    lh_test_check_eq(test, write_cb_on_new_thread(), test_write);
    lh_io_writer_assign(lh_runtime_writer_get_mut(), &saved);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(runtime_writer_get, is_the_same_object_read_only),
    lh_test_entry_of(runtime_writer, is_one_slot_for_every_thread),
};

const lh_test_list_t lh_core_runtime_writer_tests = lh_test_list_initializer(entries);
