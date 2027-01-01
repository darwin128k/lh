#include <string.h>

#include <lh/core/io/dgram.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

struct packet_box
{
    char data[64];
    lh_usize_t size;
    lh_net_ip4_socket_addr_t peer;
};

typedef struct packet_box packet_box_t;

lh_ssize_t
packet_box_recv(lh_self_ptr self, lh_ptr buf, lh_usize_t size, lh_net_ip4_socket_addr_t *addr)
{
    packet_box_t *box = (packet_box_t *)self;
    lh_usize_t to_copy = size < box->size ? size : box->size;
    memcpy(buf, box->data, to_copy);
    lh_ptr_deref(addr) = box->peer;
    return (lh_ssize_t)to_copy;
}

lh_ssize_t
packet_box_send(lh_self_ptr self, const lh_ptr buf, lh_usize_t size,
                const lh_net_ip4_socket_addr_t *addr)
{
    packet_box_t *box = (packet_box_t *)self;
    memcpy(box->data, buf, size);
    box->size = size;
    box->peer = lh_ptr_deref(addr);
    return (lh_ssize_t)size;
}

lh_net_ip4_socket_addr_t
loopback_addr(lh_net_port_t port)
{
    lh_net_ip4_t ip;

    lh_net_ip4_init(lh_addr_of(ip), 127, 0, 0, 1);
    lh_net_ip4_socket_addr_t _lh_tmp;
    lh_net_ip4_socket_addr_init(lh_addr_of(_lh_tmp), &ip, port);
    return _lh_tmp;
}

lh_void
io_dgram_make_roundtrip_via_getters(lh_test_t *test)
{
    packet_box_t box = {0};
    lh_io_dgram_reader_t reader = {0};
    lh_io_dgram_writer_t writer = {0};
    lh_io_dgram_reader_init(&reader, &packet_box_recv, &box);
    lh_io_dgram_writer_init(&writer, &packet_box_send, &box);

    lh_io_dgram_t dgram;

    lh_io_dgram_init(lh_addr_of(dgram), &reader, &writer);

    lh_io_dgram_reader_t got_reader;

    lh_io_dgram_get_reader(&dgram, &got_reader);
    lh_io_dgram_writer_t got_writer;

    lh_io_dgram_get_writer(&dgram, &got_writer);
    lh_test_check_eq(test, lh_io_dgram_reader_get_recv_cb(&got_reader), &packet_box_recv);
    lh_test_check_eq(test, lh_io_dgram_writer_get_send_cb(&got_writer), &packet_box_send);
}

lh_void
io_dgram_send_recv_roundtrips_packet_and_address(lh_test_t *test)
{
    packet_box_t box = {0};
    lh_io_dgram_reader_t reader = {0};
    lh_io_dgram_writer_t writer = {0};
    lh_io_dgram_reader_init(&reader, &packet_box_recv, &box);
    lh_io_dgram_writer_init(&writer, &packet_box_send, &box);

    lh_io_dgram_t dgram;

    lh_io_dgram_init(lh_addr_of(dgram), &reader, &writer);
    lh_net_ip4_socket_addr_t dest = loopback_addr(27015);

    lh_ssize_t written = lh_io_dgram_send(&dgram, "ping", 4, &dest);
    lh_test_require_eq(test, written, 4);

    char buf[8] = {0};
    lh_net_ip4_socket_addr_t peer = {0};
    lh_ssize_t n = lh_io_dgram_recv(&dgram, buf, sizeof(buf), &peer);
    lh_test_require_eq(test, n, 4);
    lh_test_check_chars_eq(test, buf, (size_t)n, "ping");
    lh_test_check(test, lh_net_ip4_socket_addr_equals(&peer, &dest));
}

lh_void
io_dgram_reader_recv_copies_one_datagram(lh_test_t *test)
{
    packet_box_t box = {0};
    box.size = 4;
    memcpy(box.data, "ping", 4);
    box.peer = loopback_addr(80);

    lh_io_dgram_reader_t reader = {0};
    lh_io_dgram_reader_init(&reader, &packet_box_recv, &box);

    char buf[8] = {0};
    lh_net_ip4_socket_addr_t peer = {0};
    lh_ssize_t n = lh_io_dgram_reader_recv(&reader, buf, sizeof(buf), &peer);
    lh_test_require_eq(test, n, 4);
    lh_test_check_chars_eq(test, buf, (size_t)n, "ping");
    lh_test_check_eq(test, lh_net_ip4_socket_addr_get_port(&peer), 80U);
}

lh_void
io_dgram_writer_send_stores_one_datagram(lh_test_t *test)
{
    packet_box_t box = {0};
    lh_io_dgram_writer_t writer = {0};
    lh_io_dgram_writer_init(&writer, &packet_box_send, &box);

    lh_net_ip4_socket_addr_t dest = loopback_addr(443);
    lh_test_require_eq(test, lh_io_dgram_writer_send(&writer, "pong", 4, &dest), 4);
    lh_test_check_eq(test, box.size, 4U);
    lh_test_check_chars_eq(test, box.data, 4, "pong");
    lh_test_check(test, lh_net_ip4_socket_addr_equals(&box.peer, &dest));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(io_dgram_make, roundtrip_via_getters),
    lh_test_entry_of(io_dgram_send_recv, roundtrips_packet_and_address),
    lh_test_entry_of(io_dgram_reader_recv, copies_one_datagram),
    lh_test_entry_of(io_dgram_writer_send, stores_one_datagram),
};

const lh_test_list_t lh_core_io_dgram_tests = lh_test_list_initializer(entries);
