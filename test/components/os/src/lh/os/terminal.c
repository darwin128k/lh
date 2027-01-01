/* Asks a strict C library for the pseudo terminals of POSIX. */
#define _GNU_SOURCE 1

#include <stdlib.h>
#include <string.h>

#include <lh/core/terminal/cursor.h>
#include <lh/core/terminal/style.h>
#include <lh/os/system/fs/file.h>
#include <lh/os/terminal.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

#if defined(_WIN32)
#    include <windows.h>
#else
#    include <fcntl.h>
#    include <stdlib.h>
#    include <unistd.h>
#endif

/* A pipe: what a program gets when its streams are redirected to another one. */
struct pipe_pair
{
    lh_os_system_fs_file_handle_t reader, writer;
};

typedef struct pipe_pair pipe_pair_t;

lh_void
pipe_pair_close_writer(pipe_pair_t *self)
{
    if (self->writer != LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID)
    {
        lh_os_system_fs_file_close(self->writer);
        self->writer = LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID;
    }
}

lh_void
pipe_pair_init(pipe_pair_t *self)
{
    const pipe_pair_t zero = {0};

    *self = zero;
    self->reader = LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID;
    self->writer = LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID;

#if defined(_WIN32)
    HANDLE from, to;

    if (CreatePipe(&from, &to, lh_null, 0))
    {
        self->reader = (lh_os_system_fs_file_handle_t)from;
        self->writer = (lh_os_system_fs_file_handle_t)to;
    }
#else
    int ends[2];

    if (pipe(ends) == 0)
    {
        self->reader = ends[0];
        self->writer = ends[1];
    }
#endif
}

lh_void
pipe_pair_deinit(pipe_pair_t *self)
{
    pipe_pair_close_writer(self);
    if (self->reader != LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID)
    {
        lh_os_system_fs_file_close(self->reader);
    }
}

/* A terminal on a handle of the test, not on a stream of the process. */
struct terminal_on
{
    lh_os_terminal_t terminal;
};

typedef struct terminal_on terminal_on_t;

lh_void
terminal_on_init(terminal_on_t *self, lh_os_system_fs_file_handle_t handle)
{
    const terminal_on_t zero = {0};

    *self = zero;

    lh_os_terminal_init(&self->terminal, lh_os_terminal_channel_output);
    lh_os_terminal_set_handle(&self->terminal, handle);
}

lh_void
os_terminal_output_of_the_test_program_is_open(lh_test_t *test)
{
    lh_os_terminal_t output;

    lh_os_terminal_init(&output, lh_os_terminal_channel_output);
    lh_test_require(test, lh_os_terminal_is_open(&output));
    /* Nothing to write is no failure, wherever the output goes. */
    lh_test_check_eq(test, lh_os_terminal_write(&output, (lh_ptr) "", 0U), 0);
}

lh_void
os_terminal_no_handle_is_not_open(lh_test_t *test)
{
    terminal_on_t none;

    terminal_on_init(&none, LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID);
    lh_char_t buf[4];

    lh_test_check(test, !lh_os_terminal_is_open(&none.terminal));
    lh_test_check(test, !lh_os_terminal_is_interactive(&none.terminal));
    lh_test_check_lt(test, lh_os_terminal_write(&none.terminal, (lh_ptr) "x", 1U), 0);
    lh_test_check_lt(test, lh_os_terminal_read(&none.terminal, buf, sizeof(buf)), 0);
}

lh_void
os_terminal_a_redirected_stream_passes_any_bytes_until_its_end(lh_test_t *test)
{
    const lh_byte_t sent[] = {0x00, 0x0D, 0x0A, 0xFF, 0xD0}; /* no text at all */
    lh_byte_t got[16] = {0};
    pipe_pair_t line;

    pipe_pair_init(&line);

    lh_test_require_ne(test, line.reader, LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID);
    terminal_on_t output;

    terminal_on_init(&output, line.writer);
    terminal_on_t input;

    terminal_on_init(&input, line.reader);
    lh_io_stream_t to, from;

    lh_test_check(test, !lh_os_terminal_is_interactive(&output.terminal));
    lh_test_check(test, !lh_os_terminal_is_interactive(&input.terminal));
    lh_os_terminal_get_stream(&output.terminal, &to);
    lh_os_terminal_get_stream(&input.terminal, &from);
    lh_test_require_eq(test, lh_io_stream_write(&to, (lh_ptr)sent, sizeof(sent)),
                       (lh_ssize_t)sizeof(sent));
    pipe_pair_close_writer(&line);
    lh_test_require_eq(test, lh_io_stream_read(&from, got, sizeof(got)), (lh_ssize_t)sizeof(sent));
    lh_test_check_eq(test, memcmp(got, sent, sizeof(sent)), 0);
    /* The writer is gone: the end. */
    lh_test_check_eq(test, lh_io_stream_read(&from, got, sizeof(got)), 0);
    pipe_pair_deinit(&line);
}

lh_void
os_terminal_a_redirected_stream_has_no_control_sequences(lh_test_t *test)
{
    pipe_pair_t line;

    pipe_pair_init(&line);
    terminal_on_t output;

    terminal_on_init(&output, line.writer);

    lh_test_check(test, !lh_os_terminal_has_sequences(&output.terminal));
    lh_test_check(test, !lh_os_terminal_set_sequences(&output.terminal, lh_bool_true));
    lh_test_check(test, lh_os_terminal_set_sequences(&output.terminal, lh_bool_false));
    pipe_pair_deinit(&line);
}

#if defined(_WIN32)

/* A screen of a console that is never shown. */
struct hidden_screen
{
    HANDLE handle;
};

typedef struct hidden_screen hidden_screen_t;

lh_void
hidden_screen_init(hidden_screen_t *self)
{
    const hidden_screen_t zero = {0};

    *self = zero;
    self->handle = CreateConsoleScreenBuffer(GENERIC_READ | GENERIC_WRITE, 0, lh_null,
                                             CONSOLE_TEXTMODE_BUFFER, lh_null);
}

lh_void
hidden_screen_deinit(hidden_screen_t *self)
{
    if (self->handle != INVALID_HANDLE_VALUE)
    {
        CloseHandle(self->handle);
    }
}

lh_void
os_terminal_a_console_shows_text_that_is_cut_inside_a_character(lh_test_t *test)
{
    hidden_screen_t screen;

    hidden_screen_init(&screen);

    if (screen.handle == INVALID_HANDLE_VALUE)
    {
        lh_test_skip(test, "no console here");
        return;
    }
    terminal_on_t output;

    terminal_on_init(&output, (lh_os_system_fs_file_handle_t)screen.handle);
    const lh_char_t *text = "\xD0\x9F\xE2\x82\xAC!"; /* a Cyrillic letter, a euro sign and ! */

    lh_test_require(test, lh_os_terminal_is_interactive(&output.terminal));
    for (size_t i = 0; i < strlen(text); ++i)
    {
        lh_test_require_eq(test, lh_os_terminal_write(&output.terminal, (lh_ptr)(text + i), 1U), 1);
    }
    const COORD top = {0, 0};
    wchar_t shown[4] = {0};
    DWORD count = 0;

    lh_test_require(test, ReadConsoleOutputCharacterW(screen.handle, shown, 3, top, &count));
    lh_test_require_eq(test, count, 3U);
    lh_test_check_eq(test, shown[0], 0x041F);
    lh_test_check_eq(test, shown[1], 0x20AC);
    lh_test_check_eq(test, shown[2], L'!');
    hidden_screen_deinit(&screen);
}

lh_void
os_terminal_a_console_shows_a_text_longer_than_one_piece(lh_test_t *test)
{
    hidden_screen_t screen;

    hidden_screen_init(&screen);

    if (screen.handle == INVALID_HANDLE_VALUE)
    {
        lh_test_skip(test, "no console here");
        return;
    }
    terminal_on_t output;

    terminal_on_init(&output, (lh_os_system_fs_file_handle_t)screen.handle);
    lh_char_t text[1001];

    /* An odd start, so that the pieces end inside the letters that follow. */
    text[0] = 'x';
    for (size_t i = 1; i < sizeof(text); i += 2)
    {
        text[i] = (lh_char_t)0xD0;
        text[i + 1] = (lh_char_t)0x9F;
    }
    lh_test_require_eq(test, lh_os_terminal_write(&output.terminal, text, sizeof(text)),
                       (lh_ssize_t)sizeof(text));
    const COORD top = {0, 0};
    wchar_t shown[501] = {0};
    DWORD count = 0;

    lh_test_require(test, ReadConsoleOutputCharacterW(screen.handle, shown, 501, top, &count));
    lh_test_require_eq(test, count, 501U);
    lh_test_check_eq(test, shown[0], L'x');
    for (size_t i = 1; i < 501; ++i)
    {
        lh_test_at(test, i);
        lh_test_require_eq(test, shown[i], 0x041F);
    }
    hidden_screen_deinit(&screen);
}

lh_void
os_terminal_a_console_obeys_control_sequences_when_asked(lh_test_t *test)
{
    hidden_screen_t screen;

    hidden_screen_init(&screen);

    if (screen.handle == INVALID_HANDLE_VALUE)
    {
        lh_test_skip(test, "no console here");
        return;
    }
    terminal_on_t output;

    terminal_on_init(&output, (lh_os_system_fs_file_handle_t)screen.handle);
    lh_io_writer_t writer;

    if (!lh_os_terminal_set_sequences(&output.terminal, lh_bool_true))
    {
        lh_test_skip(test, "a console before Windows 10");
        return;
    }
    lh_test_check(test, lh_os_terminal_has_sequences(&output.terminal));
    lh_io_writer_init(&writer, lh_os_terminal_write, &output.terminal);
    lh_test_check(test, lh_terminal_cursor_set_position(&writer, 2, 3));
    lh_test_check(test,
                  lh_terminal_style_set_foreground(&writer, lh_terminal_style_color_bright_red));
    lh_test_check(test, lh_io_writer_write_all(&writer, (lh_ptr) "x", 1U));
    lh_test_check(test, lh_terminal_style_reset(&writer));
    lh_test_check(test, lh_terminal_cursor_move(&writer, lh_terminal_cursor_direction_left, 2));
    lh_test_check(test, lh_io_writer_write_all(&writer, (lh_ptr) "y", 1U));
    const COORD place = {1, 1};
    wchar_t shown[2] = {0};
    WORD colours[2] = {0};
    DWORD count = 0;

    lh_test_require(test, ReadConsoleOutputCharacterW(screen.handle, shown, 2, place, &count));
    lh_test_require(test, ReadConsoleOutputAttribute(screen.handle, colours, 2, place, &count));
    lh_test_check_eq(test, shown[0], L'y');
    lh_test_check_eq(test, shown[1], L'x');
    lh_test_check_eq(test, colours[1] & 0x0F, FOREGROUND_RED | FOREGROUND_INTENSITY);
    lh_test_check_ne(test, colours[0], colours[1]);
    lh_test_check(test, lh_os_terminal_set_sequences(&output.terminal, lh_bool_false));
    lh_test_check(test, !lh_os_terminal_has_sequences(&output.terminal));
    hidden_screen_deinit(&screen);
}

#else

lh_void
os_terminal_a_terminal_hands_over_a_line_and_its_end(lh_test_t *test)
{
    const int window = posix_openpt(O_RDWR | O_NOCTTY);

    lh_test_require_ge(test, window, 0);
    lh_test_require_eq(test, grantpt(window), 0);
    lh_test_require_eq(test, unlockpt(window), 0);
    const int shell = open(ptsname(window), O_RDWR | O_NOCTTY);

    lh_test_require_ge(test, shell, 0);
    terminal_on_t input;

    terminal_on_init(&input, shell);
    lh_char_t got[16] = {0};

    lh_test_check(test, lh_os_terminal_is_interactive(&input.terminal));
    lh_test_require_eq(test, write(window, "\xD0\x9F\n", 3), 3);
    lh_test_check_eq(test, lh_os_terminal_read(&input.terminal, got, sizeof(got)), 3);
    lh_test_check_eq(test, memcmp(got, "\xD0\x9F\n", 3), 0);
    lh_test_require_eq(test, write(window, "\x04", 1), 1); /* Ctrl+D */
    lh_test_check_eq(test, lh_os_terminal_read(&input.terminal, got, sizeof(got)), 0);
    close(shell);
    close(window);
}

lh_void
os_terminal_the_environment_names_a_terminal_without_control_sequences(lh_test_t *test)
{
    const char *before = getenv("TERM");
    const lh_test_string_t kept = lh_test_string_from(before != lh_null ? before : "");
    const int window = posix_openpt(O_RDWR | O_NOCTTY);

    lh_test_require_ge(test, window, 0);
    lh_test_require_eq(test, grantpt(window), 0);
    lh_test_require_eq(test, unlockpt(window), 0);
    const int shell = open(ptsname(window), O_RDWR | O_NOCTTY);

    lh_test_require_ge(test, shell, 0);
    terminal_on_t output;

    terminal_on_init(&output, shell);

    setenv("TERM", "xterm", 1);
    lh_test_check(test, lh_os_terminal_has_sequences(&output.terminal));
    lh_test_check(test, lh_os_terminal_set_sequences(&output.terminal, lh_bool_true));
    lh_test_check(test, !lh_os_terminal_set_sequences(&output.terminal, lh_bool_false));
    setenv("TERM", "dumb", 1);
    lh_test_check(test, !lh_os_terminal_has_sequences(&output.terminal));
    unsetenv("TERM");
    lh_test_check(test, !lh_os_terminal_has_sequences(&output.terminal));
    if (before != lh_null)
    {
        setenv("TERM", kept.data, 1);
    }
    close(shell);
    close(window);
}

lh_void
os_terminal_a_stream_made_non_blocking_is_pending_when_it_has_nothing(lh_test_t *test)
{
    pipe_pair_t line;

    pipe_pair_init(&line);
    lh_char_t got[4];

    lh_test_require_eq(test, fcntl((int)line.reader, F_SETFL, O_NONBLOCK), 0);
    terminal_on_t input;

    terminal_on_init(&input, line.reader);
    lh_test_check_eq(test, lh_os_terminal_read(&input.terminal, got, sizeof(got)), LH_IO_PENDING);
    pipe_pair_deinit(&line);
}

#endif

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_terminal, output_of_the_test_program_is_open),
    lh_test_entry_of(os_terminal, no_handle_is_not_open),
    lh_test_entry_of(os_terminal, a_redirected_stream_passes_any_bytes_until_its_end),
    lh_test_entry_of(os_terminal, a_redirected_stream_has_no_control_sequences),
#if defined(_WIN32)
    lh_test_entry_of(os_terminal, a_console_shows_text_that_is_cut_inside_a_character),
    lh_test_entry_of(os_terminal, a_console_shows_a_text_longer_than_one_piece),
    lh_test_entry_of(os_terminal, a_console_obeys_control_sequences_when_asked),
#endif /* defined(_WIN32) */
#if !defined(_WIN32)
    lh_test_entry_of(os_terminal, a_terminal_hands_over_a_line_and_its_end),
    lh_test_entry_of(os_terminal, the_environment_names_a_terminal_without_control_sequences),
    lh_test_entry_of(os_terminal, a_stream_made_non_blocking_is_pending_when_it_has_nothing),
#endif /* !defined(_WIN32) */
};

const lh_test_list_t lh_os_terminal_tests = lh_test_list_initializer(entries);
