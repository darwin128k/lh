#include <lh/core/library/fallback.h>
#include <lh/core/memory/allocator/initializer.h>
#include <lh/core/runtime/allocator.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/thread.h>

lh_ptr
test_alloc(lh_self_ptr self, lh_usize_t size)
{
    (lh_void) self;
    (lh_void) size;
    return lh_null;
}

lh_void
test_dealloc(lh_self_ptr self, lh_ptr ptr)
{
    (lh_void) self;
    (lh_void) ptr;
}

lh_void
look_up_alloc_cb(lh_ptr context)
{
    lh_memory_allocator_alloc_cb *seen = context;

    *seen = lh_memory_allocator_get_alloc_cb(lh_runtime_allocator_get_mut());
}

/* The alloc callback a fresh thread finds in its own slot. */
lh_memory_allocator_alloc_cb
alloc_cb_on_new_thread(lh_void)
{
    lh_memory_allocator_alloc_cb seen = lh_null;

    lh_test_thread_run(look_up_alloc_cb, &seen);
    return seen;
}

/* One object for the whole program: a change on one thread is seen on all. */
lh_void
runtime_allocator_get_is_the_same_object_read_only(lh_test_t *test)
{
    lh_test_check_eq(test, lh_runtime_allocator_get(), lh_runtime_allocator_get_mut());
}

lh_void
runtime_allocator_is_one_slot_for_every_thread(lh_test_t *test)
{
    lh_memory_allocator_t saved;
    lh_memory_allocator_assign(&saved, lh_runtime_allocator_get());
    lh_memory_allocator_init(lh_runtime_allocator_get_mut(), test_alloc, test_dealloc);
    lh_test_check_eq(test, alloc_cb_on_new_thread(), test_alloc);
    lh_memory_allocator_assign(lh_runtime_allocator_get_mut(), &saved);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(runtime_allocator_get, is_the_same_object_read_only),
    lh_test_entry_of(runtime_allocator, is_one_slot_for_every_thread),
};

const lh_test_list_t lh_core_runtime_allocator_tests = lh_test_list_initializer(entries);
