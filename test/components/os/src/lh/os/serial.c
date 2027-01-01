/* Asks a strict C library for the pseudo terminals of POSIX. */
#define _GNU_SOURCE 1

#include <string.h>

#include <lh/core/net/modbus/link.h>
#include <lh/os/serial.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

#if !defined(_WIN32)
#    include <fcntl.h>
#    include <stdlib.h>
#    include <unistd.h>
#endif

lh_void
os_serial_a_port_that_does_not_exist_is_not_opened(lh_test_t *test)
{
    lh_os_serial_t port;

    lh_os_serial_init(&port);
#if defined(_WIN32)
    lh_test_check(test, !lh_os_serial_open(&port, "COM250", 9600, lh_os_serial_parity_even, 1));
#else
    lh_test_check(
        test, !lh_os_serial_open(&port, "/dev/lh-no-such-tty", 9600, lh_os_serial_parity_even, 1));
#endif
    lh_test_check(test, !lh_os_serial_is_open(&port));
    lh_os_serial_close(&port); /* safe on a port that never opened */
}

#if !defined(_WIN32)

/* -- A cable on this machine -----------------------------------------------
   A pseudo-terminal is a pair of ends that behave as the two ends of a serial cable:
   what one writes the other reads, and the "port" end is a tty that takes termios
   like any /dev/ttyUSB0. The port end is opened through lh as a serial port; the
   other end plays the device. */
struct cable
{
    int device;
    const char *port_name;
};

typedef struct cable cable_t;

/* Read exactly @p size bytes the port sent, giving it a second. */

lh_bool_t
cable_read_exactly(const cable_t *self, lh_byte_t *out, size_t size)
{
    size_t have = 0;

    for (int i = 0; i < 1000 && have < size; ++i)
    {
        const ssize_t got = read(self->device, out + have, size - have);

        if (got > 0)
        {
            have += (size_t)got;
        }
        else
        {
            usleep(1000);
        }
    }
    return have == size;
}

lh_void
cable_init(cable_t *self)
{
    const cable_t zero = {0};

    *self = zero;
    self->device = -1;
    self->port_name = lh_null;

    self->device = posix_openpt(O_RDWR | O_NOCTTY);
    if (self->device >= 0 && grantpt(self->device) == 0 && unlockpt(self->device) == 0)
    {
        self->port_name = ptsname(self->device);
    }
}

lh_void
cable_deinit(cable_t *self)
{
    if (self->device >= 0)
    {
        close(self->device);
    }
}

lh_void
os_serial_a_quiet_line_is_pending_and_not_the_end(lh_test_t *test)
{
    cable_t line;

    cable_init(&line);

    lh_test_require_ne(test, line.port_name, lh_null);
    lh_os_serial_t port;
    lh_os_serial_init(&port);
    lh_test_require(test,
                    lh_os_serial_open(&port, line.port_name, 9600, lh_os_serial_parity_even, 1));
    /* Nothing sent: not 0 -- a serial line has no end -- but "nothing yet". */
    lh_byte_t buf[16];
    lh_test_check_eq(test, lh_os_serial_read(&port, buf, sizeof(buf)), LH_IO_PENDING);
    lh_os_serial_close(&port);
    cable_deinit(&line);
}

lh_void
os_serial_bytes_go_both_ways_through_the_stream(lh_test_t *test)
{
    const lh_byte_t hello[] = {0x01, 0x0D, 0x0A, 0x00, 0xFF}; /* a CR and an LF stay bytes */
    lh_byte_t got[sizeof(hello)] = {0};
    lh_ssize_t n = LH_IO_PENDING;

    cable_t line;

    cable_init(&line);
    lh_test_require_ne(test, line.port_name, lh_null);
    lh_os_serial_t port;
    lh_os_serial_init(&port);
    lh_test_require(test,
                    lh_os_serial_open(&port, line.port_name, 115200, lh_os_serial_parity_none, 2));
    lh_io_stream_t stream;
    lh_os_serial_get_stream(&port, &stream);

    lh_test_require_eq(test, lh_io_stream_write(&stream, (lh_ptr)hello, sizeof(hello)),
                       (lh_ssize_t)sizeof(hello));
    lh_test_require(test, cable_read_exactly(&line, got, sizeof(got)));
    /* Raw: nothing translated on the way out. */
    lh_test_check_eq(test, memcmp(got, hello, sizeof(hello)), 0);

    lh_test_require_eq(test, write(line.device, hello, sizeof(hello)), (ssize_t)sizeof(hello));
    memset(got, 0, sizeof(got));
    for (int i = 0; i < 1000 && n == LH_IO_PENDING; ++i)
    {
        n = lh_io_stream_read(&stream, got, sizeof(got));
        if (n == LH_IO_PENDING)
        {
            usleep(1000);
        }
    }
    lh_test_require_eq(test, n, (lh_ssize_t)sizeof(hello));
    /* And nothing translated on the way in. */
    lh_test_check_eq(test, memcmp(got, hello, sizeof(hello)), 0);
    lh_os_serial_close(&port);
    cable_deinit(&line);
}

lh_void
os_serial_a_modbus_rtu_question_is_answered_over_the_port(lh_test_t *test)
{
    /* The PDU of three holding registers, 1, 2 and 3: code, byte count, six bytes. */
    const lh_byte_t pdu[] = {0x03, 0x06, 0x00, 0x01, 0x00, 0x02, 0x00, 0x03};
    lh_mb_link_state_t state = lh_mb_link_waiting;
    const lh_u16_t *values;
    lh_u16_t count = 0;

    cable_t line;

    cable_init(&line);
    lh_test_require_ne(test, line.port_name, lh_null);
    lh_os_serial_t port;
    lh_os_serial_init(&port);
    lh_test_require(test,
                    lh_os_serial_open(&port, line.port_name, 9600, lh_os_serial_parity_even, 1));
    lh_io_stream_t stream;
    lh_os_serial_get_stream(&port, &stream);
    lh_mb_link_t link;
    lh_mb_link_init(&link, &stream, lh_mb_framing_rtu, 1, lh_null, lh_null);

    lh_test_require(test, lh_mb_link_ask(&link, 10, 3));
    /* What arrives at the device is an RTU request: unit, code, address, count and a
       CRC that checks. */
    lh_byte_t request[8];
    lh_test_require(test, cable_read_exactly(&line, request, sizeof(request)));
    lh_test_check_eq(test, request[0], 0x01);
    lh_test_check_eq(test, request[1], LH_MB_FC_READ_HOLDING);
    lh_test_check_eq(test, request[3], 10);
    lh_test_check_eq(test, request[5], 3);
    lh_test_check_eq(test, lh_mb_crc16(request, 6),
                     (lh_u16_t)((lh_u16_t)request[7] << 8 | request[6]));

    lh_byte_t answer[LH_MB_ADU_MAX];
    lh_u16_t answer_length = lh_mb_encode(lh_mb_framing_rtu, 1, 0, pdu, (lh_u16_t)sizeof(pdu),
                                          answer, (lh_u16_t)sizeof(answer));
    lh_test_require_eq(test, write(line.device, answer, answer_length), (ssize_t)answer_length);
    for (int i = 0; i < 1000 && state == lh_mb_link_waiting; ++i)
    {
        state = lh_mb_link_poll(&link, 1000000);
        if (state == lh_mb_link_waiting)
        {
            usleep(1000);
        }
    }
    lh_test_require_eq(test, state, lh_mb_link_answered);
    values = lh_mb_link_take(&link, &count);
    lh_test_require_ne(test, values, lh_null);
    lh_test_require_eq(test, count, 3);
    lh_test_check_eq(test, values[0], 1);
    lh_test_check_eq(test, values[2], 3);
    lh_os_serial_close(&port);
    cable_deinit(&line);
}

#endif /* !_WIN32 */

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_serial, a_port_that_does_not_exist_is_not_opened),
#if !defined(_WIN32)
    lh_test_entry_of(os_serial, a_quiet_line_is_pending_and_not_the_end),
    lh_test_entry_of(os_serial, bytes_go_both_ways_through_the_stream),
    lh_test_entry_of(os_serial, a_modbus_rtu_question_is_answered_over_the_port),
#endif /* !defined(_WIN32) */
};

const lh_test_list_t lh_os_serial_tests = lh_test_list_initializer(entries);
