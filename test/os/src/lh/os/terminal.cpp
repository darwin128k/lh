#include <lh/test/cpp.h>

#include <lh/core/terminal/cursor.h>
#include <lh/core/terminal/style.h>
#include <lh/os/system/fs/file.h>
#include <lh/os/terminal.h>

#include <cstdlib>
#include <cstring>
#include <string>

#if defined(_WIN32)
#    include <windows.h>
#else
#    include <fcntl.h>
#    include <stdlib.h>
#    include <unistd.h>
#endif

namespace
{

/* A pipe: what a program gets when its streams are redirected to another one. */
struct pipe_pair
{
    lh_os_system_fs_file_handle_t reader, writer;

    pipe_pair()
        : reader(LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID), writer(LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID)
    {
#if defined(_WIN32)
        HANDLE from, to;

        if (CreatePipe(&from, &to, nullptr, 0))
        {
            reader = reinterpret_cast<lh_os_system_fs_file_handle_t>(from);
            writer = reinterpret_cast<lh_os_system_fs_file_handle_t>(to);
        }
#else
        int ends[2];

        if (pipe(ends) == 0)
        {
            reader = ends[0];
            writer = ends[1];
        }
#endif
    }

    void
    close_writer()
    {
        if (writer != LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID)
        {
            lh_os_system_fs_file_close(writer);
            writer = LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID;
        }
    }

    ~pipe_pair()
    {
        close_writer();
        if (reader != LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID)
        {
            lh_os_system_fs_file_close(reader);
        }
    }
};

/* A terminal on a handle of the test, not on a stream of the process. */
struct terminal_on
{
    lh_os_terminal_t terminal;

    explicit terminal_on(lh_os_system_fs_file_handle_t handle)
    {
        lh_os_terminal_init(&terminal, lh_os_terminal_channel_output);
        lh_os_terminal_set_handle(&terminal, handle);
    }
};

TEST(os_terminal, output_of_the_test_program_is_open)
{
    lh_os_terminal_t output;

    lh_os_terminal_init(&output, lh_os_terminal_channel_output);
    ASSERT_TRUE(lh_os_terminal_is_open(&output));
    /* Nothing to write is no failure, wherever the output goes. */
    EXPECT_EQ(lh_os_terminal_write(&output, (lh_ptr) "", 0U), 0);
}

TEST(os_terminal, no_handle_is_not_open)
{
    terminal_on none(LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID);
    lh_char_t buf[4];

    EXPECT_FALSE(lh_os_terminal_is_open(&none.terminal));
    EXPECT_FALSE(lh_os_terminal_is_interactive(&none.terminal));
    EXPECT_LT(lh_os_terminal_write(&none.terminal, (lh_ptr) "x", 1U), 0);
    EXPECT_LT(lh_os_terminal_read(&none.terminal, buf, sizeof(buf)), 0);
}

TEST(os_terminal, a_redirected_stream_passes_any_bytes_until_its_end)
{
    const lh_byte_t sent[] = {0x00, 0x0D, 0x0A, 0xFF, 0xD0}; /* no text at all */
    lh_byte_t got[16] = {};
    pipe_pair line;

    ASSERT_NE(line.reader, LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID);
    terminal_on output(line.writer), input(line.reader);
    lh_io_stream_t to, from;

    EXPECT_FALSE(lh_os_terminal_is_interactive(&output.terminal));
    EXPECT_FALSE(lh_os_terminal_is_interactive(&input.terminal));
    lh_os_terminal_get_stream(&output.terminal, &to);
    lh_os_terminal_get_stream(&input.terminal, &from);
    ASSERT_EQ(lh_io_stream_write(&to, (lh_ptr)sent, sizeof(sent)), (lh_ssize_t)sizeof(sent));
    line.close_writer();
    ASSERT_EQ(lh_io_stream_read(&from, got, sizeof(got)), (lh_ssize_t)sizeof(sent));
    EXPECT_EQ(memcmp(got, sent, sizeof(sent)), 0);
    EXPECT_EQ(lh_io_stream_read(&from, got, sizeof(got)), 0) << "the writer is gone: the end";
}

TEST(os_terminal, a_redirected_stream_has_no_control_sequences)
{
    pipe_pair line;
    terminal_on output(line.writer);

    EXPECT_FALSE(lh_os_terminal_has_sequences(&output.terminal));
    EXPECT_FALSE(lh_os_terminal_set_sequences(&output.terminal, lh_bool_true));
    EXPECT_TRUE(lh_os_terminal_set_sequences(&output.terminal, lh_bool_false));
}

#if defined(_WIN32)

/* A screen of a console that is never shown. */
struct hidden_screen
{
    HANDLE handle;

    hidden_screen()
        : handle(CreateConsoleScreenBuffer(GENERIC_READ | GENERIC_WRITE, 0, nullptr,
                                           CONSOLE_TEXTMODE_BUFFER, nullptr))
    {
    }

    ~hidden_screen()
    {
        if (handle != INVALID_HANDLE_VALUE)
        {
            CloseHandle(handle);
        }
    }
};

TEST(os_terminal, a_console_shows_text_that_is_cut_inside_a_character)
{
    hidden_screen screen;

    if (screen.handle == INVALID_HANDLE_VALUE)
    {
        TEST_SKIP() << "no console here";
    }
    terminal_on output(reinterpret_cast<lh_os_system_fs_file_handle_t>(screen.handle));
    const lh_char_t *text = "\xD0\x9F\xE2\x82\xAC!"; /* a Cyrillic letter, a euro sign and ! */

    ASSERT_TRUE(lh_os_terminal_is_interactive(&output.terminal));
    for (size_t i = 0; i < strlen(text); ++i)
    {
        ASSERT_EQ(lh_os_terminal_write(&output.terminal, (lh_ptr)(text + i), 1U), 1);
    }
    wchar_t shown[4] = {};
    DWORD count = 0;

    ASSERT_TRUE(ReadConsoleOutputCharacterW(screen.handle, shown, 3, COORD{0, 0}, &count));
    ASSERT_EQ(count, 3U);
    EXPECT_EQ(shown[0], 0x041F);
    EXPECT_EQ(shown[1], 0x20AC);
    EXPECT_EQ(shown[2], L'!');
}

TEST(os_terminal, a_console_shows_a_text_longer_than_one_piece)
{
    hidden_screen screen;

    if (screen.handle == INVALID_HANDLE_VALUE)
    {
        TEST_SKIP() << "no console here";
    }
    terminal_on output(reinterpret_cast<lh_os_system_fs_file_handle_t>(screen.handle));
    lh_char_t text[1001];

    /* An odd start, so that the pieces end inside the letters that follow. */
    text[0] = 'x';
    for (size_t i = 1; i < sizeof(text); i += 2)
    {
        text[i] = static_cast<lh_char_t>(0xD0);
        text[i + 1] = static_cast<lh_char_t>(0x9F);
    }
    ASSERT_EQ(lh_os_terminal_write(&output.terminal, text, sizeof(text)), (lh_ssize_t)sizeof(text));
    wchar_t shown[501] = {};
    DWORD count = 0;

    ASSERT_TRUE(ReadConsoleOutputCharacterW(screen.handle, shown, 501, COORD{0, 0}, &count));
    ASSERT_EQ(count, 501U);
    EXPECT_EQ(shown[0], L'x');
    for (size_t i = 1; i < 501; ++i)
    {
        ASSERT_EQ(shown[i], 0x041F) << "at " << i;
    }
}

TEST(os_terminal, a_console_obeys_control_sequences_when_asked)
{
    hidden_screen screen;

    if (screen.handle == INVALID_HANDLE_VALUE)
    {
        TEST_SKIP() << "no console here";
    }
    terminal_on output(reinterpret_cast<lh_os_system_fs_file_handle_t>(screen.handle));
    lh_io_writer_t writer;

    if (!lh_os_terminal_set_sequences(&output.terminal, lh_bool_true))
    {
        TEST_SKIP() << "a console before Windows 10";
    }
    EXPECT_TRUE(lh_os_terminal_has_sequences(&output.terminal));
    lh_io_writer_init(&writer, lh_os_terminal_write, &output.terminal);
    EXPECT_TRUE(lh_terminal_cursor_set_position(&writer, 2, 3));
    EXPECT_TRUE(lh_terminal_style_set_foreground(&writer, lh_terminal_style_color_bright_red));
    EXPECT_TRUE(lh_io_writer_write_all(&writer, (lh_ptr) "x", 1U));
    EXPECT_TRUE(lh_terminal_style_reset(&writer));
    EXPECT_TRUE(lh_terminal_cursor_move(&writer, lh_terminal_cursor_direction_left, 2));
    EXPECT_TRUE(lh_io_writer_write_all(&writer, (lh_ptr) "y", 1U));
    wchar_t shown[2] = {};
    WORD colours[2] = {};
    DWORD count = 0;

    ASSERT_TRUE(ReadConsoleOutputCharacterW(screen.handle, shown, 2, COORD{1, 1}, &count));
    ASSERT_TRUE(ReadConsoleOutputAttribute(screen.handle, colours, 2, COORD{1, 1}, &count));
    EXPECT_EQ(shown[0], L'y');
    EXPECT_EQ(shown[1], L'x');
    EXPECT_EQ(colours[1] & 0x0F, FOREGROUND_RED | FOREGROUND_INTENSITY);
    EXPECT_NE(colours[0], colours[1]);
    EXPECT_TRUE(lh_os_terminal_set_sequences(&output.terminal, lh_bool_false));
    EXPECT_FALSE(lh_os_terminal_has_sequences(&output.terminal));
}

#else

TEST(os_terminal, a_terminal_hands_over_a_line_and_its_end)
{
    const int window = posix_openpt(O_RDWR | O_NOCTTY);

    ASSERT_GE(window, 0);
    ASSERT_EQ(grantpt(window), 0);
    ASSERT_EQ(unlockpt(window), 0);
    const int shell = open(ptsname(window), O_RDWR | O_NOCTTY);

    ASSERT_GE(shell, 0);
    terminal_on input(shell);
    lh_char_t got[16] = {};

    EXPECT_TRUE(lh_os_terminal_is_interactive(&input.terminal));
    ASSERT_EQ(write(window, "\xD0\x9F\n", 3), 3);
    EXPECT_EQ(lh_os_terminal_read(&input.terminal, got, sizeof(got)), 3);
    EXPECT_EQ(memcmp(got, "\xD0\x9F\n", 3), 0);
    ASSERT_EQ(write(window, "\x04", 1), 1); /* Ctrl+D */
    EXPECT_EQ(lh_os_terminal_read(&input.terminal, got, sizeof(got)), 0);
    close(shell);
    close(window);
}

TEST(os_terminal, the_environment_names_a_terminal_without_control_sequences)
{
    const char *before = getenv("TERM");
    const std::string kept = before != nullptr ? before : "";
    const int window = posix_openpt(O_RDWR | O_NOCTTY);

    ASSERT_GE(window, 0);
    ASSERT_EQ(grantpt(window), 0);
    ASSERT_EQ(unlockpt(window), 0);
    const int shell = open(ptsname(window), O_RDWR | O_NOCTTY);

    ASSERT_GE(shell, 0);
    terminal_on output(shell);

    setenv("TERM", "xterm", 1);
    EXPECT_TRUE(lh_os_terminal_has_sequences(&output.terminal));
    EXPECT_TRUE(lh_os_terminal_set_sequences(&output.terminal, lh_bool_true));
    EXPECT_FALSE(lh_os_terminal_set_sequences(&output.terminal, lh_bool_false));
    setenv("TERM", "dumb", 1);
    EXPECT_FALSE(lh_os_terminal_has_sequences(&output.terminal));
    unsetenv("TERM");
    EXPECT_FALSE(lh_os_terminal_has_sequences(&output.terminal));
    if (before != nullptr)
    {
        setenv("TERM", kept.c_str(), 1);
    }
    close(shell);
    close(window);
}

TEST(os_terminal, a_stream_made_non_blocking_is_pending_when_it_has_nothing)
{
    pipe_pair line;
    lh_char_t got[4];

    ASSERT_EQ(fcntl(static_cast<int>(line.reader), F_SETFL, O_NONBLOCK), 0);
    terminal_on input(line.reader);
    EXPECT_EQ(lh_os_terminal_read(&input.terminal, got, sizeof(got)), LH_IO_PENDING);
}

#endif

} // namespace
