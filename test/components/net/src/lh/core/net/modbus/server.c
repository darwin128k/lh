#include <string.h>

#include <lh/core/net/modbus/server.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/random.h>

/* -- A server on a pair of queues -------------------------------------------
   What the master writes is what the server reads, and the other way round. No
   process, no line, no clock but the test's own: every request below is built by
   hand byte for byte, or asked by an LH link on the other end of the pipe. */

/* Bytes on their way, in order. */
struct pipe
{
    lh_byte_t bytes[1024];
    lh_usize_t first;
    lh_usize_t count;
};

typedef struct pipe pipe_t;

lh_void
pipe_put(struct pipe *self, lh_byte_t byte)
{
    self->bytes[(self->first + self->count) % sizeof(self->bytes)] = byte;
    ++self->count;
}

lh_byte_t
pipe_take(struct pipe *self)
{
    const lh_byte_t byte = self->bytes[self->first];

    self->first = (self->first + 1U) % sizeof(self->bytes);
    --self->count;
    return byte;
}

struct pipe_end
{
    struct pipe *in;
    struct pipe *out;
    lh_usize_t chunk; /* 0: everything at once; else at most this much per read */
    lh_bool_t closed;
    lh_ssize_t send_result; /* 0: normal; else what the next write returns, once */
};

typedef struct pipe_end pipe_end_t;

lh_ssize_t
end_read(lh_self_ptr self, lh_ptr bytes, lh_usize_t cap)
{
    struct pipe_end *e = (struct pipe_end *)self;

    if (e->closed)
    {
        return 0;
    }
    lh_usize_t take = e->in->count < cap ? e->in->count : cap;
    if (e->chunk != 0 && take > e->chunk)
    {
        take = e->chunk;
    }
    if (take == 0)
    {
        return LH_IO_PENDING;
    }
    for (lh_usize_t i = 0; i < take; ++i)
    {
        ((lh_byte_t *)bytes)[i] = pipe_take(e->in);
    }
    return (lh_ssize_t)take;
}

lh_ssize_t
end_write(lh_self_ptr self, const lh_ptr bytes, lh_usize_t length)
{
    struct pipe_end *e = (struct pipe_end *)self;

    if (e->send_result != 0)
    {
        const lh_ssize_t r = e->send_result;
        e->send_result = 0;
        return r;
    }
    if (length > sizeof(e->out->bytes) - e->out->count)
    {
        return LH_IO_PENDING;
    }
    for (lh_usize_t i = 0; i < length; ++i)
    {
        pipe_put(e->out, ((const lh_byte_t *)bytes)[i]);
    }
    return (lh_ssize_t)length;
}

lh_io_stream_t
stream_of(struct pipe_end *e)
{
    lh_io_reader_t reader;
    lh_io_reader_init(&reader, end_read, e);
    lh_io_writer_t writer;
    lh_io_writer_init(&writer, end_write, e);
    lh_io_stream_t stream;
    lh_io_stream_init(&stream, &reader, &writer);
    return stream;
}

enum
{
    registers_max = 65536
};

/* The device the server fronts: 65536 holding registers, input registers that are
   arithmetic, and a switch that makes it refuse. */
struct device
{
    lh_u16_t holding[registers_max];
    lh_u8_t refuse;
    int reads;
    int writes;
};

typedef struct device device_t;

lh_void
device_init(struct device *self)
{
    for (lh_u32_t a = 0; a < registers_max; ++a)
    {
        self->holding[a] = (lh_u16_t)(a * 3U);
    }
    self->refuse = 0;
    self->reads = 0;
    self->writes = 0;
}

lh_u8_t
device_read(lh_ptr owner, lh_u8_t fc, lh_u16_t address, lh_u16_t count, lh_u16_t *values)
{
    struct device *d = (struct device *)owner;

    ++d->reads;
    if (d->refuse != 0)
    {
        return d->refuse;
    }
    for (lh_u16_t i = 0; i < count; ++i)
    {
        const lh_u32_t a = (lh_u32_t)address + i;
        values[i] = fc == LH_MB_FC_READ_HOLDING ? d->holding[a] : (lh_u16_t)(a ^ 0x5A5AU);
    }
    return 0;
}

lh_u8_t
device_write(lh_ptr owner, lh_u16_t address, lh_u16_t count, const lh_u16_t *values)
{
    struct device *d = (struct device *)owner;

    ++d->writes;
    if (d->refuse != 0)
    {
        return d->refuse;
    }
    for (lh_u16_t i = 0; i < count; ++i)
    {
        d->holding[(lh_u32_t)address + i] = values[i];
    }
    return 0;
}

struct bench
{
    struct pipe to_server;
    struct pipe to_master;
    struct pipe_end server_end;
    struct pipe_end master_end;
    lh_io_stream_t server_stream;
    lh_io_stream_t master_stream;
    struct device dev;
    lh_mb_server_t server;
    lh_u64_t now;
};

typedef struct bench bench_t;

lh_u64_t
bench_clock(lh_ptr self)
{
    return ((struct bench *)self)->now;
}

lh_void
bench_init(struct bench *self, lh_mb_framing_t framing)
{
    memset(self, 0, sizeof(*self));
    self->server_end.in = &self->to_server;
    self->server_end.out = &self->to_master;
    self->master_end.in = &self->to_master;
    self->master_end.out = &self->to_server;
    self->server_stream = stream_of(&self->server_end);
    self->master_stream = stream_of(&self->master_end);
    device_init(&self->dev);
    self->now = 1000000;
    lh_mb_server_init(&self->server, &self->server_stream, framing, 17, device_read, device_write,
                      &self->dev, bench_clock, self);
}

/* The bytes reach the server. */
lh_void
bench_put(struct bench *self, lh_test_block_t bytes)
{
    for (lh_usize_t i = 0; i < bytes.size; ++i)
    {
        pipe_put(&self->to_server, bytes.data[i]);
    }
}

/* What the server has answered so far. */
lh_test_block_t
bench_take(struct bench *self)
{
    lh_test_block_t out;

    lh_test_block_clear(&out);
    while (self->to_master.count != 0)
    {
        lh_test_block_append_byte(&out, pipe_take(&self->to_master));
    }
    return out;
}

/* An RTU frame: @p body, then its CRC low byte first. */
lh_test_block_t
rtu(lh_test_block_t body)
{
    const lh_u16_t crc = lh_mb_crc16(body.data, (lh_u16_t)body.size);

    lh_test_block_append_byte(&body, (lh_byte_t)(crc & 0xFF));
    lh_test_block_append_byte(&body, (lh_byte_t)(crc >> 8));
    return body;
}

/* An MBAP frame for transaction @p tx. */
lh_test_block_t
mbap(lh_u16_t tx, lh_u8_t unit, lh_test_block_t pdu)
{
    const lh_usize_t length = pdu.size + 1U;
    lh_test_block_t out = lh_test_block_of((lh_byte_t)(tx >> 8), (lh_byte_t)tx, 0, 0,
                                           (lh_byte_t)(length >> 8), (lh_byte_t)length, unit);

    lh_test_block_append(&out, pdu.data, pdu.size);
    return out;
}

/* -- The wire bricks -------------------------------------------------------- */

lh_void
lh_mb_server_wire_a_request_says_how_long_it_is(lh_test_t *test)
{
    const lh_byte_t read[] = {17, 0x03, 0, 0, 0, 1};
    const lh_byte_t write_many[] = {17, 0x10, 0, 0, 0, 2, 4};
    const lh_byte_t unknown[] = {17, 0x2B, 0x0E};

    /* Not even the code yet. */
    lh_test_check_eq(test, lh_mb_rtu_request_length(read, 1), 0);
    lh_test_check_eq(test, lh_mb_rtu_request_length(read, 2), 8);
    /* The byte count is the seventh byte. */
    lh_test_check_eq(test, lh_mb_rtu_request_length(write_many, 6), 0);
    lh_test_check_eq(test, lh_mb_rtu_request_length(write_many, 7), 9 + 4);
    /* A code nobody here can size. */
    lh_test_check_eq(test, lh_mb_rtu_request_length(unknown, 3), 0);
    lh_test_check_eq(test, lh_mb_rtu_request_length(lh_null, 8), 0);
    lh_test_check(test, lh_mb_is_fc_supported(LH_MB_FC_WRITE_ONE));
    lh_test_check(test, !lh_mb_is_fc_supported(0x01));
}

lh_void
lh_mb_server_wire_a_refusal_is_two_bytes(lh_test_t *test)
{
    lh_byte_t pdu[2];

    lh_test_check_eq(
        test,
        lh_mb_build_pdu_exception(pdu, 2, LH_MB_FC_READ_INPUT, LH_MB_EXCEPTION_ILLEGAL_ADDRESS), 2);
    lh_test_check_eq(test, pdu[0], 0x84);
    lh_test_check_eq(test, pdu[1], 0x02);
    lh_test_check_eq(test, lh_mb_build_pdu_exception(pdu, 1, 0x03, 0x02), 0);
}

lh_void
lh_mb_server_wire_a_read_answer_is_read_back_by_the_parser(lh_test_t *test)
{
    const lh_u16_t values[3] = {0x0102, 0xFFFF, 0};
    lh_byte_t pdu[8];
    lh_u16_t back[3] = {0};
    lh_u16_t got = 0;

    lh_test_require_eq(
        test, lh_mb_build_pdu_read_answer(pdu, sizeof(pdu), LH_MB_FC_READ_HOLDING, values, 3), 8);
    lh_test_check_eq(test,
                     lh_mb_parse_pdu(pdu, 8, LH_MB_FC_READ_HOLDING, 3, back, 3, &got, lh_null),
                     lh_mb_status_ok);
    lh_test_check_eq(test, memcmp(back, values, sizeof(values)), 0);
    /* One byte short. */
    lh_test_check_eq(test, lh_mb_build_pdu_read_answer(pdu, 7, LH_MB_FC_READ_HOLDING, values, 3),
                     0);
    lh_test_check_eq(
        test, lh_mb_build_pdu_read_answer(pdu, sizeof(pdu), LH_MB_FC_READ_HOLDING, values, 0), 0);
}

/* -- RTU, request by request ------------------------------------------------- */

lh_void
lh_mb_server_a_read_is_answered_with_the_registers(lh_test_t *test)
{
    struct bench b;
    bench_init(&b, lh_mb_framing_rtu);

    bench_put(&b, rtu(lh_test_block_of(17, 0x03, 0x00, 0x0A, 0x00, 0x02)));
    lh_test_require_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_answered);
    lh_test_check_block_eq(test, bench_take(&b),
                           rtu(lh_test_block_of(17, 0x03, 0x04, 0x00, 30, 0x00, 33)));
    lh_test_check_eq(test, lh_mb_server_counters_get_answered(lh_mb_server_get_counters(&b.server)),
                     1U);
}

lh_void
lh_mb_server_an_input_read_reads_the_input_registers(lh_test_t *test)
{
    struct bench b;
    bench_init(&b, lh_mb_framing_rtu);

    bench_put(&b, rtu(lh_test_block_of(17, 0x04, 0xFF, 0xFF, 0x00, 0x01)));
    lh_test_require_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_answered);
    lh_test_check_block_eq(test, bench_take(&b), rtu(lh_test_block_of(17, 0x04, 0x02, 0xA5, 0xA5)));
}

lh_void
lh_mb_server_a_single_write_is_stored_and_echoed_whole(lh_test_t *test)
{
    struct bench b;
    bench_init(&b, lh_mb_framing_rtu);
    const lh_test_block_t request = rtu(lh_test_block_of(17, 0x06, 0x12, 0x34, 0xBE, 0xEF));

    bench_put(&b, request);
    lh_test_require_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_answered);
    lh_test_check_block_eq(test, bench_take(&b), request);
    lh_test_check_eq(test, b.dev.holding[0x1234], 0xBEEF);
}

lh_void
lh_mb_server_a_write_of_many_is_stored_and_its_head_echoed(lh_test_t *test)
{
    struct bench b;
    bench_init(&b, lh_mb_framing_rtu);

    bench_put(
        &b, rtu(lh_test_block_of(17, 0x10, 0x00, 0x05, 0x00, 0x02, 0x04, 0x11, 0x22, 0x33, 0x44)));
    lh_test_require_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_answered);
    lh_test_check_block_eq(test, bench_take(&b),
                           rtu(lh_test_block_of(17, 0x10, 0x00, 0x05, 0x00, 0x02)));
    lh_test_check_eq(test, b.dev.holding[5], 0x1122);
    lh_test_check_eq(test, b.dev.holding[6], 0x3344);
}

lh_void
lh_mb_server_the_widest_requests_the_protocol_allows(lh_test_t *test)
{
    struct bench b;
    bench_init(&b, lh_mb_framing_rtu);

    bench_put(&b, rtu(lh_test_block_of(17, 0x03, 0xFF, 0x83, 0x00, 125)));
    lh_test_require_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_answered);
    /* Unit, code, byte count, 250 bytes, CRC. */
    lh_test_check_eq(test, bench_take(&b).size, 255U);

    lh_test_block_t write = lh_test_block_of(17, 0x10, 0xFF, 0x85, 0x00, 123, 246);
    for (int i = 0; i < 246; ++i)
    {
        lh_test_block_append_byte(&write, 0x5A);
    }
    bench_put(&b, rtu(write));
    lh_test_require_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_answered);
    lh_test_check_eq(test, b.dev.holding[65535], 0x5A5A);
}

lh_void
lh_mb_server_what_the_protocol_forbids_is_refused_with_its_own_exception(lh_test_t *test)
{
    const struct
    {
        lh_byte_t request[11];
        lh_usize_t size;
        lh_byte_t code;
    } cases[] = {
        {{17, 0x03, 0x00, 0x00, 0x00, 0x00}, 6, 0x03},                    /* count 0 */
        {{17, 0x03, 0x00, 0x00, 0x00, 126}, 6, 0x03},                     /* count 126 */
        {{17, 0x04, 0xFF, 0xFF, 0x00, 0x02}, 6, 0x02},                    /* past 65535 */
        {{17, 0x10, 0x00, 0x00, 0x00, 124, 248}, 7, 0x03},                /* write 124 */
        {{17, 0x10, 0x00, 0x00, 0x00, 0x02, 0x02, 0x00, 0x01}, 9, 0x03},  /* byte count 2 for 2 */
        {{17, 0x10, 0xFF, 0xFF, 0x00, 0x02, 0x04, 0, 1, 0, 2}, 11, 0x02}, /* write past 65535 */
        {{17, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00}, 7, 0x03},              /* write 0 */
    };

    for (lh_usize_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        const lh_byte_t code = cases[i].request[1];
        struct bench b;
        bench_init(&b, lh_mb_framing_rtu);
        lh_test_block_t request = lh_test_block_from(cases[i].request, cases[i].size);
        if (code == 0x10)
        {
            lh_test_block_resize(&request, 7U + cases[i].request[6]);
        }
        bench_put(&b, rtu(request));
        lh_test_at(test, code);
        lh_test_require_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_refused);
        lh_test_check_block_eq(test, bench_take(&b),
                               rtu(lh_test_block_of(17, (lh_byte_t)(code | 0x80), cases[i].code)));
        /* The application is never asked. */
        lh_test_check_eq(test, b.dev.reads + b.dev.writes, 0);
    }
}

lh_void
lh_mb_server_the_application_refuses_with_its_own_code(lh_test_t *test)
{
    struct bench b;
    bench_init(&b, lh_mb_framing_rtu);

    b.dev.refuse = LH_MB_EXCEPTION_DEVICE_BUSY;
    bench_put(&b, rtu(lh_test_block_of(17, 0x03, 0x00, 0x00, 0x00, 0x01)));
    lh_test_require_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_refused);
    lh_test_check_block_eq(test, bench_take(&b), rtu(lh_test_block_of(17, 0x83, 0x06)));
    bench_put(&b, rtu(lh_test_block_of(17, 0x06, 0x00, 0x00, 0x00, 0x01)));
    lh_test_require_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_refused);
    lh_test_check_block_eq(test, bench_take(&b), rtu(lh_test_block_of(17, 0x86, 0x06)));
}

lh_void
lh_mb_server_a_server_with_no_map_refuses_as_an_illegal_function(lh_test_t *test)
{
    struct bench b;
    bench_init(&b, lh_mb_framing_rtu);

    lh_mb_server_set_read(&b.server, lh_null);
    lh_mb_server_set_write(&b.server, lh_null);
    bench_put(&b, rtu(lh_test_block_of(17, 0x03, 0x00, 0x00, 0x00, 0x01)));
    lh_test_require_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_refused);
    lh_test_check_block_eq(test, bench_take(&b), rtu(lh_test_block_of(17, 0x83, 0x01)));
    bench_put(&b, rtu(lh_test_block_of(17, 0x10, 0x00, 0x00, 0x00, 0x01, 0x02, 0x00, 0x01)));
    lh_test_require_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_refused);
    lh_test_check_block_eq(test, bench_take(&b), rtu(lh_test_block_of(17, 0x90, 0x01)));
}

lh_void
lh_mb_server_another_units_request_is_stepped_over_and_ours_behind_it_served(lh_test_t *test)
{
    struct bench b;
    bench_init(&b, lh_mb_framing_rtu);

    bench_put(&b, rtu(lh_test_block_of(18, 0x03, 0x00, 0x00, 0x00, 0x01)));
    bench_put(&b, rtu(lh_test_block_of(17, 0x03, 0x00, 0x01, 0x00, 0x01)));
    lh_test_check_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_ignored);
    /* Not ours to answer. */
    lh_test_check_eq(test, bench_take(&b).size, 0U);
    lh_test_check_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_answered);
    lh_test_check_block_eq(test, bench_take(&b), rtu(lh_test_block_of(17, 0x03, 0x02, 0x00, 3)));
}

lh_void
lh_mb_server_a_broadcast_write_is_done_and_not_answered(lh_test_t *test)
{
    struct bench b;
    bench_init(&b, lh_mb_framing_rtu);

    bench_put(&b, rtu(lh_test_block_of(0, 0x06, 0x00, 0x09, 0x12, 0x34)));
    lh_test_check_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_broadcast);
    lh_test_check_eq(test, bench_take(&b).size, 0U);
    lh_test_check_eq(test, b.dev.holding[9], 0x1234);
    bench_put(&b, rtu(lh_test_block_of(0, 0x03, 0x00, 0x09, 0x00, 0x01)));
    lh_test_check_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_broadcast);
    lh_test_check_eq(test, bench_take(&b).size, 0U);
    /* A read to everybody has nobody to answer. */
    lh_test_check_eq(test, b.dev.reads, 0);
}

lh_void
lh_mb_server_a_bad_crc_is_dropped_unanswered_and_the_next_request_served(lh_test_t *test)
{
    struct bench b;
    bench_init(&b, lh_mb_framing_rtu);
    lh_test_block_t bad = rtu(lh_test_block_of(17, 0x06, 0x00, 0x09, 0x12, 0x34));

    bad.data[4] ^= 0x01;
    bench_put(&b, bad);
    lh_test_check_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_broken);
    lh_test_check_eq(test, bench_take(&b).size, 0U);
    /* A broken write is not done. */
    lh_test_check_eq(test, b.dev.writes, 0);
    bench_put(&b, rtu(lh_test_block_of(17, 0x03, 0x00, 0x00, 0x00, 0x01)));
    lh_test_check_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_answered);
}

lh_void
lh_mb_server_a_request_in_pieces_is_served_when_whole(lh_test_t *test)
{
    struct bench b;
    bench_init(&b, lh_mb_framing_rtu);
    const lh_test_block_t request =
        rtu(lh_test_block_of(17, 0x10, 0x00, 0x00, 0x00, 0x01, 0x02, 0xAB, 0xCD));

    b.server_end.chunk = 1;
    bench_put(&b, request);
    for (size_t i = 0; i + 1 < request.size; ++i)
    {
        lh_test_at(test, i);
        lh_test_require_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_idle);
    }
    lh_test_check_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_answered);
    lh_test_check_eq(test, b.dev.holding[0], 0xABCD);
}

lh_void
lh_mb_server_silence_inside_a_request_breaks_it(lh_test_t *test)
{
    struct bench b;
    bench_init(&b, lh_mb_framing_rtu);
    const lh_test_block_t request = rtu(lh_test_block_of(17, 0x06, 0x00, 0x09, 0x12, 0x34));

    lh_mb_server_set_gap_us(&b.server, 4000);
    bench_put(&b, lh_test_block_from(request.data, 4U));
    lh_test_check_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_idle);
    b.now += 5000;
    bench_put(&b, lh_test_block_from(request.data + 4, request.size - 4U));
    lh_test_check_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_idle);
    lh_test_check_eq(test, b.dev.writes, 0);
    lh_test_check_eq(test, lh_mb_server_counters_get_broken(lh_mb_server_get_counters(&b.server)),
                     1U);
}

lh_void
lh_mb_server_an_unknown_code_is_refused_at_the_silence(lh_test_t *test)
{
    struct bench b;
    bench_init(&b, lh_mb_framing_rtu);

    lh_mb_server_set_gap_us(&b.server, 4000);
    bench_put(&b, rtu(lh_test_block_of(17, 0x2B, 0x0E, 0x01, 0x00)));
    /* Not until the line is quiet. */
    lh_test_check_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_idle);
    b.now += 5000;
    lh_test_check_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_refused);
    lh_test_check_block_eq(test, bench_take(&b), rtu(lh_test_block_of(17, 0xAB, 0x01)));
}

lh_void
lh_mb_server_an_unknown_code_with_no_silence_to_end_it_is_dropped(lh_test_t *test)
{
    struct bench b;
    bench_init(&b, lh_mb_framing_rtu);

    bench_put(&b, rtu(lh_test_block_of(17, 0x01, 0x00, 0x00, 0x00, 0x08)));
    lh_test_check_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_broken);
    lh_test_check_eq(test, lh_mb_server_get_held(&b.server), 0);
    bench_put(&b, rtu(lh_test_block_of(17, 0x03, 0x00, 0x00, 0x00, 0x01)));
    /* And the server is not stuck. */
    lh_test_check_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_answered);
}

lh_void
lh_mb_server_a_byte_count_no_frame_can_hold_is_dropped(lh_test_t *test)
{
    struct bench b;
    bench_init(&b, lh_mb_framing_rtu);

    bench_put(&b, lh_test_block_of(17, 0x10, 0x00, 0x00, 0x00, 0x7F, 0xFE));
    lh_test_check_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_broken);
    lh_test_check_eq(test, lh_mb_server_get_held(&b.server), 0);
}

lh_void
lh_mb_server_a_full_send_buffer_loses_the_stream(lh_test_t *test)
{
    struct bench b;
    bench_init(&b, lh_mb_framing_rtu);

    b.server_end.send_result = 3; /* three bytes of seven */
    bench_put(&b, rtu(lh_test_block_of(17, 0x03, 0x00, 0x00, 0x00, 0x01)));
    lh_test_check_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_lost);
}

lh_void
lh_mb_server_the_end_of_the_stream_is_lost_and_a_new_one_is_served(lh_test_t *test)
{
    struct bench b;
    bench_init(&b, lh_mb_framing_mbap);

    b.server_end.closed = lh_bool_true;
    lh_test_check_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_lost);
    b.server_end.closed = lh_bool_false;
    lh_mb_server_set_stream(&b.server, &b.server_stream);
    bench_put(&b, mbap(1, 17, lh_test_block_of(0x03, 0x00, 0x00, 0x00, 0x01)));
    lh_test_check_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_answered);
}

/* -- Modbus TCP --------------------------------------------------------------- */

lh_void
lh_mb_server_mbap_the_answer_carries_the_transaction_id(lh_test_t *test)
{
    struct bench b;
    bench_init(&b, lh_mb_framing_mbap);

    bench_put(&b, mbap(0xBEEF, 17, lh_test_block_of(0x03, 0x00, 0x0A, 0x00, 0x01)));
    lh_test_require_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_answered);
    lh_test_check_block_eq(test, bench_take(&b),
                           mbap(0xBEEF, 17, lh_test_block_of(0x03, 0x02, 0x00, 30)));
}

lh_void
lh_mb_server_mbap_requests_that_come_together_are_served_one_by_one(lh_test_t *test)
{
    struct bench b;
    bench_init(&b, lh_mb_framing_mbap);

    bench_put(&b, mbap(1, 17, lh_test_block_of(0x03, 0x00, 0x00, 0x00, 0x01)));
    bench_put(&b, mbap(2, 0xFF, lh_test_block_of(0x06, 0x00, 0x00, 0x00, 0x07)));
    bench_put(&b, mbap(3, 0, lh_test_block_of(0x03, 0x00, 0x00, 0x00, 0x01)));
    lh_test_check_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_answered);
    /* Unit 255 is the server itself. */
    lh_test_check_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_answered);
    /* And over TCP so is 0. */
    lh_test_check_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_answered);
    lh_test_block_t want = mbap(1, 17, lh_test_block_of(0x03, 0x02, 0x00, 0x00));
    const lh_test_block_t two = mbap(2, 0xFF, lh_test_block_of(0x06, 0x00, 0x00, 0x00, 0x07));
    const lh_test_block_t three = mbap(3, 0, lh_test_block_of(0x03, 0x02, 0x00, 0x07));
    lh_test_block_append(&want, two.data, two.size);
    lh_test_block_append(&want, three.data, three.size);
    lh_test_check_block_eq(test, bench_take(&b), want);
}

lh_void
lh_mb_server_mbap_a_header_that_is_not_modbus_loses_the_stream(lh_test_t *test)
{
    struct bench b;
    bench_init(&b, lh_mb_framing_mbap);

    bench_put(&b, lh_test_block_of(0x00, 0x01, 0x00, 0x01, 0x00, 0x06, 17, 0x03, 0, 0, 0, 1));
    lh_test_check_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_lost);
}

lh_void
lh_mb_server_mbap_an_unknown_code_is_refused_at_once(lh_test_t *test)
{
    struct bench b;
    bench_init(&b, lh_mb_framing_mbap);

    bench_put(&b, mbap(9, 17, lh_test_block_of(0x2B, 0x0E, 0x01, 0x00)));
    /* The header gives the length. */
    lh_test_check_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_refused);
    lh_test_check_block_eq(test, bench_take(&b), mbap(9, 17, lh_test_block_of(0xAB, 0x01)));
}

lh_void
lh_mb_server_mbap_another_unit_is_not_answered(lh_test_t *test)
{
    struct bench b;
    bench_init(&b, lh_mb_framing_mbap);

    bench_put(&b, mbap(4, 5, lh_test_block_of(0x03, 0x00, 0x00, 0x00, 0x01)));
    lh_test_check_eq(test, lh_mb_server_poll(&b.server), lh_mb_server_ignored);
    lh_test_check_eq(test, bench_take(&b).size, 0U);
}

/* -- An LH link on the other end -------------------------------------------- */

/* Poll both ends until the link stops waiting. */
lh_mb_link_state_t
exchange(struct bench *b, lh_mb_link_t *link)
{
    lh_mb_link_state_t state = lh_mb_link_waiting;

    for (int i = 0; i < 1000 && state == lh_mb_link_waiting; ++i)
    {
        (lh_void) lh_mb_server_poll(&b->server);
        state = lh_mb_link_poll(link, 1000000);
        b->now += 100;
    }
    return state;
}

/* Five thousand questions of every kind; the answers agree with the map. */
lh_void
ask_at_random(lh_test_t *test, lh_mb_framing_t framing, lh_u32_t seed)
{
    struct bench b;
    bench_init(&b, framing);
    lh_mb_link_t link;
    lh_test_random_t rng;
    lh_test_random_init(&rng, seed);
    lh_u16_t count = 0;

    lh_mb_link_init(&link, &b.master_stream, framing, 17, bench_clock, &b);
    b.master_end.chunk = 7; /* bytes arrive in pieces, never a frame at a time */
    b.server_end.chunk = 5;
    for (int step = 0; step < 5000; ++step)
    {
        const int what = (int)(lh_test_random_next(&rng) % 4U);
        const lh_u16_t n = (lh_u16_t)(1U + lh_test_random_next(&rng) % (what == 2 ? 123U : 125U));
        const lh_u16_t address = (lh_u16_t)(lh_test_random_next(&rng) % (65536U - n + 1U));

        if (what <= 1)
        {
            const lh_u8_t fc = what == 0 ? LH_MB_FC_READ_HOLDING : LH_MB_FC_READ_INPUT;
            lh_mb_link_set_fc(&link, fc);
            lh_test_require(test, lh_mb_link_ask(&link, address, n));
            lh_test_at(test, step);
            lh_test_require_eq(test, exchange(&b, &link), lh_mb_link_answered);
            const lh_u16_t *values = lh_mb_link_take(&link, &count);
            lh_test_require_eq(test, count, n);
            for (lh_u16_t i = 0; i < n; ++i)
            {
                const lh_u32_t a = (lh_u32_t)address + i;
                lh_test_at(test, step);
                lh_test_at(test, a);
                lh_test_require_eq(test, values[i],
                                   fc == LH_MB_FC_READ_HOLDING ? b.dev.holding[a]
                                                               : (lh_u16_t)(a ^ 0x5A5AU));
            }
        }
        else if (what == 2)
        {
            lh_u16_t words[LH_MB_WRITE_MAX];
            for (lh_u16_t i = 0; i < n; ++i)
            {
                words[i] = (lh_u16_t)lh_test_random_next(&rng);
            }
            lh_test_require(test, lh_mb_link_write(&link, address, words, n));
            lh_test_at(test, step);
            lh_test_require_eq(test, exchange(&b, &link), lh_mb_link_answered);
            lh_test_require_eq(test, memcmp(words, &b.dev.holding[address], n * sizeof(words[0])),
                               0);
        }
        else
        {
            const lh_u16_t value = (lh_u16_t)lh_test_random_next(&rng);
            lh_test_require(test, lh_mb_link_write_one(&link, address, value));
            lh_test_at(test, step);
            lh_test_require_eq(test, exchange(&b, &link), lh_mb_link_answered);
            lh_test_require_eq(test, b.dev.holding[address], value);
        }
        lh_mb_link_release(&link);
    }
    const lh_mb_server_counters_t *c = lh_mb_server_get_counters(&b.server);
    lh_test_check_eq(test, lh_mb_server_counters_get_answered(c), 5000U);
    lh_test_check_eq(test,
                     lh_mb_server_counters_get_broken(c) + lh_mb_server_counters_get_refused(c) +
                         lh_mb_server_counters_get_ignored(c),
                     0U);
}

lh_void
lh_mb_server_with_link_five_thousand_random_rtu_questions_agree_with_the_map(lh_test_t *test)
{
    ask_at_random(test, lh_mb_framing_rtu, 3U);
}

lh_void
lh_mb_server_with_link_five_thousand_random_mbap_questions_agree_with_the_map(lh_test_t *test)
{
    ask_at_random(test, lh_mb_framing_mbap, 5U);
}

/* The device refuses and the link says so. */
lh_void
refuse_to_link(lh_test_t *test, lh_mb_framing_t framing)
{
    struct bench b;
    bench_init(&b, framing);
    lh_mb_link_t link;

    lh_mb_link_init(&link, &b.master_stream, framing, 17, bench_clock, &b);
    lh_test_require(test, lh_mb_link_ask(&link, 65535, 1));
    lh_test_require_eq(test, exchange(&b, &link), lh_mb_link_answered);
    lh_mb_link_release(&link);
    b.dev.refuse = LH_MB_EXCEPTION_DEVICE_BUSY;
    lh_test_require(test, lh_mb_link_write_one(&link, 3, 3));
    lh_test_require_eq(test, exchange(&b, &link), lh_mb_link_failed);
    lh_test_check_eq(test, lh_mb_link_get_reason(&link), lh_mb_status_exception);
    lh_test_check_eq(test, lh_mb_link_get_exception(&link), LH_MB_EXCEPTION_DEVICE_BUSY);
}

lh_void
lh_mb_server_with_link_a_refusal_over_rtu_reaches_the_link_with_its_code(lh_test_t *test)
{
    refuse_to_link(test, lh_mb_framing_rtu);
}

lh_void
lh_mb_server_with_link_a_refusal_over_mbap_reaches_the_link_with_its_code(lh_test_t *test)
{
    refuse_to_link(test, lh_mb_framing_mbap);
}

/* Many masters, one thread, one map: a server per connection, all polled in turn by
   the same loop, every link with a question in flight at once. Nothing may be lost
   or answered to the wrong master. */
enum
{
    masters_count = 8,
    wrote_max = 60
};

lh_void
lh_mb_server_eight_masters_on_one_thread_share_one_map_without_losing_a_frame(lh_test_t *test)
{
    static struct bench benches[masters_count];
    static struct device shared;
    lh_mb_link_t links[masters_count];
    lh_test_random_t rng;

    device_init(&shared);
    lh_test_random_init(&rng, 9U);
    for (int m = 0; m < masters_count; ++m)
    {
        struct bench *b = &benches[m];

        bench_init(b, lh_mb_framing_mbap);
        lh_mb_server_set_owner(&b->server, &shared);
        b->master_end.chunk = 3U + (lh_usize_t)m;
        b->server_end.chunk = 2U + (lh_usize_t)m;
        lh_mb_link_init(&links[m], &b->master_stream, lh_mb_framing_mbap, 17, bench_clock, b);
    }
    for (int round = 0; round < 500; ++round)
    {
        /* Every master writes its own register block and asks back what it wrote. */
        lh_u16_t wrote[masters_count][wrote_max];
        lh_u16_t sizes[masters_count];
        for (int m = 0; m < masters_count; ++m)
        {
            sizes[m] = (lh_u16_t)(1U + lh_test_random_next(&rng) % wrote_max);
            for (lh_u16_t i = 0; i < sizes[m]; ++i)
            {
                wrote[m][i] = (lh_u16_t)lh_test_random_next(&rng);
            }
            lh_test_require(test,
                            lh_mb_link_write(&links[m], (lh_u16_t)(m * 1000), wrote[m], sizes[m]));
        }
        for (int phase = 0; phase < 2; ++phase)
        {
            lh_bool_t done[masters_count] = {lh_bool_false};
            for (int spin = 0; spin < 2000; ++spin)
            {
                int left = 0;
                for (int m = 0; m < masters_count; ++m)
                {
                    (lh_void) lh_mb_server_poll(&benches[m].server);
                    if (!done[m])
                    {
                        const lh_mb_link_state_t s = lh_mb_link_poll(&links[m], 1000000);
                        lh_test_at(test, round);
                        lh_test_at(test, m);
                        lh_test_require_ne(test, s, lh_mb_link_failed);
                        done[m] = s == lh_mb_link_answered;
                    }
                    left += done[m] ? 0 : 1;
                }
                if (left == 0)
                {
                    break;
                }
            }
            for (int m = 0; m < masters_count; ++m)
            {
                lh_test_at(test, round);
                lh_test_at(test, m);
                lh_test_require(test, done[m]);
                if (phase == 1)
                {
                    lh_u16_t count = 0;
                    const lh_u16_t *values = lh_mb_link_take(&links[m], &count);
                    lh_test_require_eq(test, count, sizes[m]);
                    lh_test_at(test, round);
                    lh_test_at(test, m);
                    lh_test_require_eq(test, memcmp(wrote[m], values, count * sizeof(values[0])),
                                       0);
                }
                lh_mb_link_release(&links[m]);
                if (phase == 0)
                {
                    lh_test_require(test,
                                    lh_mb_link_ask(&links[m], (lh_u16_t)(m * 1000), sizes[m]));
                }
            }
        }
    }
    for (int m = 0; m < masters_count; ++m)
    {
        const lh_mb_server_counters_t *c = lh_mb_server_get_counters(&benches[m].server);
        lh_test_at(test, m);
        lh_test_check_eq(test, lh_mb_server_counters_get_answered(c), 1000U);
        lh_test_check_eq(test, lh_mb_link_counters_get_failed(lh_mb_link_get_counters(&links[m])),
                         0U);
    }
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(lh_mb_server_wire, a_request_says_how_long_it_is),
    lh_test_entry_of(lh_mb_server_wire, a_refusal_is_two_bytes),
    lh_test_entry_of(lh_mb_server_wire, a_read_answer_is_read_back_by_the_parser),
    lh_test_entry_of(lh_mb_server, a_read_is_answered_with_the_registers),
    lh_test_entry_of(lh_mb_server, an_input_read_reads_the_input_registers),
    lh_test_entry_of(lh_mb_server, a_single_write_is_stored_and_echoed_whole),
    lh_test_entry_of(lh_mb_server, a_write_of_many_is_stored_and_its_head_echoed),
    lh_test_entry_of(lh_mb_server, the_widest_requests_the_protocol_allows),
    lh_test_entry_of(lh_mb_server, what_the_protocol_forbids_is_refused_with_its_own_exception),
    lh_test_entry_of(lh_mb_server, the_application_refuses_with_its_own_code),
    lh_test_entry_of(lh_mb_server, a_server_with_no_map_refuses_as_an_illegal_function),
    lh_test_entry_of(lh_mb_server, another_units_request_is_stepped_over_and_ours_behind_it_served),
    lh_test_entry_of(lh_mb_server, a_broadcast_write_is_done_and_not_answered),
    lh_test_entry_of(lh_mb_server, a_bad_crc_is_dropped_unanswered_and_the_next_request_served),
    lh_test_entry_of(lh_mb_server, a_request_in_pieces_is_served_when_whole),
    lh_test_entry_of(lh_mb_server, silence_inside_a_request_breaks_it),
    lh_test_entry_of(lh_mb_server, an_unknown_code_is_refused_at_the_silence),
    lh_test_entry_of(lh_mb_server, an_unknown_code_with_no_silence_to_end_it_is_dropped),
    lh_test_entry_of(lh_mb_server, a_byte_count_no_frame_can_hold_is_dropped),
    lh_test_entry_of(lh_mb_server, a_full_send_buffer_loses_the_stream),
    lh_test_entry_of(lh_mb_server, the_end_of_the_stream_is_lost_and_a_new_one_is_served),
    lh_test_entry_of(lh_mb_server, mbap_the_answer_carries_the_transaction_id),
    lh_test_entry_of(lh_mb_server, mbap_requests_that_come_together_are_served_one_by_one),
    lh_test_entry_of(lh_mb_server, mbap_a_header_that_is_not_modbus_loses_the_stream),
    lh_test_entry_of(lh_mb_server, mbap_an_unknown_code_is_refused_at_once),
    lh_test_entry_of(lh_mb_server, mbap_another_unit_is_not_answered),
    lh_test_entry_of(lh_mb_server_with_link, five_thousand_random_rtu_questions_agree_with_the_map),
    lh_test_entry_of(lh_mb_server_with_link,
                     five_thousand_random_mbap_questions_agree_with_the_map),
    lh_test_entry_of(lh_mb_server_with_link, a_refusal_over_rtu_reaches_the_link_with_its_code),
    lh_test_entry_of(lh_mb_server_with_link, a_refusal_over_mbap_reaches_the_link_with_its_code),
    lh_test_entry_of(lh_mb_server,
                     eight_masters_on_one_thread_share_one_map_without_losing_a_frame),
};

const lh_test_list_t lh_core_net_modbus_server_tests = lh_test_list_initializer(entries);
