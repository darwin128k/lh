/**
 * @file poll_file.c
 * @brief Socket readiness, pollable notifications and explicit-offset file transfer.
 */
#ifndef _GNU_SOURCE
#    define _GNU_SOURCE
#endif

#include <stdio.h>
#include <string.h>

#include <lh/os/net.h>
#include <lh/os/net/socket.h>
#include <lh/os/system.h>
#include <lh/os/system/net/socket.h>
#include <lh/os/thread.h>
#include <lh/os/tick.h>
#include <lh/os/wake.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/os/net/flags.h>
#include <lh/test/os/net/pair.h>

#if defined(_WIN32)
#    include <io.h>
#    include <windows.h>
#else
#    include <fcntl.h>
#    include <pthread.h>
#    include <signal.h>
#    include <unistd.h>
#endif

enum
{
    /* How long to wait for what is bound to come. A network filter on the machine (an
       ad blocker, a VPN) can hold a loopback byte back for more than a second under load. */
    ready_timeout = 5000,
    /* More than the 64 descriptors Winsock watches by default. */
    many_wakes = 70,
    /* How long the stream may take to fill, in milliseconds. */
    fill_timeout = 10000
};

lh_bool_t
wake_init(lh_os_wake_t *wake)
{
    lh_os_wake_init(wake);
    return lh_os_wake_open(wake, LH_OS_WAKE_OPEN_TIMEOUT_MS);
}

lh_void
signal_later(lh_ptr user)
{
    (lh_void)(lh_os_thread_sleep(20) && lh_os_wake_signal(user));
}

/* Timeout, output clearing, ignored entries. */
lh_void
check_ignored_entries(lh_test_t *test, lh_os_net_socket_poll_t *watch)
{
    lh_usize_t still_ready = 0;

    for (lh_usize_t i = 0; i < LH_OS_NET_SOCKET_POLL_MAX; ++i)
    {
        watch[i].handle = LH_OS_SYSTEM_NET_SOCKET_HANDLE_INVALID;
        watch[i].events = lh_os_net_socket_poll_read;
        watch[i].ready = 99;
    }
    lh_test_check_eq(test, lh_os_net_socket_poll(watch, LH_OS_NET_SOCKET_POLL_MAX, 1000),
                     LH_OS_RESULT_PENDING);
    for (lh_usize_t i = 0; i < LH_OS_NET_SOCKET_POLL_MAX; ++i)
    {
        still_ready += watch[i].ready != 0U ? 1U : 0U;
    }
    lh_test_check_eq(test, still_ready, 0U);
}

/* A wake from another thread, and as many of them as the connection cannot hold. */
lh_void
check_signals(lh_test_t *test, lh_os_wake_t *wake, lh_os_net_socket_poll_t *watch)
{
    lh_os_thread_t thread;
    lh_uint_t sent = 0;

    lh_os_thread_init(&thread);
    lh_test_check(test, lh_os_thread_start(&thread, signal_later, wake, -1, 0));
    lh_test_check_eq(test, lh_os_net_socket_poll(watch, 1, ready_timeout), 1);
    lh_test_check(test, watch[0].ready & lh_os_net_socket_poll_read);
    lh_test_check(test, lh_os_thread_join(&thread));
    lh_test_check(test, lh_os_wake_reset(wake));
    lh_test_check_eq(test, lh_os_net_socket_poll(watch, 1, 0), LH_OS_RESULT_PENDING);
    lh_test_check_eq(test, watch[0].ready, 0U);
    while (sent < 20000U && lh_os_wake_signal(wake))
    {
        ++sent;
    }
    lh_test_check_eq(test, sent, 20000U);
    lh_test_check_eq(test, lh_os_net_socket_poll(watch, 1, ready_timeout), 1);
    lh_test_check(test, lh_os_wake_reset(wake));
}

lh_void
socket_poll_wakes_across_threads_and_coalesces_notifications(lh_test_t *test)
{
    lh_os_net_socket_poll_t watch[LH_OS_NET_SOCKET_POLL_MAX];
    lh_os_wake_t wake;

    lh_test_require(test, lh_os_net_init());
    lh_os_wake_init(&wake);
    lh_os_wake_close(&wake);
    lh_test_require(test, lh_os_wake_open(&wake, LH_OS_WAKE_OPEN_TIMEOUT_MS));
    const lh_os_system_net_socket_handle_t original = lh_os_wake_get_handle(&wake);
    lh_test_check(test, !lh_os_wake_open(&wake, LH_OS_WAKE_OPEN_TIMEOUT_MS));
    lh_test_check_eq(test, lh_os_wake_get_handle(&wake), original);
    lh_test_os_net_check_flags(test, wake.reader);
    lh_test_os_net_check_flags(test, wake.writer);

    lh_test_check_eq(test, lh_os_net_socket_poll(lh_null, 0, 1000), LH_OS_RESULT_PENDING);
    check_ignored_entries(test, watch);
    watch[0].handle = wake.reader;
    lh_os_system_error_set_code(lh_os_system_last_error(), 12345);
    lh_test_check_eq(test, lh_os_net_socket_poll(watch, 1, 10), LH_OS_RESULT_PENDING);
    lh_test_check_eq(test, lh_os_system_get_last_error_code(), 12345U);
    lh_test_check_eq(test, watch[0].ready, 0U);
    watch[1].handle = wake.writer;
    watch[1].events = lh_os_net_socket_poll_write;
    lh_test_check_eq(test, lh_os_net_socket_poll(watch, 2, ready_timeout), 1);
    lh_test_check_eq(test, watch[0].ready, 0U);
    lh_test_check(test, watch[1].ready & lh_os_net_socket_poll_write);
    check_signals(test, &wake, watch);
    lh_os_wake_close(&wake);
    lh_test_check_eq(test, lh_os_wake_get_handle(&wake), LH_OS_SYSTEM_NET_SOCKET_HANDLE_INVALID);
    lh_os_wake_close(&wake);

    /* Opened anew, and watched at the end of a full list. */
    lh_test_require(test, lh_os_wake_open(&wake, LH_OS_WAKE_OPEN_TIMEOUT_MS));
    lh_test_check(test, lh_os_wake_signal(&wake));
    watch[LH_OS_NET_SOCKET_POLL_MAX - 1].handle = lh_os_wake_get_handle(&wake);
    watch[0].handle = LH_OS_SYSTEM_NET_SOCKET_HANDLE_INVALID;
    watch[1].handle = LH_OS_SYSTEM_NET_SOCKET_HANDLE_INVALID;
    lh_test_check_eq(test, lh_os_net_socket_poll(watch, LH_OS_NET_SOCKET_POLL_MAX, ready_timeout),
                     1);
    lh_test_check(test, watch[LH_OS_NET_SOCKET_POLL_MAX - 1].ready & lh_os_net_socket_poll_read);
    lh_os_wake_close(&wake);
    lh_os_net_deinit();
}

lh_void
socket_poll_supports_more_than_64_active_descriptors(lh_test_t *test)
{
    lh_os_wake_t wakes[many_wakes];
    lh_os_net_socket_poll_t watch[many_wakes];

    lh_test_require(test, lh_os_net_init());
    for (lh_usize_t i = 0; i < many_wakes; ++i)
    {
        lh_test_at(test, i);
        lh_test_require(test, wake_init(&wakes[i]));
        watch[i].handle = lh_os_wake_get_handle(&wakes[i]);
        watch[i].events = lh_os_net_socket_poll_read;
    }
    lh_test_check(test, lh_os_wake_signal(&wakes[many_wakes - 1]));
    lh_test_check_eq(test, lh_os_net_socket_poll(watch, many_wakes, ready_timeout), 1);
    for (lh_usize_t i = 0; i < many_wakes; ++i)
    {
        lh_test_at(test, i);
        lh_test_check_eq(test, (watch[i].ready & lh_os_net_socket_poll_read) != 0U,
                         i == many_wakes - 1);
        lh_os_wake_close(&wakes[i]);
    }
    lh_os_net_deinit();
}

/* Read readiness must still report the end after the peer closes. */
lh_void
socket_poll_reports_eof_as_readiness(lh_test_t *test)
{
    lh_test_os_net_pair_t pair;
    lh_char_t byte;

    lh_test_require(test, lh_os_net_init());
    lh_test_require(test, lh_test_os_net_pair_init(&pair));
    lh_test_os_net_pair_close(&pair, 1);
    lh_os_net_socket_poll_t entry = {pair.handles[0], lh_os_net_socket_poll_read, 0};
    lh_test_check_eq(test, lh_os_net_socket_poll(&entry, 1, ready_timeout), 1);
    lh_test_check(test, entry.ready & (lh_os_net_socket_poll_read | lh_os_net_socket_poll_hangup));
    const lh_ssize_t received = lh_os_system_net_socket_recv(pair.handles[0], &byte, 1);
#if defined(_WIN32)
    /* The same kind of filter can turn the peer's orderly close into a reset. Then
       there is no end to look at; plain Winsock gets the reset on such a machine too. */
    if (received == LH_OS_RESULT_INVALID && lh_os_system_get_last_error_code() == WSAECONNRESET)
    {
        lh_test_os_net_pair_deinit(&pair);
        lh_os_net_deinit();
        lh_test_skip(test, "the loopback connection was reset instead of closed");
        return;
    }
#endif
    lh_test_check_eq(test, received, 0);
    lh_test_os_net_pair_deinit(&pair);
    lh_os_net_deinit();
}

/* What comes next out of `handle` is `text`. */
lh_void
check_received(lh_test_t *test, lh_os_system_net_socket_handle_t handle, const char *text)
{
    const lh_usize_t size = strlen(text);
    lh_char_t data[16];
    lh_usize_t used = 0;

    while (used < size)
    {
        lh_os_net_socket_poll_t entry = {handle, lh_os_net_socket_poll_read, 0};

        lh_test_require_eq(test, lh_os_net_socket_poll(&entry, 1, ready_timeout), 1);
        const lh_ssize_t got = lh_os_system_net_socket_recv(handle, data + used, size - used);
        lh_test_require_gt(test, got, 0);
        used += (lh_usize_t)got;
    }
    lh_test_check_chars_eq(test, data, used, text);
}

/* One send of a file gives `result` and leaves the offset where it was. */
lh_void
check_offset_kept(lh_test_t *test, lh_os_system_net_socket_handle_t to,
                  lh_os_system_fs_file_handle_t file, lh_u64_t at, lh_usize_t size,
                  lh_ssize_t result)
{
    lh_u64_t offset = at;

    lh_test_check_eq(test, lh_os_system_net_socket_send_file(to, file, &offset, size), result);
    lh_test_check_eq(test, offset, at);
}

/* Fill the stream without reading until a file send must retain its offset. */
lh_void
check_backpressure(lh_test_t *test, lh_os_system_net_socket_handle_t to,
                   lh_os_system_fs_file_handle_t file)
{
    static const lh_char_t data[4096] = {0};
    const lh_u64_t start = lh_os_tick_ms64();

    for (;;)
    {
        lh_u64_t offset = 2;
        lh_ssize_t sent;

        while ((sent = lh_os_system_net_socket_send(to, (lh_ptr)data, sizeof(data))) > 0)
        {
            lh_test_require_lt(test, lh_os_tick_ms64() - start, fill_timeout);
        }
        lh_test_require_eq(test, sent, LH_OS_RESULT_PENDING);
        sent = lh_os_system_net_socket_send_file(to, file, &offset, 8);
        if (sent == LH_OS_RESULT_PENDING)
        {
            lh_test_check_eq(test, offset, 2U);
            return;
        }
        lh_test_require_gt(test, sent, 0);
        lh_test_require_eq(test, offset, 2U + (lh_u64_t)sent);
    }
}

/* Partial sends, the end, errors, backpressure and offsets beyond 32 bits. */
lh_void
check_file_transfer(lh_test_t *test, const lh_test_os_net_pair_t *pair, FILE *file)
{
#if defined(_WIN32)
    const lh_os_system_fs_file_handle_t source =
        (lh_os_system_fs_file_handle_t)_get_osfhandle(_fileno(file));
#else
    const lh_os_system_fs_file_handle_t source = fileno(file);
#endif
    const lh_os_system_net_socket_handle_t from = pair->handles[0];
    const lh_os_system_net_socket_handle_t to = pair->handles[1];
    const lh_u64_t high = (lh_u64_t)1 << 32;
    lh_u64_t offset = 3;

    while (offset < 8)
    {
        const lh_u64_t before = offset;
        const lh_ssize_t sent =
            lh_os_system_net_socket_send_file(to, source, &offset, (lh_usize_t)(8 - offset));

        lh_test_require_gt(test, sent, 0);
        lh_test_require_eq(test, offset, before + (lh_u64_t)sent);
    }
    check_received(test, from, "34567");
    while (offset < 16)
    {
        lh_test_require_gt(test, lh_os_system_net_socket_send_file(to, source, &offset, 64), 0);
    }
    check_received(test, from, "89abcdef");
    check_offset_kept(test, to, source, 16, 64, 0);
    check_offset_kept(test, to, LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID, 16, 0, 0);
    check_offset_kept(test, to, LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID, 16, 1, LH_OS_RESULT_INVALID);
    check_offset_kept(test, to, source, ~(lh_u64_t)0, 1, LH_OS_RESULT_INVALID);
#if defined(_WIN32)
    check_offset_kept(test, to, source, high + 3, 1, 0);
#else
    offset = high + 123;
    lh_test_require_eq(test, fseeko(file, (off_t)offset, SEEK_SET), 0);
    lh_test_require_eq(test, fwrite("high", 1, 4, file), 4U);
    lh_test_require_eq(test, fflush(file), 0);
    lh_test_check_eq(test, lh_os_system_net_socket_send_file(to, source, &offset, 4), 4);
    lh_test_check_eq(test, offset, high + 127);
    check_received(test, from, "high");
#endif
    check_backpressure(test, to, source);
}

lh_void
socket_poll_transfers_file_with_explicit_offsets_and_preserves_offset_on_pending(lh_test_t *test)
{
    lh_test_os_net_pair_t pair;
    FILE *file = tmpfile();
#if !defined(_WIN32)
    struct sigaction ignore_pipe = {0};
    struct sigaction previous_pipe;

    ignore_pipe.sa_handler = SIG_IGN;
    sigemptyset(&ignore_pipe.sa_mask);
    lh_test_require_eq(test, sigaction(SIGPIPE, &ignore_pipe, &previous_pipe), 0);
#endif
    lh_test_require_ne(test, (lh_ptr)file, lh_null);
    lh_test_require_eq(test, fwrite("0123456789abcdef", 1, 16, file), 16U);
    lh_test_require_eq(test, fflush(file), 0);
    lh_test_require(test, lh_os_net_init());
    lh_test_require(test, lh_test_os_net_pair_init(&pair));
    lh_test_os_net_check_flags(test, pair.handles[0]);
    lh_test_os_net_check_flags(test, pair.handles[1]);
    check_file_transfer(test, &pair, file);
    lh_test_os_net_pair_deinit(&pair);
    lh_os_net_deinit();
    lh_test_check_eq(test, fclose(file), 0);
#if !defined(_WIN32)
    lh_test_check_eq(test, sigaction(SIGPIPE, &previous_pipe, lh_null), 0);
#endif
}

#if !defined(_WIN32)

static volatile sig_atomic_t interrupted;
static pthread_t main_thread;

lh_void
receive_signal(int number)
{
    (lh_void) number;
    interrupted = interrupted + 1;
}

lh_void
interrupt_later(lh_ptr user)
{
    (lh_void) user;
    (lh_void)(lh_os_thread_sleep(20) && pthread_kill(main_thread, SIGUSR1) == 0);
}

/* Interrupted waits leave both output readiness and captured errors clear. */
lh_void
socket_poll_interruption_preserves_captured_error_and_clears_readiness(lh_test_t *test)
{
    struct sigaction action = {0};
    struct sigaction previous;
    lh_os_thread_t thread;
    lh_os_wake_t wake;

    lh_test_require(test, lh_os_net_init());
    lh_test_require(test, wake_init(&wake));
    lh_os_thread_init(&thread);
    action.sa_handler = receive_signal;
    sigemptyset(&action.sa_mask);
    lh_test_require_eq(test, sigaction(SIGUSR1, &action, &previous), 0);
    interrupted = 0;
    main_thread = pthread_self();
    lh_os_net_socket_poll_t watch = {lh_os_wake_get_handle(&wake), lh_os_net_socket_poll_read, 99};
    lh_os_system_error_set_code(lh_os_system_last_error(), 12345);
    lh_test_check(test, lh_os_thread_start(&thread, interrupt_later, lh_null, -1, 0));
    lh_test_check_eq(test, lh_os_net_socket_poll(&watch, 1, 5000), LH_OS_RESULT_PENDING);
    lh_test_check_eq(test, interrupted, 1);
    lh_test_check_eq(test, watch.ready, 0U);
    lh_test_check_eq(test, lh_os_system_get_last_error_code(), 12345U);
    lh_test_check(test, lh_os_thread_join(&thread));
    lh_test_check_eq(test, sigaction(SIGUSR1, &previous, lh_null), 0);
    lh_os_wake_close(&wake);
    lh_os_net_deinit();
}

#endif /* !defined(_WIN32) */

lh_void
socket_poll_a_wake_entry_is_readable_once_signalled(lh_test_t *test)
{
    lh_os_net_socket_poll_t entry;
    lh_os_wake_t wake;

    lh_test_require(test, lh_os_net_init());
    lh_test_require(test, wake_init(&wake));
    lh_os_wake_get_poll(&wake, &entry);
    lh_test_check_eq(test, lh_os_net_socket_poll_get_handle(&entry), lh_os_wake_get_handle(&wake));
    lh_test_check_eq(test, lh_os_net_socket_poll_get_events(&entry), lh_os_net_socket_poll_read);
    lh_test_check_eq(test, lh_os_net_socket_poll(&entry, 1u, 0u), LH_OS_RESULT_PENDING);
    lh_test_check(test, lh_os_wake_signal(&wake));
    lh_test_check_eq(test, lh_os_net_socket_poll(&entry, 1u, 2000u), 1);
    lh_test_check(test, lh_os_net_socket_poll_is_readable(&entry));
    lh_test_check(test, lh_os_wake_reset(&wake));
    lh_os_wake_close(&wake);
    lh_os_net_deinit();
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(socket_poll, wakes_across_threads_and_coalesces_notifications),
    lh_test_entry_of(socket_poll, supports_more_than_64_active_descriptors),
    lh_test_entry_of(socket_poll, reports_eof_as_readiness),
    lh_test_entry_of(socket_poll,
                     transfers_file_with_explicit_offsets_and_preserves_offset_on_pending),
#if !defined(_WIN32)
    lh_test_entry_of(socket_poll, interruption_preserves_captured_error_and_clears_readiness),
#endif /* !defined(_WIN32) */
    lh_test_entry_of(socket_poll, a_wake_entry_is_readable_once_signalled),
};

const lh_test_list_t lh_os_poll_file_tests = lh_test_list_initializer(entries);
