#include <lh/os/net.h>
#include <lh/os/net/socket.h>
#include <lh/os/system.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/os/deadline.h>
#include <lh/test/os/net/flags.h>
#include <lh/test/os/net/loopback.h>

/* One byte, or the end, or LH_OS_RESULT_PENDING when neither came in time. */
lh_ssize_t
receive_within(lh_os_net_socket_t *self, lh_char_t *byte)
{
    lh_test_os_deadline_t end;
    lh_ssize_t result;

    lh_test_os_deadline_init(&end, LH_TEST_OS_DEADLINE_MS);
    while ((result = lh_os_net_socket_recv(self, byte, 1)) == LH_OS_RESULT_PENDING &&
           lh_test_os_deadline_wait(&end))
    {
    }
    return result;
}

/* A listener on a port of its own, and the sockets that meet over it. */
struct scene
{
    lh_os_net_socket_t listener, client, accepted;
    lh_net_ip4_socket_addr_t address, peer;
};

/* The port of `peer` before anyone is accepted. */
enum
{
    nobody_port = 77
};

lh_void
nonblocking_scene_init(lh_test_t *test, struct scene *self)
{
    self->address = lh_test_os_net_loopback_get_addr(0);
    self->peer = lh_test_os_net_loopback_get_addr(nobody_port);
    lh_os_net_socket_init(&self->listener);
    lh_os_net_socket_init(&self->client);
    lh_os_net_socket_init(&self->accepted);
    lh_test_require(test, lh_os_net_init());
    lh_test_require(test,
                    lh_os_net_socket_open_nonblocking(&self->listener, lh_net_socket_type_tcp));
    lh_test_os_net_check_flags(test, lh_os_net_socket_get_handle(&self->listener));
    lh_test_require(test, lh_os_net_socket_set_reuse_addr(&self->listener, lh_bool_true));
    lh_test_require(test, lh_os_net_socket_bind(&self->listener, &self->address));
    lh_test_require(test, lh_os_net_socket_listen(&self->listener, 4));
    lh_test_require(test, lh_os_net_socket_get_local_addr(&self->listener, &self->address));
    lh_test_require_ne(test, lh_net_ip4_socket_addr_get_port(&self->address), 0u);
}

lh_void
nonblocking_scene_deinit(struct scene *self)
{
    lh_os_net_socket_close(&self->accepted);
    lh_os_net_socket_close(&self->client);
    lh_os_net_socket_close(&self->listener);
    lh_os_net_deinit();
}

lh_bool_t
is_loopback(const lh_net_ip4_socket_addr_t *address)
{
    const lh_net_ip4_socket_addr_t loopback = lh_test_os_net_loopback_get_addr(0);
    lh_net_ip4_t want;
    lh_net_ip4_t ip;

    lh_net_ip4_socket_addr_get_ip(&loopback, &want);
    lh_net_ip4_socket_addr_get_ip(address, &ip);
    return lh_net_ip4_equals(&ip, &want);
}

lh_void
nonblocking_udp_an_exclusive_listener_keeps_its_port(lh_test_t *test)
{
    /* A listener that claimed its address: another socket, even one asking for
       SO_REUSEADDR, must not bind the same address (on Windows it otherwise
       could, and take the connections). */
    lh_net_ip4_socket_addr_t address = lh_test_os_net_loopback_get_addr(0);
    lh_os_net_socket_t listener;
    lh_os_net_socket_t thief;

    lh_os_net_socket_init(&listener);
    lh_os_net_socket_init(&thief);
    lh_test_require(test, lh_os_net_init());
    lh_test_check(test, lh_os_net_socket_open_nonblocking(&listener, lh_net_socket_type_tcp));
    lh_test_check(test, lh_os_net_socket_set_exclusive_addr(&listener, lh_bool_true));
    lh_test_check(test, lh_os_net_socket_bind(&listener, &address));
    lh_test_check(test, lh_os_net_socket_listen(&listener, 4));
    lh_test_check(test, lh_os_net_socket_get_local_addr(&listener, &address));

    lh_test_check(test, lh_os_net_socket_open_nonblocking(&thief, lh_net_socket_type_tcp));
    lh_test_check(test, lh_os_net_socket_set_reuse_addr(&thief, lh_bool_true));
    lh_test_check(test, !lh_os_net_socket_bind(&thief, &address));
    lh_os_net_socket_close(&thief);
    lh_os_net_socket_close(&listener);
    lh_os_net_deinit();
}

lh_void
nonblocking_udp_an_exclusive_datagram_socket_keeps_its_port(lh_test_t *test)
{
    /* The same for UDP: on Linux two sockets that both ask for SO_REUSEADDR
       share a datagram port, so the claimed one must not carry the flag. */
    lh_net_ip4_socket_addr_t address = lh_test_os_net_loopback_get_addr(0);
    lh_os_net_socket_t owner;
    lh_os_net_socket_t thief;

    lh_os_net_socket_init(&owner);
    lh_os_net_socket_init(&thief);
    lh_test_require(test, lh_os_net_init());
    lh_test_check(test, lh_os_net_socket_open(&owner, lh_net_socket_type_udp));
    lh_test_check(test, lh_os_net_socket_set_exclusive_addr(&owner, lh_bool_true));
    lh_test_check(test, lh_os_net_socket_bind(&owner, &address));
    lh_test_check(test, lh_os_net_socket_get_local_addr(&owner, &address));

    lh_test_check(test, lh_os_net_socket_open(&thief, lh_net_socket_type_udp));
    lh_test_check(test, lh_os_net_socket_set_reuse_addr(&thief, lh_bool_true));
    lh_test_check(test, !lh_os_net_socket_bind(&thief, &address));
    lh_os_net_socket_close(&thief);
    lh_os_net_socket_close(&owner);
    lh_os_net_deinit();
}

lh_void
nonblocking_udp_opens_with_noninheritable_handle(lh_test_t *test)
{
    lh_os_net_socket_t socket;

    lh_os_net_socket_init(&socket);
    lh_test_require(test, lh_os_net_init());
    lh_test_check(test, lh_os_net_socket_open_nonblocking(&socket, lh_net_socket_type_udp));
    lh_test_os_net_check_flags(test, lh_os_net_socket_get_handle(&socket));
    lh_os_net_socket_close(&socket);
    lh_os_net_deinit();
}

lh_void
nonblocking_socket_empty_accept_preserves_destination_peer_and_error(lh_test_t *test)
{
    struct scene s;

    nonblocking_scene_init(test, &s);
    lh_os_system_error_set_code(lh_os_system_last_error(), 12345);
    lh_test_check(test, !lh_os_net_socket_accept_nonblocking(&s.listener, &s.accepted, &s.peer));
    lh_test_check_eq(test, lh_os_system_get_last_error_code(), 12345u);
    lh_test_check(test, !lh_os_net_socket_is_valid(&s.accepted));
    lh_test_check_eq(test, lh_net_ip4_socket_addr_get_port(&s.peer), nobody_port);
    lh_test_check(test, is_loopback(&s.peer));
    nonblocking_scene_deinit(&s);
}

lh_void
nonblocking_socket_accepts_peer_with_nonblocking_io_and_bidirectional_data(lh_test_t *test)
{
    struct scene s;
    lh_char_t byte = 0;

    nonblocking_scene_init(test, &s);
    lh_os_net_socket_t *read[] = {&s.listener};
    lh_test_require(test, lh_os_net_socket_open(&s.client, lh_net_socket_type_tcp));
    lh_test_require(test, lh_os_net_socket_connect(&s.client, &s.address));
    lh_test_require_gt(test, lh_os_net_socket_wait(read, 1, lh_null, 0, 5000), 0);
    lh_test_require(test, lh_os_net_socket_accept_nonblocking(&s.listener, &s.accepted, &s.peer));
    lh_test_os_net_check_flags(test, lh_os_net_socket_get_handle(&s.accepted));
    lh_test_check(test, is_loopback(&s.peer));
    lh_test_require(test, lh_os_net_socket_get_local_addr(&s.client, &s.address));
    lh_test_check_eq(test, lh_net_ip4_socket_addr_get_port(&s.peer),
                     lh_net_ip4_socket_addr_get_port(&s.address));
    lh_os_system_error_set_code(lh_os_system_last_error(), 12345);
    lh_test_check_eq(test, lh_os_net_socket_recv(&s.accepted, &byte, 1), LH_OS_RESULT_PENDING);
    lh_test_check_eq(test, lh_os_system_get_last_error_code(), 12345u);
    lh_test_require_eq(test, lh_os_net_socket_send(&s.client, (lh_ptr) "x", 1), 1);
    lh_test_require_eq(test, receive_within(&s.accepted, &byte), 1);
    lh_test_check_eq(test, byte, 'x');
    lh_test_require_eq(test, lh_os_net_socket_send(&s.accepted, (lh_ptr) "y", 1), 1);
    lh_test_require_eq(test, receive_within(&s.client, &byte), 1);
    lh_test_check_eq(test, byte, 'y');
    lh_os_net_socket_close(&s.client);
    lh_test_check_eq(test, receive_within(&s.accepted, &byte), 0);
    nonblocking_scene_deinit(&s);
}

lh_void
nonblocking_socket_closed_listener_captures_failure_without_creating_destination(lh_test_t *test)
{
    struct scene s;

    nonblocking_scene_init(test, &s);
    lh_os_net_socket_close(&s.listener);
    lh_os_system_error_set_code(lh_os_system_last_error(), 12345);
    lh_test_check(test, !lh_os_net_socket_accept_nonblocking(&s.listener, &s.accepted, &s.peer));
    lh_test_check_ne(test, lh_os_system_get_last_error_code(), 12345u);
    lh_test_check(test, !lh_os_net_socket_is_valid(&s.accepted));
    nonblocking_scene_deinit(&s);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(nonblocking_udp, an_exclusive_listener_keeps_its_port),
    lh_test_entry_of(nonblocking_udp, an_exclusive_datagram_socket_keeps_its_port),
    lh_test_entry_of(nonblocking_udp, opens_with_noninheritable_handle),
    lh_test_entry_of(nonblocking_socket, empty_accept_preserves_destination_peer_and_error),
    lh_test_entry_of(nonblocking_socket, accepts_peer_with_nonblocking_io_and_bidirectional_data),
    lh_test_entry_of(nonblocking_socket,
                     closed_listener_captures_failure_without_creating_destination),
};

const lh_test_list_t lh_os_net_nonblocking_tests = lh_test_list_initializer(entries);
