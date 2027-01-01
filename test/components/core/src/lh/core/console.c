#include <lh/core/console.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

/* What a handler is given besides the call. */
struct console_fixture
{
    lh_test_t *test;
    lh_console_t registry;
    lh_console_command_t added;
    lh_test_string_t seen;
};

typedef struct console_fixture console_fixture_t;

static int console_owner_a;
static int console_owner_b;

lh_void
console_append(lh_ptr out, const lh_char_t *text)
{
    lh_test_string_append((lh_test_string_t *)out, text);
}

lh_void
console_command_init(lh_console_command_t *self, const char *name, lh_console_cb fn, lh_ptr user)
{
    const lh_console_command_t zero = {0};

    *self = zero;
    lh_console_command_set_name(self, name);
    lh_console_command_set_fn(self, fn);
    lh_console_command_set_user(self, user);
}

lh_void
console_fixture_init(console_fixture_t *self, lh_test_t *test)
{
    self->test = test;
    lh_test_string_clear(&self->seen);
    lh_console_init(&self->registry);
}

lh_console_result_t
console_run(console_fixture_t *self, const char *scope, const char *name)
{
    return lh_console_run(&self->registry, scope, name, 0U, lh_null, lh_null, lh_null, lh_null);
}

lh_bool_t
console_accept(const lh_console_call_t *call, lh_ptr user)
{
    (lh_void) call;
    (lh_void) user;
    return lh_bool_true;
}

lh_bool_t
console_accept_too(const lh_console_call_t *call, lh_ptr user)
{
    /* Not the same code as console_accept: a linker may make one function of two. */
    (lh_void) user;
    return call != lh_null ? lh_bool_true : lh_bool_false;
}

lh_bool_t
console_refuse(const lh_console_call_t *call, lh_ptr user)
{
    (lh_void) call;
    (lh_void) user;
    return lh_bool_false;
}

lh_bool_t
console_note(const lh_console_call_t *call, lh_ptr user)
{
    lh_test_string_t *seen = &((console_fixture_t *)user)->seen;

    lh_test_string_append(seen, lh_console_call_get_scope(call));
    lh_test_string_append(seen, " ");
    lh_test_string_append(seen, lh_console_call_get_name(call));
    lh_test_string_append(seen, " ");
    lh_test_string_append(seen, lh_console_call_get_arg(call, 0));
    lh_test_string_append(seen, " ");
    lh_test_string_append(seen, lh_console_call_get_arg(call, 1));
    lh_test_string_append(seen, "|");
    lh_test_string_append(seen, lh_console_call_get_arg(call, 2));
    lh_test_string_append(seen, "|");
    return lh_bool_true;
}

lh_bool_t
console_say(const lh_console_call_t *call, lh_ptr user)
{
    (lh_void) user;
    lh_console_call_print(call, "one");
    lh_console_call_printf(call, "%s=%d", "two", 2);
    return lh_bool_true;
}

lh_bool_t
console_replace_itself(const lh_console_call_t *call, lh_ptr user)
{
    console_fixture_t *self = (console_fixture_t *)user;
    lh_test_t *test = self->test;

    lh_test_check(test, lh_console_remove(&self->registry, &console_owner_a, "s", "self"));
    lh_test_check_eq(test, lh_console_find(&self->registry, "s", "self"), lh_null);
    lh_test_check_text_eq(test, lh_console_call_get_name(call), "self");
    lh_test_check(test, lh_console_add(&self->registry, &console_owner_a, "s", &self->added));
    return lh_bool_true;
}

lh_bool_t
console_drop_the_other_owner(const lh_console_call_t *call, lh_ptr user)
{
    (lh_void) call;
    lh_console_drop_owner(&((console_fixture_t *)user)->registry, &console_owner_b);
    return lh_bool_true;
}

lh_bool_t
console_run_inner(const lh_console_call_t *call, lh_ptr user)
{
    console_fixture_t *self = (console_fixture_t *)user;
    lh_test_t *test = self->test;

    (lh_void) call;
    lh_test_check_eq(test, console_run(self, "s", "inner"), lh_console_result_done);
    lh_test_check_eq(test, lh_console_get_count(&self->registry), 1U);
    return lh_bool_true;
}

lh_void
console_word_letters_digits_and_marks(lh_test_t *test)
{
    lh_test_check(test, lh_console_is_word("qproto"));
    lh_test_check(test, lh_console_is_word("a-b_c.9"));
    lh_test_check(test, !lh_console_is_word(""));
    lh_test_check(test, !lh_console_is_word(lh_null));
    lh_test_check(test, !lh_console_is_word("a b"));
    lh_test_check(test, !lh_console_is_word("a;"));
}

lh_void
console_run_passes_scope_name_and_arguments(lh_test_t *test)
{
    console_fixture_t self;

    console_fixture_init(&self, test);
    const char *const args[] = {"x", "y"};
    lh_console_command_t command;

    console_command_init(&command, "Info", console_note, &self);

    lh_test_require(test, lh_console_add(&self.registry, &console_owner_a, "QProto", &command));
    lh_test_check_eq(
        test, lh_console_run(&self.registry, "qproto", "info", 2U, args, lh_null, lh_null, lh_null),
        lh_console_result_done);
    lh_test_check_string_eq(test, self.seen, "QProto Info x y||");
    lh_test_check_eq(test, console_run(&self, "qproto", "missing"), lh_console_result_not_found);
    lh_test_check_eq(test, console_run(&self, "other", "info"), lh_console_result_not_found);
    lh_console_deinit(&self.registry);
}

lh_void
console_refused_arguments_report_bad_usage_and_the_command(lh_test_t *test)
{
    console_fixture_t self;

    console_fixture_init(&self, test);
    lh_console_command_t command;

    console_command_init(&command, "kick", console_refuse, &self);
    lh_console_command_set_usage(&command, "<name>");
    lh_console_command_set_help(&command, "Kick a player");
    const lh_console_entry_t *ran = lh_null;

    lh_test_require(test, lh_console_add(&self.registry, &console_owner_a, "game", &command));
    lh_test_check_eq(
        test, lh_console_run(&self.registry, "game", "kick", 0U, lh_null, lh_null, lh_null, &ran),
        lh_console_result_bad_usage);
    lh_test_require_ne(test, ran, lh_null);
    lh_test_check_text_eq(test, lh_str_get_data(lh_console_entry_get_usage(ran)), "<name>");
    lh_test_check_text_eq(test, lh_str_get_data(lh_console_entry_get_help(ran)), "Kick a player");
    lh_console_deinit(&self.registry);
}

lh_void
console_print_and_printf_write_lines_to_the_sink(lh_test_t *test)
{
    console_fixture_t self;

    console_fixture_init(&self, test);
    lh_console_command_t command;

    console_command_init(&command, "say", console_say, &self);
    lh_test_string_t out = {0};

    lh_test_require(test, lh_console_add(&self.registry, &console_owner_a, "s", &command));
    lh_test_check_eq(
        test,
        lh_console_run(&self.registry, "s", "say", 0U, lh_null, console_append, &out, lh_null),
        lh_console_result_done);
    lh_test_check_string_eq(test, out, "one\ntwo=2\n");
    lh_test_check_eq(test, console_run(&self, "s", "say"), lh_console_result_done);
    lh_console_deinit(&self.registry);
}

lh_void
console_add_dedupes_the_same_command_and_refuses_another(lh_test_t *test)
{
    console_fixture_t self;

    console_fixture_init(&self, test);
    lh_console_command_t first;

    console_command_init(&first, "cmd", console_accept, &self);
    lh_console_command_t second;

    console_command_init(&second, "CMD", console_accept_too, &self);

    lh_test_check(test, lh_console_add(&self.registry, &console_owner_a, "s", &first));
    lh_test_check(test, lh_console_add(&self.registry, &console_owner_a, "s", &first));
    lh_test_check(test, !lh_console_add(&self.registry, &console_owner_b, "s", &first));
    lh_test_check(test, !lh_console_add(&self.registry, &console_owner_a, "s", &second));
    lh_test_check_eq(test, lh_console_get_count(&self.registry), 1U);
    lh_console_deinit(&self.registry);
}

lh_void
console_add_refuses_bad_words_and_missing_handler(lh_test_t *test)
{
    console_fixture_t self;

    console_fixture_init(&self, test);
    lh_console_command_t bad_name;

    console_command_init(&bad_name, "a b", console_accept, &self);
    lh_console_command_t no_fn;

    console_command_init(&no_fn, "ok", console_accept, &self);

    lh_console_command_set_fn(&no_fn, lh_null);
    lh_test_check(test, !lh_console_add(&self.registry, &console_owner_a, "s", &bad_name));
    lh_test_check(test, !lh_console_add(&self.registry, &console_owner_a, "s s", &no_fn));
    lh_test_check(test, !lh_console_add(&self.registry, &console_owner_a, "s", &no_fn));
    lh_test_check(test, !lh_console_add(&self.registry, &console_owner_a, "s", lh_null));
    lh_test_check_eq(test, lh_console_get_count(&self.registry), 0U);
    lh_console_deinit(&self.registry);
}

lh_void
console_remove_needs_the_owner(lh_test_t *test)
{
    console_fixture_t self;

    console_fixture_init(&self, test);
    lh_console_command_t command;

    console_command_init(&command, "cmd", console_accept, &self);

    lh_test_require(test, lh_console_add(&self.registry, &console_owner_a, "s", &command));
    lh_test_check(test, !lh_console_remove(&self.registry, &console_owner_b, "s", "cmd"));
    lh_test_check(test, lh_console_remove(&self.registry, &console_owner_a, "S", "CMD"));
    lh_test_check(test, !lh_console_remove(&self.registry, &console_owner_a, "s", "cmd"));
    lh_test_check_eq(test, console_run(&self, "s", "cmd"), lh_console_result_not_found);
    lh_console_deinit(&self.registry);
}

lh_void
console_drop_owner_scope_and_listing(lh_test_t *test)
{
    console_fixture_t self;

    console_fixture_init(&self, test);
    lh_console_command_t one;

    console_command_init(&one, "one", console_accept, &self);
    lh_console_command_t two;

    console_command_init(&two, "two", console_accept, &self);
    lh_test_string_t names = {0};

    lh_test_require(test, lh_console_add(&self.registry, &console_owner_a, "a", &one));
    lh_test_require(test, lh_console_add(&self.registry, &console_owner_b, "b", &one));
    lh_test_require(test, lh_console_add(&self.registry, &console_owner_a, "a", &two));
    lh_test_check(test, lh_console_has_scope(&self.registry, "B"));
    for (const lh_console_entry_t *entry = lh_console_get_first(&self.registry); entry != lh_null;
         entry = lh_console_get_next(&self.registry, entry))
    {
        lh_test_string_append(&names, lh_str_get_data(lh_console_entry_get_scope(entry)));
        lh_test_string_append(&names, ".");
        lh_test_string_append(&names, lh_str_get_data(lh_console_entry_get_name(entry)));
        lh_test_string_append(&names, " ");
    }
    lh_test_check_string_eq(test, names, "a.one b.one a.two ");
    lh_console_drop_owner(&self.registry, &console_owner_a);
    lh_test_check_eq(test, lh_console_get_count(&self.registry), 1U);
    lh_test_check(test, !lh_console_has_scope(&self.registry, "a"));
    lh_console_clear(&self.registry);
    lh_test_check_eq(test, lh_console_get_count(&self.registry), 0U);
    lh_test_check_eq(test, lh_console_get_first(&self.registry), lh_null);
    lh_console_deinit(&self.registry);
}

lh_void
console_handler_may_remove_itself_and_add_others(lh_test_t *test)
{
    console_fixture_t self;

    console_fixture_init(&self, test);
    console_command_init(&self.added, "added", console_accept, &self);
    lh_console_command_t command;

    console_command_init(&command, "self", console_replace_itself, &self);

    lh_test_require(test, lh_console_add(&self.registry, &console_owner_a, "s", &command));
    lh_test_check_eq(test, console_run(&self, "s", "self"), lh_console_result_done);
    lh_test_check_eq(test, console_run(&self, "s", "self"), lh_console_result_not_found);
    lh_test_check_eq(test, console_run(&self, "s", "added"), lh_console_result_done);
    lh_test_check_eq(test, lh_console_get_count(&self.registry), 1U);
    lh_console_deinit(&self.registry);
}

lh_void
console_nested_run_defers_freeing_until_the_outermost_returns(lh_test_t *test)
{
    console_fixture_t self;

    console_fixture_init(&self, test);
    lh_console_command_t inner_command;

    console_command_init(&inner_command, "inner", console_drop_the_other_owner, &self);
    lh_console_command_t outer_command;

    console_command_init(&outer_command, "outer", console_run_inner, &self);

    lh_test_require(test, lh_console_add(&self.registry, &console_owner_a, "s", &outer_command));
    lh_test_require(test, lh_console_add(&self.registry, &console_owner_b, "s", &inner_command));
    lh_test_check_eq(test, console_run(&self, "s", "outer"), lh_console_result_done);
    lh_test_check_eq(test, lh_console_get_count(&self.registry), 1U);
    lh_console_deinit(&self.registry);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(console_word, letters_digits_and_marks),
    lh_test_entry_of(console, run_passes_scope_name_and_arguments),
    lh_test_entry_of(console, refused_arguments_report_bad_usage_and_the_command),
    lh_test_entry_of(console, print_and_printf_write_lines_to_the_sink),
    lh_test_entry_of(console, add_dedupes_the_same_command_and_refuses_another),
    lh_test_entry_of(console, add_refuses_bad_words_and_missing_handler),
    lh_test_entry_of(console, remove_needs_the_owner),
    lh_test_entry_of(console, drop_owner_scope_and_listing),
    lh_test_entry_of(console, handler_may_remove_itself_and_add_others),
    lh_test_entry_of(console, nested_run_defers_freeing_until_the_outermost_returns),
};

const lh_test_list_t lh_core_console_tests = lh_test_list_initializer(entries);
