/**
 * @file main.c
 * @brief The runner of every test program.
 *
 * It is a host like any other: the core starts with every runtime slot empty, and the runner
 * fills them over the C library before any test runs, so every thread a test starts sees
 * them too. The tests are lists (`lh/test/list.h`) that CMake collects from the sources.
 */

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <lh/config.h>
#include <lh/core/atomic/option.h>
#include <lh/core/critical/initializer.h>
#include <lh/core/memory/allocator/initializer.h>
#include <lh/core/runtime/allocator.h>
#include <lh/core/runtime/critical.h>
#include <lh/core/runtime/logger.h>
#include <lh/core/runtime/terminate.h>
#include <lh/core/runtime/terminate/handler/initializer.h>
#include <lh/core/runtime/writer.h>
#include <lh/core/str/format/text.h>
#include <lh/test/death.h>
#include <lh/test/death/child.h>
#include <lh/test/lists.h>
#include <lh/test/lock.h>
#include <lh/test/main.h>

#if LH_TEST_HAS_OS
#    include <lh/os/rail/base.h>
#    include <lh/rail/runtime/base.h>
#endif

/** The option of a program started as a child; the number of a check follows. */
#define RUNNER_DEATH_OPTION "--death="

lh_ptr
runner_alloc(lh_self_ptr self, lh_usize_t size)
{
    (lh_void) self;
    return malloc(size);
}

lh_void
runner_dealloc(lh_self_ptr self, lh_ptr ptr)
{
    (lh_void) self;
    free(ptr);
}

lh_ptr
runner_realloc(lh_self_ptr self, lh_ptr ptr, lh_usize_t old_size, lh_usize_t new_size)
{
    (lh_void) self;
    (lh_void) old_size;
    return realloc(ptr, new_size);
}

lh_ssize_t
runner_write(lh_self_ptr self, const lh_ptr buf, lh_usize_t size)
{
    const lh_char_t *bytes = buf;
    const size_t written = fwrite(bytes, 1u, size, stdout);

    (lh_void) self;
    /* A test may end the process: the lines so far have to be out. */
    if (size != 0u && bytes[size - 1u] == '\n')
    {
        fflush(stdout);
    }
    return (lh_ssize_t)written;
}

/* One record, one line on stderr; the death tests match the failed-check report there. */
lh_ssize_t
runner_log(lh_self_ptr self, lh_logger_level_t level, lh_str_cptr fmt, va_list args)
{
    lh_char_t line[1024];
    const lh_usize_t n = lh_str_ptr_format_text_v(line, sizeof(line) - 1u, fmt, args);

    (lh_void) self;
    (lh_void) level;
    fwrite(n != 0u ? line : fmt, 1u, n != 0u ? n : strlen(fmt), stderr);
    fputc('\n', stderr);
    fflush(stderr);
    return (lh_ssize_t)(n + 1u);
}

lh_void
runner_abort(lh_self_ptr self)
{
    (lh_void) self;
    abort();
}

lh_usize_t
runner_critical_enter(lh_void)
{
    lh_test_lock_enter();
    return 0u;
}

lh_void
runner_critical_leave(lh_usize_t state)
{
    (lh_void) state;
    lh_test_lock_leave();
}

/* Copied into the runtime slots before any test runs. */
static const lh_memory_allocator_t runner_allocator =
    lh_memory_allocator_initializer_with_realloc(runner_alloc, runner_dealloc, runner_realloc);

static const lh_io_writer_t runner_writer = {runner_write, lh_null};

static const lh_logger_t runner_logger = {lh_logger_level_flags_all,
                                          runner_log,
                                          runner_log,
                                          runner_log,
                                          runner_log,
                                          runner_log,
                                          runner_log,
                                          runner_log,
                                          runner_log,
                                          lh_null};

static const lh_runtime_terminate_handler_t runner_terminate =
    lh_runtime_terminate_handler_initializer(runner_abort, lh_null);

#if LH_LIBRARY_OPTION_ATOMIC == LH_ATOMIC_CRITICAL
static const lh_critical_t runner_critical =
    lh_critical_initializer(runner_critical_enter, runner_critical_leave);
#endif

int
main(int argc, char **argv)
{
    lh_io_writer_t writer = runner_writer;

    lh_test_death_child_prepare();
    lh_test_lock_init();
    lh_memory_allocator_assign(lh_runtime_allocator_get_mut(), &runner_allocator);
    lh_io_writer_assign(lh_runtime_writer_get_mut(), &runner_writer);
    lh_logger_assign(lh_runtime_logger_get_mut(), &runner_logger);
    lh_runtime_terminate_handler_assign(lh_runtime_terminate_get_mut(), &runner_terminate);
#if LH_LIBRARY_OPTION_ATOMIC == LH_ATOMIC_CRITICAL
    /* The atomics run in the slot's section: the tests start threads. */
    lh_critical_assign(lh_runtime_critical_get_mut(), &runner_critical);
#endif
#if LH_TEST_HAS_OS
    /* rail runs on the OS here; a build without the OS, or a core linked against
       one part of the library, has no such slot to fill. */
    lh_rail_base_assign(lh_rail_runtime_base_get_mut(), lh_os_rail_base_get());
#endif
    if (argc == 3 && strncmp(argv[1], RUNNER_DEATH_OPTION, strlen(RUNNER_DEATH_OPTION)) == 0)
    {
        char *arguments[] = {argv[0], argv[2]};

        lh_test_death_set_child(
            (lh_uint_t)strtoul(argv[1] + strlen(RUNNER_DEATH_OPTION), NULL, 10));
        (lh_void) lh_test_main_lists(2, arguments, lh_test_lists, lh_test_lists_count, &writer);
        /* The statement that should have died was not even reached. */
        return 0;
    }
    return lh_test_main_lists(argc, argv, lh_test_lists, lh_test_lists_count, &writer);
}
