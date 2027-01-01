/**
 * @file logger.c
 * @brief The runtime logger: one instance library code writes to, reconfigured by the app.
 */

#include <stdarg.h>

#include <lh/config.h>
#include <lh/core/library/option.h>
#include <lh/core/runtime/logger.h>
#include <lh/core/str/format/text.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>
#include <lh/test/thread.h>

struct capture
{
    lh_test_string_t text;
    lh_logger_level_t level;
    int calls;
};

typedef struct capture capture_t;

lh_void
capture_init(capture_t *self)
{
    const capture_t zero = {0};

    *self = zero;
}

lh_ssize_t
capture_emit(lh_self_ptr self, lh_logger_level_t level, lh_str_cptr fmt, va_list args)
{
    capture_t *c = (capture_t *)self;
    char line[256];
    const lh_usize_t n = lh_str_ptr_format_text_v(line, sizeof(line), fmt, args);

    c->text = lh_test_string_from_bytes(line, n);
    c->level = level;
    ++c->calls;
    return (lh_ssize_t)n;
}

/* Puts the runtime logger back however a test leaves it. */
struct keep_runtime_logger
{
    lh_logger_t saved;
};

typedef struct keep_runtime_logger keep_runtime_logger_t;

lh_void
keep_runtime_logger_init(keep_runtime_logger_t *self)
{
    const keep_runtime_logger_t zero = {0};

    *self = zero;

    lh_logger_assign(&self->saved, lh_runtime_logger_get());
}

lh_void
keep_runtime_logger_deinit(keep_runtime_logger_t *self)
{
    lh_logger_assign(lh_runtime_logger_get_mut(), &self->saved);
}

lh_void
runtime_logger_is_one_instance(lh_test_t *test)
{
    lh_test_require_ne(test, lh_runtime_logger_get_mut(), lh_null);
    lh_test_check_eq(test, lh_runtime_logger_get_mut(), lh_runtime_logger_get_mut());
}

/* The core starts empty; the runner (test/src/lh/test/main.c) installed its logger. */
lh_void
runtime_logger_the_runner_installed_its_logger(lh_test_t *test)
{
    lh_test_check_eq(test, lh_logger_get_flags(lh_runtime_logger_get()),
                     (lh_logger_level_flags_t)lh_logger_level_flags_all);
    lh_test_check_eq(test, lh_logger_get_flags(lh_runtime_logger_get()),
                     (lh_logger_level_flags_t)lh_logger_level_flags_all);
    for (lh_logger_level_t level = lh_logger_level_emergency; level <= lh_logger_level_debug;
         ++level)
    {
        lh_test_at(test, (int)level);
        lh_test_check_ne(test, lh_logger_get_emit_cb(lh_runtime_logger_get(), level), lh_null);
    }
}

lh_void
runtime_logger_an_installed_sink_gets_the_records(lh_test_t *test)
{
    keep_runtime_logger_t keep;

    keep_runtime_logger_init(&keep);
    /* Declared after `keep`: the runtime logger points at `c` until `keep` puts it back. */
    capture_t c;

    capture_init(&c);

    lh_logger_init(lh_runtime_logger_get_mut(), lh_logger_level_flags_all, capture_emit, &c);
    lh_logger_info(lh_runtime_logger_get_mut(), "listening on %u", (lh_uint_t)8765u);
    lh_test_check_eq(test, c.calls, 1);
    lh_test_check_eq(test, c.level, (lh_logger_level_t)lh_logger_level_info);
    lh_test_check_string_eq(test, c.text, "listening on 8765");

    lh_logger_init(lh_runtime_logger_get_mut(), lh_logger_level_flags_error, capture_emit, &c);
    lh_logger_info(lh_runtime_logger_get_mut(), "filtered");
    lh_test_check_eq(test, c.calls, 1);
    keep_runtime_logger_deinit(&keep);
}

lh_void
look_up_info_cb(lh_ptr context)
{
    lh_logger_emit_cb *seen = context;

    *seen = lh_logger_get_emit_cb(lh_runtime_logger_get_mut(), lh_logger_level_info);
}

/* The info slot a fresh thread finds in its own logger. */
lh_logger_emit_cb
info_cb_on_new_thread(lh_void)
{
    lh_logger_emit_cb seen = lh_null;

    lh_test_thread_run(look_up_info_cb, &seen);
    return seen;
}

/* One object for the whole program: a change on one thread is seen on all. */
lh_void
runtime_logger_is_one_slot_for_every_thread(lh_test_t *test)
{
    keep_runtime_logger_t keep;

    keep_runtime_logger_init(&keep);
    /* Declared after `keep`: the runtime logger points at `c` until `keep` puts it back. */
    capture_t c;

    capture_init(&c);

    lh_logger_init(lh_runtime_logger_get_mut(), lh_logger_level_flags_all, capture_emit, &c);
    lh_test_check_eq(test, info_cb_on_new_thread(), capture_emit);
    keep_runtime_logger_deinit(&keep);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(runtime_logger, is_one_instance),
    lh_test_entry_of(runtime_logger, the_runner_installed_its_logger),
    lh_test_entry_of(runtime_logger, an_installed_sink_gets_the_records),
    lh_test_entry_of(runtime_logger, is_one_slot_for_every_thread),
};

const lh_test_list_t lh_core_runtime_logger_tests = lh_test_list_initializer(entries);
