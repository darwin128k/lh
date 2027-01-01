#include <string.h>

#include <lh/core/net/modbus/link.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/* -- Frames captured from a device -----------------------------------------
   These bytes are not written down from memory. They were taken off a socket from
   a Modbus server somebody else wrote, by asking it to read three holding
   registers at address 10, and they are here exactly as they arrived:

       00 01 | 00 00 | 00 09 | 01 | 03 06 | 00 01 00 01 00 01

   A frame built from the specification and a frame captured from a device are the
   same object, and this file exists because they were **not**: five separate
   mistakes below — in how long a Modbus TCP frame is, in how long its PDU is, in
   what a link asks for versus what it reads back for, in how wide the buffer for a
   full answer has to be, and in how wide a timestamp has to be — were all
   invisible to a test that only ever round-tripped our own encoder against our own
   decoder. Both halves were wrong in the same direction, so they agreed with each
   other, and the first thing that noticed was a device we did not write.

   Every expectation below is therefore the arithmetic on these bytes, and the
   arithmetic is written out in full. */

/** The answer above, byte for byte. */
static const lh_byte_t k_read3_holding[] = {0x00, 0x01, 0x00, 0x00, 0x00, 0x09, 0x01, 0x03,
                                            0x06, 0x00, 0x01, 0x00, 0x01, 0x00, 0x01};

/** The same read of input registers: function code 0x04, one byte different. */
static const lh_byte_t k_read3_input[] = {0x00, 0x01, 0x00, 0x00, 0x00, 0x09, 0x01, 0x04,
                                          0x06, 0x00, 0x01, 0x00, 0x01, 0x00, 0x01};

/** One register, the smallest answer there is. */
static const lh_byte_t k_read1_holding[] = {0x00, 0x01, 0x00, 0x00, 0x00, 0x05,
                                            0x01, 0x03, 0x02, 0x00, 0x01};

/** "Illegal function" to a read of 126 registers, which the protocol forbids. */
static const lh_byte_t k_exception[] = {0x00, 0x01, 0x00, 0x00, 0x00, 0x03, 0x01, 0x83, 0x01};

/**
 * @brief A refusal taken off a controller, not out of a specification.
 *
 * Asked of a real device for 126 holding registers at 30259 — one more
 * than the protocol allows — and this is every byte that came back:
 *
 *     00 07 | 00 00 | 00 03 | 01 | 83 03
 *
 * Transaction 7 (we asked for 7), protocol 0, length 3, unit 1, function code
 * 0x83 = the 0x03 we sent with the high bit set, and 0x03 = *illegal data value*.
 * Nine bytes, and every one of them means the device is alive and understood the
 * question.
 *
 * That last part is why this frame is in the file rather than only in a comment.
 * `counters.failed` used to be incremented here, on the grounds that no registers
 * came back; and the app above counts failures in a row to decide that a device
 * has gone off line. So a controller that is answering every question, correctly,
 * on time, was being taken off line **by its own client** for the sin of saying
 * that an address is not on it — and a card is a union of everything a device
 * family ever had, so that is not a corner case, it is what happens on the first
 * morning somebody adds a register to the card.
 */
static const lh_byte_t k_refused_by_device[] = {0x00, 0x07, 0x00, 0x00, 0x00,
                                                0x03, 0x01, 0x83, 0x03};

/* -- A stream that hands out bytes one read at a time ----------------------
   No sockets, no device, no clock: what goes out is recorded and what comes back is
   whatever the test put in the queue. That is the whole reason a link reads a
   stream and not a socket. Nothing queued is ::LH_IO_PENDING, as on a quiet socket
   or serial line; `0` is the end of the stream, and only `closed` says that. */

struct lh_test_transport
{
    lh_u8_t in[512];
    lh_u16_t in_size;
    lh_u16_t in_at;
    lh_u16_t chunk; /**< 0: as much as fits. Otherwise: at most this much per read */
    lh_u8_t out[512];
    lh_u16_t out_size;
    lh_ssize_t fail_next_recv; /**< 0 to be normal, otherwise the value a read returns once */
    lh_ssize_t fail_next_send; /**< 0 to be normal, otherwise the value a write returns once */
    lh_bool_t closed;          /**< the peer has gone: every read is the end of the stream */
};

typedef struct lh_test_transport lh_test_transport_t;

struct lh_test_link
{
    lh_test_transport_t tcp;
    lh_io_stream_t stream;
    lh_mb_link_t link;
    lh_u64_t now_us;
};

typedef struct lh_test_link lh_test_link_t;

lh_ssize_t
test_send(lh_self_ptr self, const lh_ptr bytes, lh_usize_t length)
{
    lh_test_transport_t *t = (lh_test_transport_t *)self;

    if (t->fail_next_send != 0)
    {
        const lh_ssize_t rc = t->fail_next_send;

        t->fail_next_send = 0;
        return rc;
    }
    if (t->out_size + length > sizeof(t->out))
    {
        return -1;
    }
    memcpy(lh_addr_of(t->out[t->out_size]), bytes, length);
    t->out_size = (lh_u16_t)(t->out_size + length);
    return (lh_ssize_t)length;
}

lh_ssize_t
test_recv(lh_self_ptr self, lh_ptr bytes, lh_usize_t cap)
{
    lh_test_transport_t *t = (lh_test_transport_t *)self;
    lh_usize_t left = (lh_usize_t)(t->in_size - t->in_at);
    lh_usize_t take = left < cap ? left : cap;

    if (t->chunk != 0 && take > t->chunk)
    {
        take = t->chunk;
    }
    if (t->fail_next_recv != 0)
    {
        const lh_ssize_t rc = t->fail_next_recv;

        t->fail_next_recv = 0;
        return rc;
    }
    if (t->closed)
    {
        return 0;
    }
    if (take == 0)
    {
        return LH_IO_PENDING; /* nothing yet */
    }
    memcpy(bytes, lh_addr_of(t->in[t->in_at]), take);
    t->in_at = (lh_u16_t)(t->in_at + take);
    return (lh_ssize_t)take;
}

lh_u64_t
test_clock(lh_ptr self)
{
    return ((lh_test_link_t *)self)->now_us;
}

lh_void
feed(lh_test_link_t *self, const lh_byte_t *bytes, lh_u16_t length)
{
    memcpy(lh_addr_of(self->tcp.in), bytes, length);
    self->tcp.in_size = length;
    self->tcp.in_at = 0;
}

lh_void
link_setup(lh_test_link_t *self, lh_u8_t fc)
{
    memset(self, 0, sizeof(lh_ptr_deref(self)));
    lh_io_reader_t reader;
    lh_io_reader_init(lh_addr_of(reader), test_recv, lh_addr_of(self->tcp));
    lh_io_writer_t writer;
    lh_io_writer_init(lh_addr_of(writer), test_send, lh_addr_of(self->tcp));
    lh_io_stream_init(lh_addr_of(self->stream), lh_addr_of(reader), lh_addr_of(writer));
    self->now_us = 1000000;
    lh_mb_link_init(lh_addr_of(self->link), lh_addr_of(self->stream), lh_mb_framing_mbap, 1,
                    test_clock, (lh_ptr)self);
    lh_mb_link_set_fc(lh_addr_of(self->link), fc);
    /* The captured answers are answers to transaction 1, so the first question asked
       here is transaction 1. An answer is only an answer to the question with its
       transaction id, and a test that asked transaction 0 would be testing what
       happens to somebody else's frame. */
    lh_mb_link_set_tx(&self->link, 1);
}

/* Put @p bytes after whatever the stream has not handed over yet: two frames in
   one recv, the way a stream delivers them. */
lh_void
append(lh_test_link_t *self, const lh_byte_t *bytes, lh_u16_t length)
{
    memcpy(lh_addr_of(self->tcp.in[self->tcp.in_size]), bytes, length);
    self->tcp.in_size = (lh_u16_t)(self->tcp.in_size + length);
}

/* -- How long a frame is ---------------------------------------------------
   Modbus TCP's length field counts the unit identifier and everything after it.
   The seven-byte header counts the unit identifier too. Adding the field to the
   header therefore counts one byte twice, and the frame that comes out is one byte
   longer than the device sent — which is a frame whose last byte is never read and
   an answer that never completes. */

lh_void
lh_mb_link_a_captured_tcp_frame_is_fifteen_bytes_and_not_sixteen(lh_test_t *test)
{
    /* Header 7 + length field 9 - the unit byte that is in both. */
    lh_test_check_eq(test,
                     lh_mb_frame_length(lh_mb_framing_mbap, k_read3_holding,
                                        (lh_u16_t)sizeof(k_read3_holding), LH_MB_FC_READ_HOLDING),
                     (lh_u16_t)15);
    /* Header 7 + length field 5 - 1. */
    lh_test_check_eq(test,
                     lh_mb_frame_length(lh_mb_framing_mbap, k_read1_holding,
                                        (lh_u16_t)sizeof(k_read1_holding), LH_MB_FC_READ_HOLDING),
                     (lh_u16_t)11);
    /* Header 7 + length field 3 - 1. */
    lh_test_check_eq(test,
                     lh_mb_frame_length(lh_mb_framing_mbap, k_exception,
                                        (lh_u16_t)sizeof(k_exception), LH_MB_FC_READ_HOLDING),
                     (lh_u16_t)9);
}

lh_void
lh_mb_link_a_frame_is_not_complete_before_the_arithmetic_says_so(lh_test_t *test)
{
    /* The contract is two numbers, not one: `need` says how long the frame is, and
       the caller compares it with what it has. Answering "how long" as soon as the
       seven-byte header is there is the point -- a frame spread over three packets
       still has one known length. What must not happen is the length being one more
       than the device sent, which this asserts at every prefix. */
    lh_byte_t partial[16];

    for (lh_u16_t i = 0; i < (lh_u16_t)sizeof(k_read3_holding); ++i)
    {
        const lh_u16_t have = (lh_u16_t)(i + 1);
        lh_u16_t need;

        memcpy(partial, k_read3_holding, (size_t)have);
        need = lh_mb_frame_length(lh_mb_framing_mbap, partial, have, LH_MB_FC_READ_HOLDING);

        if (have < LH_MB_MBAP_HEAD)
        {
            /* Under the header there is nothing to know. */
            lh_test_check_eq(test, need, (lh_u16_t)0);
            continue;
        }
        lh_test_at(test, have);
        lh_test_check_eq(test, need, (lh_u16_t)15);
        /* And it has to fit the buffer, or the last bytes are never even asked for. */
        lh_test_check_le(test, need, (lh_u16_t)LH_MB_ADU_MAX);
        if (have < 15)
        {
            lh_test_at(test, have);
            lh_test_check_gt(test, need, have);
        }
    }
}

lh_void
lh_mb_link_another_devices_frame_is_not_ours(lh_test_t *test)
{
    lh_u16_t pdu_length = 0;

    /* Its length is still its length: that is what lets a link step over it. Whose
       it is is the decoder's question, and the answer is "not unit 2's". */
    /* Another unit's frame is exactly as long as ours. */
    lh_test_check_eq(test,
                     lh_mb_frame_length(lh_mb_framing_mbap, k_read3_holding,
                                        (lh_u16_t)sizeof(k_read3_holding), LH_MB_FC_READ_HOLDING),
                     (lh_u16_t)15);
    lh_byte_t pdu[LH_MB_ADU_MAX];
    /* Unit 1 on the wire, asked for by unit 2. */
    lh_test_check(test,
                  !lh_mb_decode(lh_mb_framing_mbap, 2, k_read3_holding,
                                (lh_u16_t)sizeof(k_read3_holding), pdu, lh_addr_of(pdu_length)));
}

/* -- The PDU out of a frame ------------------------------------------------
   The PDU is everything past the seven-byte header and there is nothing else. A
   reader that counts the header plus one is dropping the last byte of every answer,
   and for a read that is the top byte of the last register: a number that is wrong
   in its most significant byte is a number that looks entirely right. */

lh_void
lh_mb_link_the_pdu_of_a_captured_frame_is_what_is_left_after_the_header(lh_test_t *test)
{
    lh_u16_t pdu_length = 0;

    lh_byte_t pdu[LH_MB_ADU_MAX];
    lh_test_require(test,
                    lh_mb_decode(lh_mb_framing_mbap, 1, k_read3_holding,
                                 (lh_u16_t)sizeof(k_read3_holding), pdu, lh_addr_of(pdu_length)));
    /* Function code, byte count, three words. */
    lh_test_check_eq(test, pdu_length, (lh_u16_t)8);
    lh_test_check_eq(test, pdu[0], (lh_u8_t)LH_MB_FC_READ_HOLDING);
    /* Three registers is six bytes. */
    lh_test_check_eq(test, pdu[1], (lh_u8_t)6);
    lh_test_check_eq(test, pdu[2], (lh_u8_t)0x00);
    /* The last byte of the last register, not the second last. */
    lh_test_check_eq(test, pdu[7], (lh_u8_t)0x01);
}

lh_void
lh_mb_link_decoding_does_not_truncate_the_final_register(lh_test_t *test)
{
    lh_u16_t pdu_length = 0;
    lh_u16_t got = 0;

    /* One register whose high byte is 0xAB and whose low byte is 0xCD: a parser that
       drops the last byte of the PDU reads 0x00AB. */
    const lh_byte_t frame[] = {0x00, 0x01, 0x00, 0x00, 0x00, 0x05, 0x01, 0x03, 0x02, 0xAB, 0xCD};

    lh_byte_t pdu[LH_MB_ADU_MAX];
    lh_test_require(test, lh_mb_decode(lh_mb_framing_mbap, 1, frame, (lh_u16_t)sizeof(frame), pdu,
                                       lh_addr_of(pdu_length)));
    lh_u16_t values[LH_MB_LINK_VALUES];
    lh_test_check_eq(test,
                     lh_mb_parse_pdu(pdu, pdu_length, LH_MB_FC_READ_HOLDING, 1, values,
                                     (lh_u16_t)(sizeof(values) / sizeof(values[0])),
                                     lh_addr_of(got), lh_null),
                     lh_mb_status_ok);
    lh_test_require_eq(test, got, (lh_u16_t)1);
    /* 0x00AB is the answer of a parser that drops a byte. */
    lh_test_check_eq(test, values[0], (lh_u16_t)0xABCD);
}

/* -- How long a frame we build is ------------------------------------------
   The length **field** counts the unit and the PDU. The frame is the header and the
   PDU, and the unit is already one of the header's seven bytes. Adding one byte too
   many puts a stale byte from the buffer on the wire, and it hides: the reader below
   counted the same extra byte, so our own round trip was green and every real device
   ignored us. */

lh_void
lh_mb_link_an_encoded_tcp_request_is_twelve_bytes_with_no_byte_after_the_pdu(lh_test_t *test)
{
    lh_byte_t pdu[LH_MB_ADU_MAX];
    const lh_u16_t pdu_length =
        lh_mb_build_pdu_read(pdu, (lh_u16_t)sizeof(pdu), LH_MB_FC_READ_HOLDING, 10, 19);
    lh_byte_t frame[LH_MB_ADU_MAX];
    const lh_u16_t length =
        lh_mb_encode(lh_mb_framing_mbap, 1, 0, pdu, pdu_length, frame, (lh_u16_t)sizeof(frame));

    /* Function code, address, count. */
    lh_test_require_eq(test, pdu_length, (lh_u16_t)5);
    /* 7 header + 5 PDU, and the unit is not a ninth thing. */
    lh_test_check_eq(test, length, (lh_u16_t)12);
    lh_test_check_eq(test, frame[4], (lh_u8_t)0x00);
    /* The field counts the unit and the PDU: 1 + 5. */
    lh_test_check_eq(test, frame[5], (lh_u8_t)0x06);
    lh_test_check_eq(test, frame[6], (lh_u8_t)1);
    lh_test_check_eq(test, frame[7], (lh_u8_t)LH_MB_FC_READ_HOLDING);
    lh_test_check_eq(test, frame[11], (lh_u8_t)19);
}

/* -- How wide the frame buffer has to be -----------------------------------
   A read of 125 registers is the most Modbus allows. Over RTU its answer is 255
   bytes; over TCP it is 259, because the seven-byte header replaces a one-byte unit
   and a two-byte CRC and so comes out five bytes the longer. A buffer of 256 asks
   `recv` for at most 256 bytes, never requests the last three, and waits out its
   timeout on a device that answered perfectly. */

lh_void
lh_mb_link_the_frame_buffer_holds_the_widest_answer_the_link_may_ask_for(lh_test_t *test)
{
    const lh_u16_t header = LH_MB_MBAP_HEAD;
    const lh_u16_t total = (lh_u16_t)(header + 2 + LH_MB_READ_MAX * 2);

    /* The widest answer there is, the way a device sends it: seven header bytes, then
       the PDU of a read of 125 registers -- code, byte count, 250 bytes of data. */
    lh_test_require_eq(test, LH_MB_READ_MAX, (lh_u16_t)125);
    /* 7 header + unit + code + count + 250 data bytes. */
    lh_test_require_eq(test, total, (lh_u16_t)259);
    /* A 125-register answer over TCP does not fit the buffer, and the request that asks for it
     * waits for ever on a device that answered perfectly. */
    lh_test_require_le(test, total, (lh_u16_t)LH_MB_ADU_MAX);
    /* With room to spare, so this is not a coincidence of sizes. */
    lh_test_require_gt(test, LH_MB_ADU_MAX, total);

    lh_byte_t answer[LH_MB_ADU_MAX];
    answer[0] = 0;
    answer[1] = 1;
    answer[2] = 0;
    answer[3] = 0;
    answer[4] = 0;
    answer[5] = (lh_u8_t)(total - header + 1);
    answer[6] = 1;
    answer[7] = LH_MB_FC_READ_HOLDING;
    answer[8] = (lh_u8_t)(LH_MB_READ_MAX * 2);
    for (lh_u16_t i = 0; i < (lh_u16_t)(LH_MB_READ_MAX * 2); ++i)
    {
        answer[9 + i] = (lh_u8_t)(i & 0xFF);
    }
    lh_test_check_eq(
        test, lh_mb_frame_length(lh_mb_framing_mbap, answer, total, LH_MB_FC_READ_HOLDING), total);

    /* And it parses: the buffer being big enough is only half of it. */
    {
        lh_u16_t values[LH_MB_LINK_VALUES];
        lh_u16_t got = 0;
        lh_u8_t decoded[LH_MB_ADU_MAX];
        lh_u16_t pdu_length = 0;

        lh_test_require(test, lh_mb_decode(lh_mb_framing_mbap, 1, answer, total, decoded,
                                           lh_addr_of(pdu_length)));
        lh_test_check_eq(test, pdu_length, (lh_u16_t)252);
        lh_test_check_eq(test,
                         lh_mb_parse_pdu(decoded, pdu_length, LH_MB_FC_READ_HOLDING, LH_MB_READ_MAX,
                                         values, (lh_u16_t)(sizeof(values) / sizeof(values[0])),
                                         lh_addr_of(got), lh_null),
                         lh_mb_status_ok);
        lh_test_check_eq(test, got, (lh_u16_t)125);
        /* Register 124 sits at PDU offset 2 + 248, and answer[9 + i] carries i & 0xFF:
           0xF8F9, the last register of the widest answer, whole. */
        lh_test_check_eq(test, values[124], (lh_u16_t)((248 << 8) | 249));
        lh_test_check_eq(test, values[0], (lh_u16_t)0x0001);
    }

    /* A request still builds inside the same buffer. */
    lh_byte_t pdu[LH_MB_ADU_MAX];
    lh_test_check_eq(
        test,
        lh_mb_build_pdu_read(pdu, (lh_u16_t)sizeof(pdu), LH_MB_FC_READ_HOLDING, 0, LH_MB_READ_MAX),
        (lh_u16_t)5);
}

/* -- The question a link asks ----------------------------------------------
   The function code was a field on the link and a constant in the code that built
   the request. The answer came back carrying 0x03, the reader was holding 0x04, and
   the frame was called somebody else's — on a device that had answered the question
   it was actually asked, correctly, in under a millisecond. */

lh_void
lh_mb_link_a_link_asks_with_the_function_code_it_was_given(lh_test_t *test)
{
    lh_test_link_t t;

    link_setup(lh_addr_of(t), LH_MB_FC_READ_INPUT);
    lh_test_check_eq(test, lh_mb_link_get_fc(lh_addr_of(t.link)), (lh_u8_t)LH_MB_FC_READ_INPUT);

    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
    lh_test_require_eq(test, t.tcp.out_size, (lh_u16_t)12);
    /* The request carries the code the reader will use to parse the answer. */
    lh_test_check_eq(test, t.tcp.out[7], (lh_u8_t)LH_MB_FC_READ_INPUT);

    lh_mb_link_release(lh_addr_of(t.link));
    lh_mb_link_set_fc(lh_addr_of(t.link), LH_MB_FC_READ_HOLDING);
    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
    lh_test_check_eq(test, t.tcp.out_size, (lh_u16_t)24);
    /* The second request, which starts twelve bytes in. */
    lh_test_check_eq(test, t.tcp.out[19], (lh_u8_t)LH_MB_FC_READ_HOLDING);
}

lh_void
lh_mb_link_an_input_answer_does_not_answer_a_holding_question(lh_test_t *test)
{
    lh_test_link_t t;

    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    feed(lh_addr_of(t), k_read3_input, (lh_u16_t)sizeof(k_read3_input));

    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
    /* One byte of function code apart, and it is not our answer. */
    lh_test_check_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_failed);
    lh_test_check_eq(test, lh_mb_link_counters_get_done(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)0);
}

lh_void
lh_mb_link_a_holding_answer_answers_a_holding_question_in_both_banks(lh_test_t *test)
{
    lh_test_link_t t;

    /* The captured input-register answer, read by a link asking exactly that. */
    link_setup(lh_addr_of(t), LH_MB_FC_READ_INPUT);
    feed(lh_addr_of(t), k_read3_input, (lh_u16_t)sizeof(k_read3_input));

    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
    /* An answer to the question that was asked, read with the code it was asked under. */
    lh_test_check_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_answered);
}

/* -- What an answer is worth ----------------------------------------------- */

lh_void
lh_mb_link_the_answer_a_device_sent_is_the_answer_the_link_holds(lh_test_t *test)
{
    const lh_u16_t *values;
    lh_u16_t count = 0;

    lh_test_link_t t;
    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    feed(lh_addr_of(t), k_read3_holding, (lh_u16_t)sizeof(k_read3_holding));

    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
    lh_test_require_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_answered);

    values = lh_mb_link_take(lh_addr_of(t.link), lh_addr_of(count));
    lh_test_require_ne(test, values, lh_null);
    lh_test_require_eq(test, count, (lh_u16_t)3);
    lh_test_check_eq(test, values[0], (lh_u16_t)1);
    lh_test_check_eq(test, values[1], (lh_u16_t)1);
    lh_test_check_eq(test, values[2], (lh_u16_t)1);
    lh_test_check_eq(test, lh_mb_link_counters_get_sent(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)1);
    lh_test_check_eq(test, lh_mb_link_counters_get_done(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)1);
    lh_test_check_eq(test, lh_mb_link_counters_get_failed(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)0);
    lh_test_check_eq(test, lh_mb_link_get_address(&t.link), (lh_u16_t)10);
}

lh_void
lh_mb_link_an_answer_arriving_one_byte_at_a_time_is_the_same_answer(lh_test_t *test)
{
    const lh_u16_t *values;
    lh_u16_t count = 0;
    lh_mb_link_state_t state = lh_mb_link_waiting;

    lh_test_link_t t;
    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    feed(lh_addr_of(t), k_read3_holding, (lh_u16_t)sizeof(k_read3_holding));
    t.tcp.chunk = 1; /* one byte per recv, which is what a socket hands over when the
                        frame is spread across two packets */
    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));

    for (int i = 0; i < (int)sizeof(k_read3_holding) + 4 && state == lh_mb_link_waiting; ++i)
    {
        t.now_us += 10;
        state = lh_mb_link_poll(lh_addr_of(t.link), 1000000);
    }
    /* 15 bytes in 15 pieces is still one answer. */
    lh_test_require_eq(test, state, lh_mb_link_answered);
    values = lh_mb_link_take(lh_addr_of(t.link), lh_addr_of(count));
    lh_test_require_ne(test, values, lh_null);
    lh_test_check_eq(test, count, (lh_u16_t)3);
}

/* -- A failure is one question ---------------------------------------------
   A link left in `failed` is a link that can never be asked anything again, because
   asking needs idle. One would-block on a full send buffer, one reset, one timeout,
   and that device is out for the rest of the session while every other device keeps
   being polled. Whether a device is *off* rather than *slow* is the app's decision,
   and only the app has the counter to make it from. */

lh_void
lh_mb_link_a_timeout_leaves_the_link_able_to_be_asked_again(lh_test_t *test)
{
    lh_test_link_t t;

    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));

    t.now_us += 2000000; /* two seconds later, nothing came back */
    lh_test_check_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_failed);
    lh_test_check_eq(test, lh_mb_link_counters_get_failed(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)1);
    /* And idle, so the next pass can use it. */
    lh_test_check_eq(test, lh_mb_link_get_state(&t.link), (lh_u8_t)lh_mb_link_idle);

    /* The same device, one question later. */
    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 20, 3));
    lh_test_check_eq(test, lh_mb_link_counters_get_sent(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)2);
}

lh_void
lh_mb_link_a_device_that_stops_answering_still_counts_as_failed(lh_test_t *test)
{
    lh_test_link_t t;

    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 30259, 125));
    t.now_us += 2000000;

    lh_test_check_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_failed);
    lh_test_check_eq(test, lh_mb_link_counters_get_failed(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)1);
    /* Nothing came back at all, so there is nothing to have refused. */
    lh_test_check_eq(test, lh_mb_link_counters_get_refused(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)0);
    /* Not yet a frame, and never one. */
    lh_test_check_eq(test, lh_mb_link_get_reason(&t.link), lh_mb_status_short);
}

/* -- A refusal is an answer ------------------------------------------------
   The ninth thing a real controller showed, and the only one a simulator cannot
   show at all: it answers every address. Every question in this file until now was
   answered, so "no registers came back" and "the device is gone" were the same
   sentence, and the app above has no way to write the second one differently. */

lh_void
lh_mb_link_a_refusal_is_counted_as_a_refusal_and_not_as_a_failure(lh_test_t *test)
{
    lh_test_link_t t;

    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    /* 125, not the 126 that provoked the captured frame: ::lh_mb_link_ask refuses
       to send a question the protocol forbids, and this test is about what a
       refusal **looks like on the wire**, not about replaying its cause. The nine
       bytes are the device's. */
    lh_mb_link_set_tx(&t.link, 7); /* the captured refusal answers transaction 7 */
    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 30259, 125));
    feed(lh_addr_of(t), k_refused_by_device, (lh_u16_t)sizeof(k_refused_by_device));

    /* No registers came back, so this question produced no data. */
    lh_test_check_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_failed);
    /* And the device said exactly what it meant. */
    lh_test_check_eq(test, lh_mb_link_get_reason(&t.link), lh_mb_status_exception);
    /* It understood us and answered. */
    lh_test_check_eq(test, lh_mb_link_counters_get_refused(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)1);
    /* A failure is a device that did not answer. */
    lh_test_check_eq(test, lh_mb_link_counters_get_failed(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)0);
    /* And this one carried no registers either. */
    lh_test_check_eq(test, lh_mb_link_counters_get_done(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)0);
    /* Idle, because it is not off. */
    lh_test_check_eq(test, lh_mb_link_get_state(&t.link), (lh_u8_t)lh_mb_link_idle);
}

lh_void
lh_mb_link_eight_refusals_in_a_row_are_not_eight_failures(lh_test_t *test)
{
    lh_test_link_t t;

    /* The rule this whole distinction exists for: the app decides a device is *off*
       after a run of failures in a row. ::BENCH_STRIKES in the bench is 8. A card
       is the union of everything a device family ever had, so on the first morning
       somebody widens it, a perfectly healthy controller answers every question
       perfectly and is taken off line by its own client — while the only thing it
       ever said was "that address is not on me". */
    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    for (lh_u32_t i = 0; i < 8; ++i)
    {
        lh_mb_link_set_tx(&t.link,
                          7); /* the same captured refusal each time, so the same transaction */
        lh_test_at(test, i);
        lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), (lh_u16_t)(30259 + i), 125));
        feed(lh_addr_of(t), k_refused_by_device, (lh_u16_t)sizeof(k_refused_by_device));
        lh_test_check_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_failed);
    }
    lh_test_check_eq(test, lh_mb_link_counters_get_refused(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)8);
    /* Eight answers, zero failures. A run of failures is what takes a device off line and this
     * device has not given us one. */
    lh_test_check_eq(test, lh_mb_link_counters_get_failed(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)0);
}

lh_void
lh_mb_link_asking_again_clears_the_verdict_of_the_last_question(lh_test_t *test)
{
    lh_test_link_t t;

    /* `reason` answers "how did the previous question end". Left stale, it answers
       about the wrong question: an app that checks it after asking the next one
       reads a refusal for a request that has not been sent yet. */
    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    lh_mb_link_set_tx(&t.link, 7);
    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 30259, 125));
    feed(lh_addr_of(t), k_refused_by_device, (lh_u16_t)sizeof(k_refused_by_device));
    lh_test_require_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_failed);
    lh_test_require_eq(test, lh_mb_link_get_reason(&t.link), lh_mb_status_exception);

    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
    /* The next question has not been answered yet. */
    lh_test_check_eq(test, lh_mb_link_get_reason(&t.link), lh_mb_status_ok);
    /* And the old refusal is still counted. */
    lh_test_check_eq(test, lh_mb_link_counters_get_refused(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)1);
}

lh_void
lh_mb_link_a_socket_error_leaves_the_link_able_to_be_asked_again(lh_test_t *test)
{
    lh_test_link_t t;

    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));

    t.tcp.fail_next_recv = -1;
    lh_test_check_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_failed);
    lh_test_check_eq(test, lh_mb_link_get_state(&t.link), (lh_u8_t)lh_mb_link_idle);
    /* A stream that failed is a stream to open again. */
    lh_test_check_eq(test, lh_mb_link_get_reason(&t.link), lh_mb_status_lost);
    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 20, 3));
}

lh_void
lh_mb_link_an_answer_to_the_other_question_is_not_an_answer_to_this_one(lh_test_t *test)
{
    lh_test_link_t t;

    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    /* A holding answer arrives while the link is asking for input registers. */
    lh_mb_link_set_fc(&t.link, LH_MB_FC_READ_INPUT);
    feed(lh_addr_of(t), k_read3_holding, (lh_u16_t)sizeof(k_read3_holding));

    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
    /* A frame carrying 0x03 is not the answer to a 0x04 question. */
    lh_test_check_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_failed);
}

/* -- How wide a timestamp has to be ----------------------------------------
   `lh_mb_link_t.since_us` held microseconds since boot in 32 bits. Thirty-two bits of
   microseconds run out after 4294 seconds, so on a machine that had been up for
   seventy-one minutes the stored time came back wrapped and `now - since_us` read
   five and a half hours. Every request then timed out the instant it was sent, and
   not one answer was ever parsed. */

lh_void
lh_mb_link_a_link_works_on_a_machine_that_has_been_up_for_days(lh_test_t *test)
{
    const lh_u16_t *values;
    lh_u16_t count = 0;

    lh_test_link_t t;
    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    /* Three days of uptime: 259 200 000 000 microseconds, which is sixty times past
       what 32 bits of them can hold. */
    t.now_us = 259200000000ull;
    feed(lh_addr_of(t), k_read3_holding, (lh_u16_t)sizeof(k_read3_holding));

    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
    t.now_us += 50;
    /* A 32-bit since_us reads this as a question in flight for five and a half hours. */
    lh_test_require_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_answered);
    values = lh_mb_link_take(lh_addr_of(t.link), lh_addr_of(count));
    lh_test_require_ne(test, values, lh_null);
    lh_test_check_eq(test, count, (lh_u16_t)3);
}

lh_void
lh_mb_link_the_timestamp_is_as_wide_as_the_clock_that_fills_it(lh_test_t *test)
{
    lh_u64_t far_future = 259200000000ull;

    lh_test_link_t t;
    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    t.now_us = far_future;
    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));

    /* If since_us were narrower than the clock, this is where it would differ. */
    /* Stored narrower than it was read: the difference is the whole bug. */
    lh_test_check_eq(test, (lh_u64_t)lh_mb_link_get_since_us(&t.link), far_future);
    /* The test value has to be past 32 bits to say anything. */
    lh_test_check_lt(test, far_future, 4294967296ull * 64u);
    /* And it has to be past the end of a 32-bit field. */
    lh_test_check_gt(test, far_future, 4294967295ull);
}

/* -- Only one question at a time -------------------------------------------
   A second request sent while the first is unanswered comes back after its own
   answer and is read as somebody else's frame. */

lh_void
lh_mb_link_a_link_asks_one_question_at_a_time(lh_test_t *test)
{
    lh_test_link_t t;

    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
    /* Two questions in flight is one frame read as another's answer. */
    lh_test_check(test, !lh_mb_link_ask(lh_addr_of(t.link), 20, 3));
    /* And only one went out. */
    lh_test_check_eq(test, t.tcp.out_size, (lh_u16_t)12);

    lh_mb_link_release(lh_addr_of(t.link));
    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 20, 3));
    lh_test_check_eq(test, t.tcp.out_size, (lh_u16_t)24);
}

lh_void
lh_mb_link_a_link_does_not_wait_for_an_answer_it_has_not_asked_for(lh_test_t *test)
{
    lh_test_link_t t;

    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    feed(lh_addr_of(t), k_read3_holding, (lh_u16_t)sizeof(k_read3_holding));
    /* An idle link has nothing to poll and must not eat the answer waiting on the wire. */
    lh_test_check_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_idle);
    lh_test_check_eq(test, lh_mb_link_get_state(&t.link), (lh_u8_t)lh_mb_link_idle);
}

/* -- RTU still holds -------------------------------------------------------
   The length field is the only thing that is different about TCP, and the frame
   arithmetic below is the RTU one, checked against the CRC rather than a header. */

lh_void
lh_mb_link_an_rtu_request_is_the_unit_the_pdu_and_two_crc_bytes(lh_test_t *test)
{
    lh_byte_t pdu[LH_MB_ADU_MAX];
    const lh_u16_t pdu_length =
        lh_mb_build_pdu_read(pdu, (lh_u16_t)sizeof(pdu), LH_MB_FC_READ_HOLDING, 0x0010, 3);
    lh_byte_t frame[LH_MB_ADU_MAX];
    const lh_u16_t length =
        lh_mb_encode(lh_mb_framing_rtu, 1, 0, pdu, pdu_length, frame, (lh_u16_t)sizeof(frame));
    const lh_u16_t crc = lh_mb_crc16(frame, (lh_u16_t)(1 + pdu_length));

    lh_test_require_eq(test, pdu_length, (lh_u16_t)5);
    /* Unit, code, address, count, two CRC bytes. */
    lh_test_check_eq(test, length, (lh_u16_t)8);
    lh_test_check_eq(test, frame[0], (lh_u8_t)1);
    lh_test_check_eq(test, frame[1], (lh_u8_t)LH_MB_FC_READ_HOLDING);
    /* Low byte first. */
    lh_test_check_eq(test, frame[6], (lh_u8_t)(crc & 0xFF));
    lh_test_check_eq(test, frame[7], (lh_u8_t)(crc >> 8));

    /* And the answer to it. RTU has no length field, so the reader works it out from
       the function code and the byte count — which is exactly why a request is not
       something it can be asked about, and this frame is an answer. */
    {
        lh_byte_t answer[LH_MB_ADU_MAX];
        /* The PDU of the captured answer: code, byte count, six bytes of data. */
        const lh_u16_t pdu_out = 8;
        const lh_u16_t answer_length = lh_mb_encode(lh_mb_framing_rtu, 1, 0, k_read3_holding + 7,
                                                    pdu_out, answer, (lh_u16_t)sizeof(answer));

        /* Unit, code, count, six data bytes, two CRC. */
        lh_test_check_eq(test, answer_length, (lh_u16_t)11);
        lh_test_check_eq(
            test,
            lh_mb_frame_length(lh_mb_framing_rtu, answer, answer_length, LH_MB_FC_READ_HOLDING),
            answer_length);
    }
}

/* -- Writing ---------------------------------------------------------------
   Every frame below came off a socket from the write-capable copy of the emulator
   (a separate implementation that shares no code with this link): a write of 1 and 2
   at address 10, its echo, a read of the same two registers back, and the refusal of a
   write of zero registers. */
static const lh_byte_t k_write2_at10[] = {0x00, 0x01, 0x00, 0x00, 0x00, 0x0b, 0x01, 0x10, 0x00,
                                          0x0a, 0x00, 0x02, 0x04, 0x00, 0x01, 0x00, 0x02};
static const lh_byte_t k_write2_at10_echo[] = {0x00, 0x01, 0x00, 0x00, 0x00, 0x06,
                                               0x01, 0x10, 0x00, 0x0a, 0x00, 0x02};
static const lh_byte_t k_write_refused[] = {0x00, 0x03, 0x00, 0x00, 0x00, 0x03, 0x01, 0x90, 0x03};

lh_void
lh_mb_link_a_write_puts_the_captured_request_on_the_wire(lh_test_t *test)
{
    const lh_u16_t values[] = {1, 2};

    lh_test_link_t t;
    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    lh_mb_link_set_tx(&t.link, 1); /* the captured request is transaction 1 */
    lh_test_require(test, lh_mb_link_write(lh_addr_of(t.link), 10, values, 2));
    lh_test_require_eq(test, t.tcp.out_size, (lh_u16_t)sizeof(k_write2_at10));
    lh_test_check_eq(test, memcmp(t.tcp.out, k_write2_at10, sizeof(k_write2_at10)), 0);
}

lh_void
lh_mb_link_the_echo_of_a_write_answers_it_and_carries_no_values(lh_test_t *test)
{
    const lh_u16_t values[] = {1, 2};
    lh_u16_t count = 99;

    lh_test_link_t t;
    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    lh_test_require(test, lh_mb_link_write(lh_addr_of(t.link), 10, values, 2));
    feed(lh_addr_of(t), k_write2_at10_echo, (lh_u16_t)sizeof(k_write2_at10_echo));
    /* Twelve bytes, length field 6: the write's header echoed. */
    lh_test_require_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_answered);
    lh_test_check_ne(test, lh_mb_link_take(lh_addr_of(t.link), lh_addr_of(count)), lh_null);
    /* A write's answer has no registers in it. */
    lh_test_check_eq(test, count, (lh_u16_t)0);
    lh_test_check_eq(test, lh_mb_link_get_reason(&t.link), lh_mb_status_ok);
}

/* The echo is checked against what was written: an echo of another address is not this
   write having happened. Asked at 11, answered with the echo of 10. */
lh_void
lh_mb_link_the_echo_of_another_write_is_not_this_one(lh_test_t *test)
{
    const lh_u16_t values[] = {1, 2};

    lh_test_link_t t;
    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    lh_test_require(test, lh_mb_link_write(lh_addr_of(t.link), 11, values, 2));
    feed(lh_addr_of(t), k_write2_at10_echo, (lh_u16_t)sizeof(k_write2_at10_echo));
    lh_test_check_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_failed);
    lh_test_check_eq(test, lh_mb_link_get_reason(&t.link), lh_mb_status_garbage);
}

lh_void
lh_mb_link_a_refused_write_is_a_refusal_and_not_a_failure(lh_test_t *test)
{
    const lh_u16_t values[] = {1};

    lh_test_link_t t;
    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    lh_mb_link_set_tx(&t.link, 3); /* the captured refusal answers transaction 3 */
    lh_test_require(test, lh_mb_link_write(lh_addr_of(t.link), 10, values, 1));
    feed(lh_addr_of(t), k_write_refused, (lh_u16_t)sizeof(k_write_refused));
    lh_test_check_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_failed);
    /* 0x90 0x03: the device said no. */
    lh_test_check_eq(test, lh_mb_link_get_reason(&t.link), lh_mb_status_exception);
    lh_test_check_eq(test, lh_mb_link_counters_get_refused(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)1);
    lh_test_check_eq(test, lh_mb_link_counters_get_failed(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)0);
}

/* A write does not change what the link reads: after it, the next question is a read
   with the link's own function code, and its answer is read as one. */
lh_void
lh_mb_link_after_a_write_the_link_reads_with_its_own_code_again(lh_test_t *test)
{
    const lh_u16_t values[] = {1, 2};
    lh_u16_t count = 0;

    lh_test_link_t t;
    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    lh_test_require(test, lh_mb_link_write(lh_addr_of(t.link), 10, values, 2));
    feed(lh_addr_of(t), k_write2_at10_echo, (lh_u16_t)sizeof(k_write2_at10_echo));
    lh_test_require_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_answered);
    lh_mb_link_release(lh_addr_of(t.link));
    lh_test_check_eq(test, lh_mb_link_get_fc(lh_addr_of(t.link)), LH_MB_FC_READ_HOLDING);

    lh_mb_link_set_tx(&t.link, 1); /* the captured read answers transaction 1, as the write did */
    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
    feed(lh_addr_of(t), k_read3_holding, (lh_u16_t)sizeof(k_read3_holding));
    lh_test_require_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_answered);
    lh_test_check_ne(test, lh_mb_link_take(lh_addr_of(t.link), lh_addr_of(count)), lh_null);
    lh_test_check_eq(test, count, (lh_u16_t)3);
}

/* -- A stream, not a sequence of frames ------------------------------------
   Over TCP a recv hands over whatever has arrived: half a frame, a frame and the
   start of the next, or the answer to a question that already timed out followed by
   the answer to this one. A link that treats each recv as one frame reads the wrong
   values the first time a device is slow, and loses its place the first time two
   frames come in one packet. */
/** The captured read of three registers at 10, transaction 2, with other values in
    it: what the device sends to the *second* question. */
static const lh_byte_t k_read3_holding_tx2[] = {0x00, 0x02, 0x00, 0x00, 0x00, 0x09, 0x01, 0x03,
                                                0x06, 0x00, 0x0A, 0x00, 0x0B, 0x00, 0x0C};

/** The captured read, answered by unit 2 instead of unit 1. */
static const lh_byte_t k_read3_holding_unit2[] = {0x00, 0x01, 0x00, 0x00, 0x00, 0x09, 0x02, 0x03,
                                                  0x06, 0x00, 0x07, 0x00, 0x07, 0x00, 0x07};

lh_void
lh_mb_link_a_late_answer_is_not_the_answer_to_the_next_question(lh_test_t *test)
{
    const lh_u16_t *values;
    lh_u16_t count = 0;

    lh_test_link_t t;
    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3)); /* transaction 1 */
    t.now_us += 2000000;
    /* Timed out. */
    lh_test_require_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_failed);

    /* The same question again, which is what a poll loop does on its next pass. The
       slow device's answer to the first one arrives now, and then the answer to this. */
    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3)); /* transaction 2 */
    feed(lh_addr_of(t), k_read3_holding, (lh_u16_t)sizeof(k_read3_holding));
    /* Transaction 1's answer, whole and well formed, is not transaction 2's. */
    lh_test_check_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_waiting);
    lh_test_check_eq(test, lh_mb_link_counters_get_done(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)0);

    append(lh_addr_of(t), k_read3_holding_tx2, (lh_u16_t)sizeof(k_read3_holding_tx2));
    lh_test_require_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_answered);
    values = lh_mb_link_take(lh_addr_of(t.link), lh_addr_of(count));
    lh_test_require_ne(test, values, lh_null);
    lh_test_require_eq(test, count, (lh_u16_t)3);
    /* 1 is the stale value from the first question. */
    lh_test_check_eq(test, values[0], (lh_u16_t)0x0A);
    lh_test_check_eq(test, values[2], (lh_u16_t)0x0C);
}

lh_void
lh_mb_link_a_late_answer_and_this_one_in_one_recv_is_this_one(lh_test_t *test)
{
    const lh_u16_t *values;
    lh_u16_t count = 0;

    lh_test_link_t t;
    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
    t.now_us += 2000000;
    lh_test_require_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_failed);

    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
    feed(lh_addr_of(t), k_read3_holding, (lh_u16_t)sizeof(k_read3_holding));
    append(lh_addr_of(t), k_read3_holding_tx2, (lh_u16_t)sizeof(k_read3_holding_tx2));
    /* The stale frame is stepped over and the one behind it is read, in one poll. */
    lh_test_require_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_answered);
    values = lh_mb_link_take(lh_addr_of(t.link), lh_addr_of(count));
    lh_test_require_ne(test, values, lh_null);
    lh_test_check_eq(test, values[0], (lh_u16_t)0x0A);
}

lh_void
lh_mb_link_half_a_late_answer_is_completed_and_stepped_over(lh_test_t *test)
{
    const lh_u16_t *values;
    lh_u16_t count = 0;

    /* The timeout falls in the middle of the slow answer. What came of it is kept,
       the rest completes it, and the frame is skipped by its transaction id -- where
       dropping the first half would read the second half as a header. */
    lh_test_link_t t;
    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
    feed(lh_addr_of(t), k_read3_holding, 9);
    lh_test_check_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_waiting);
    t.now_us += 2000000;
    lh_test_require_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_failed);
    /* Nine bytes of a frame, kept. */
    lh_test_check_eq(test, lh_mb_link_get_held(&t.link), (lh_u16_t)9);

    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
    append(lh_addr_of(t), k_read3_holding + 9, (lh_u16_t)(sizeof(k_read3_holding) - 9));
    append(lh_addr_of(t), k_read3_holding_tx2, (lh_u16_t)sizeof(k_read3_holding_tx2));
    lh_test_require_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_answered);
    values = lh_mb_link_take(lh_addr_of(t.link), lh_addr_of(count));
    lh_test_require_ne(test, values, lh_null);
    lh_test_check_eq(test, values[0], (lh_u16_t)0x0A);
    /* Only the timeout. */
    lh_test_check_eq(test, lh_mb_link_counters_get_failed(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)1);
}

lh_void
lh_mb_link_the_bytes_after_an_answer_are_the_next_frame(lh_test_t *test)
{
    const lh_u16_t *values;
    lh_u16_t count = 0;

    /* Two answers in one recv. The second is not this question's, but it is the
       next one's, and it must still be there, whole, when the next one is asked. */
    lh_test_link_t t;
    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
    feed(lh_addr_of(t), k_read3_holding, (lh_u16_t)sizeof(k_read3_holding));
    append(lh_addr_of(t), k_read3_holding_tx2, (lh_u16_t)sizeof(k_read3_holding_tx2));
    lh_test_require_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_answered);
    /* The second frame, kept. */
    lh_test_check_eq(test, lh_mb_link_get_held(&t.link), (lh_u16_t)sizeof(k_read3_holding_tx2));
    lh_mb_link_release(lh_addr_of(t.link));

    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
    /* Answered from what was already held, with nothing new on the wire. */
    lh_test_require_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_answered);
    values = lh_mb_link_take(lh_addr_of(t.link), lh_addr_of(count));
    lh_test_require_ne(test, values, lh_null);
    lh_test_check_eq(test, values[0], (lh_u16_t)0x0A);
    lh_test_check_eq(test, lh_mb_link_get_held(&t.link), (lh_u16_t)0);
}

lh_void
lh_mb_link_another_units_frame_is_stepped_over_without_a_timeout(lh_test_t *test)
{
    const lh_u16_t *values;
    lh_u16_t count = 0;

    /* Behind a gateway every unit's answer comes down the same connection. A frame
       for unit 2 used to have no length as far as unit 1 was concerned, and the
       link sat on it until the timeout -- with its own answer right behind it. */
    lh_test_link_t t;
    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
    feed(lh_addr_of(t), k_read3_holding_unit2, (lh_u16_t)sizeof(k_read3_holding_unit2));
    append(lh_addr_of(t), k_read3_holding, (lh_u16_t)sizeof(k_read3_holding));
    lh_test_require_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_answered);
    values = lh_mb_link_take(lh_addr_of(t.link), lh_addr_of(count));
    lh_test_require_ne(test, values, lh_null);
    /* Unit 1's values, not unit 2's 7. */
    lh_test_check_eq(test, values[0], (lh_u16_t)1);
    lh_test_check_eq(test, lh_mb_link_counters_get_failed(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)0);
}

lh_void
lh_mb_link_a_header_that_is_not_modbus_fails_at_once(lh_test_t *test)
{
    lh_test_link_t t;

    /* Protocol id 1. Seven bytes in, there is nothing to wait for: the stream has
       lost its place, and saying so now beats saying it a timeout later. */
    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    lh_byte_t frame[sizeof(k_read3_holding)];
    memcpy(frame, k_read3_holding, sizeof(frame));
    frame[3] = 1;
    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
    feed(lh_addr_of(t), frame, (lh_u16_t)sizeof(frame));
    lh_test_check_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_failed);
    lh_test_check_eq(test, lh_mb_link_get_reason(&t.link), lh_mb_status_garbage);
    lh_test_check_eq(test, lh_mb_link_counters_get_failed(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)1);
    /* Nothing after a lost place can be framed. */
    lh_test_check_eq(test, lh_mb_link_get_held(&t.link), (lh_u16_t)0);
    lh_test_check_eq(test, lh_mb_link_get_state(&t.link), (lh_u8_t)lh_mb_link_idle);
}

lh_void
lh_mb_link_a_length_no_frame_can_have_fails_at_once(lh_test_t *test)
{
    lh_test_link_t t;

    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    lh_byte_t frame[sizeof(k_read3_holding)];
    memcpy(frame, k_read3_holding, sizeof(frame));
    frame[4] = 0xFF;
    frame[5] = 0xFF;
    /* 65535 bytes would never fit, and would never arrive. */
    lh_test_check_eq(test,
                     lh_mb_frame_length(lh_mb_framing_mbap, frame, (lh_u16_t)sizeof(frame),
                                        LH_MB_FC_READ_HOLDING),
                     (lh_u16_t)0);
    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
    feed(lh_addr_of(t), frame, (lh_u16_t)sizeof(frame));
    lh_test_check_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_failed);
    lh_test_check_eq(test, lh_mb_link_get_reason(&t.link), lh_mb_status_garbage);
}

lh_void
lh_mb_link_a_new_connection_starts_with_nothing_held(lh_test_t *test)
{
    lh_test_link_t t;

    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
    feed(lh_addr_of(t), k_read3_holding, 9);
    t.now_us += 2000000;
    lh_test_require_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_failed);
    lh_test_require_eq(test, lh_mb_link_get_held(&t.link), (lh_u16_t)9);

    lh_mb_link_set_stream(lh_addr_of(t.link),
                          lh_addr_of(t.stream)); /* the connection, made again */
    /* Half a frame from the old connection is not a frame. */
    lh_test_check_eq(test, lh_mb_link_get_held(&t.link), (lh_u16_t)0);
}

lh_void
lh_mb_link_an_rtu_frame_for_another_unit_is_not_ours(lh_test_t *test)
{
    lh_u16_t pdu_length = 0;
    lh_byte_t answer[LH_MB_ADU_MAX];
    const lh_u16_t length = lh_mb_encode(lh_mb_framing_rtu, 2, 0, k_read3_holding + 7, 8, answer,
                                         (lh_u16_t)sizeof(answer));

    /* A good CRC says the line is clean, not that the frame is for us. */
    lh_byte_t pdu[LH_MB_ADU_MAX];
    lh_test_check(test,
                  !lh_mb_decode(lh_mb_framing_rtu, 1, answer, length, pdu, lh_addr_of(pdu_length)));
    lh_test_check(test,
                  lh_mb_decode(lh_mb_framing_rtu, 2, answer, length, pdu, lh_addr_of(pdu_length)));
}

/* -- Write one register over a link ----------------------------------------
   Transaction 1, unit 1: 0x1234 to register 10. The request and its echo are the
   same twelve bytes, header and all. */
static const lh_byte_t k_write_one1234_at10[] = {0x00, 0x01, 0x00, 0x00, 0x00, 0x06,
                                                 0x01, 0x06, 0x00, 0x0A, 0x12, 0x34};
static const lh_byte_t k_write_one_refused[] = {0x00, 0x01, 0x00, 0x00, 0x00,
                                                0x03, 0x01, 0x86, 0x02};

lh_void
lh_mb_link_a_single_write_puts_twelve_bytes_on_the_wire(lh_test_t *test)
{
    lh_test_link_t t;

    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    lh_test_require(test, lh_mb_link_write_one(lh_addr_of(t.link), 10, 0x1234));
    lh_test_require_eq(test, t.tcp.out_size, (lh_u16_t)sizeof(k_write_one1234_at10));
    lh_test_check_eq(test, memcmp(t.tcp.out, k_write_one1234_at10, sizeof(k_write_one1234_at10)),
                     0);
    /* One question at a time, writes included. */
    lh_test_check(test, !lh_mb_link_write_one(lh_addr_of(t.link), 11, 1));
}

lh_void
lh_mb_link_the_echo_of_a_single_write_answers_it(lh_test_t *test)
{
    lh_u16_t count = 99;

    lh_test_link_t t;
    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    lh_test_require(test, lh_mb_link_write_one(lh_addr_of(t.link), 10, 0x1234));
    feed(lh_addr_of(t), k_write_one1234_at10, (lh_u16_t)sizeof(k_write_one1234_at10));
    lh_test_require_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_answered);
    lh_test_check_ne(test, lh_mb_link_take(lh_addr_of(t.link), lh_addr_of(count)), lh_null);
    /* A write's answer has no registers in it. */
    lh_test_check_eq(test, count, (lh_u16_t)0);
    lh_test_check_eq(test, lh_mb_link_counters_get_done(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)1);
}

lh_void
lh_mb_link_the_echo_of_another_value_is_not_this_single_write(lh_test_t *test)
{
    lh_test_link_t t;

    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    lh_test_require(test, lh_mb_link_write_one(lh_addr_of(t.link), 10, 0x4321));
    feed(lh_addr_of(t), k_write_one1234_at10, (lh_u16_t)sizeof(k_write_one1234_at10));
    lh_test_check_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_failed);
    /* Asked to store 0x4321, it says it stored 0x1234. */
    lh_test_check_eq(test, lh_mb_link_get_reason(&t.link), lh_mb_status_garbage);
}

lh_void
lh_mb_link_a_refused_single_write_is_a_refusal_and_not_a_failure(lh_test_t *test)
{
    lh_test_link_t t;

    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    lh_test_require(test, lh_mb_link_write_one(lh_addr_of(t.link), 10, 0x1234));
    feed(lh_addr_of(t), k_write_one_refused, (lh_u16_t)sizeof(k_write_one_refused));
    lh_test_check_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_failed);
    lh_test_check_eq(test, lh_mb_link_get_reason(&t.link), lh_mb_status_exception);
    lh_test_check_eq(test, lh_mb_link_counters_get_refused(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)1);
    lh_test_check_eq(test, lh_mb_link_counters_get_failed(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)0);
}

lh_void
lh_mb_link_after_a_single_write_the_link_reads_again(lh_test_t *test)
{
    lh_u16_t count = 0;

    lh_test_link_t t;
    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    lh_test_require(test, lh_mb_link_write_one(lh_addr_of(t.link), 10, 0x1234));
    feed(lh_addr_of(t), k_write_one1234_at10, (lh_u16_t)sizeof(k_write_one1234_at10));
    lh_test_require_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_answered);
    lh_mb_link_release(lh_addr_of(t.link));

    lh_mb_link_set_tx(&t.link, 1); /* the captured read answers transaction 1 */
    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
    feed(lh_addr_of(t), k_read3_holding, (lh_u16_t)sizeof(k_read3_holding));
    lh_test_require_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_answered);
    lh_test_check_ne(test, lh_mb_link_take(lh_addr_of(t.link), lh_addr_of(count)), lh_null);
    lh_test_check_eq(test, count, (lh_u16_t)3);
}

/* -- The stream, not the question ------------------------------------------
   `0` from a read is the end of the stream, ::LH_IO_PENDING is "nothing yet", and
   the two have opposite answers: one is a new connection, the other is patience. A
   link that mixed them up either waits for ever on a socket the device closed, or
   gives up on a device that is merely quiet. */

lh_void
lh_mb_link_nothing_yet_is_waiting_and_not_a_failure(lh_test_t *test)
{
    lh_test_link_t t;

    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
    for (int i = 0; i < 10; ++i)
    {
        lh_test_check_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_waiting);
    }
    lh_test_check_eq(test, lh_mb_link_counters_get_failed(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)0);
}

lh_void
lh_mb_link_the_end_of_the_stream_is_a_lost_stream(lh_test_t *test)
{
    lh_test_link_t t;

    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
    t.tcp.closed = lh_bool_true;
    lh_test_check_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_failed);
    /* The device closed the connection. */
    lh_test_check_eq(test, lh_mb_link_get_reason(&t.link), lh_mb_status_lost);
    lh_test_check_eq(test, lh_mb_link_counters_get_failed(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)1);
    lh_test_check_eq(test, lh_mb_link_get_state(&t.link), (lh_u8_t)lh_mb_link_idle);
}

lh_void
lh_mb_link_a_full_send_buffer_is_not_a_failure(lh_test_t *test)
{
    lh_test_link_t t;

    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    t.tcp.fail_next_send = LH_IO_PENDING;
    /* Nothing went out. */
    lh_test_check(test, !lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
    /* And nothing is wrong. */
    lh_test_check_eq(test, lh_mb_link_counters_get_failed(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)0);
    lh_test_check_eq(test, lh_mb_link_counters_get_sent(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)0);
    /* The next pass asks again. */
    lh_test_check(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
}

lh_void
lh_mb_link_half_a_request_out_is_a_lost_stream(lh_test_t *test)
{
    lh_test_link_t t;

    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    t.tcp.fail_next_send = 5; /* five bytes of twelve */
    lh_test_check(test, !lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
    /* The device will read the next request as the rest of this one. */
    lh_test_check_eq(test, lh_mb_link_get_reason(&t.link), lh_mb_status_lost);
    lh_test_check_eq(test, lh_mb_link_counters_get_failed(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)1);
}

lh_void
lh_mb_link_a_new_stream_forgets_the_question_in_flight(lh_test_t *test)
{
    lh_u16_t count = 0;

    lh_test_link_t t;
    link_setup(lh_addr_of(t), LH_MB_FC_READ_HOLDING);
    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
    t.tcp.closed = lh_bool_true;
    lh_test_require_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_failed);

    /* Reconnected: the same device, a new stream, asked again. */
    t.tcp.closed = lh_bool_false;
    lh_mb_link_set_stream(lh_addr_of(t.link), lh_addr_of(t.stream));
    lh_test_check_eq(test, lh_mb_link_get_reason(&t.link), lh_mb_status_ok);
    lh_mb_link_set_tx(&t.link, 1);
    lh_test_require(test, lh_mb_link_ask(lh_addr_of(t.link), 10, 3));
    feed(lh_addr_of(t), k_read3_holding, (lh_u16_t)sizeof(k_read3_holding));
    lh_test_require_eq(test, lh_mb_link_poll(lh_addr_of(t.link), 1000000), lh_mb_link_answered);
    lh_test_check_ne(test, lh_mb_link_take(lh_addr_of(t.link), lh_addr_of(count)), lh_null);
    lh_test_check_eq(test, count, (lh_u16_t)3);
    /* The counters are the device's and are kept. */
    lh_test_check_eq(test, lh_mb_link_counters_get_failed(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)1);
}

/* -- RTU: what a device emulator found -----------------------------------------
   Each of these is a fault the device emulator put on a real line, and the link
   got wrong before; here it is again with no line, no process and no clock but the
   test's own. */

/* The answer @p unit gives to a read of @p words starting at value @p first. */
lh_u16_t
rtu_answer(lh_byte_t *out, lh_u8_t unit, lh_u16_t words, lh_u16_t first)
{
    lh_byte_t pdu[2 + 2 * LH_MB_READ_MAX];

    pdu[0] = LH_MB_FC_READ_HOLDING;
    pdu[1] = (lh_byte_t)(words * 2);
    for (lh_u16_t i = 0; i < words; ++i)
    {
        pdu[2 + 2 * i] = (lh_byte_t)((first + i) >> 8);
        pdu[3 + 2 * i] = (lh_byte_t)(first + i);
    }
    return lh_mb_encode(lh_mb_framing_rtu, unit, 0, pdu, (lh_u16_t)(2 + 2 * words), out,
                        LH_MB_ADU_MAX);
}

lh_void
setup_rtu(lh_test_link_t *t)
{
    link_setup(t, LH_MB_FC_READ_HOLDING);
    lh_mb_link_set_framing(&t->link, lh_mb_framing_rtu);
}

lh_void
lh_mb_link_rtu_what_came_before_the_question_is_not_its_answer(lh_test_t *test)
{
    lh_u16_t count = 0;

    /* The late answer to the question before: same function, same width. */
    lh_test_link_t t;
    setup_rtu(&t);
    lh_byte_t stale[LH_MB_ADU_MAX];
    feed(&t, stale, rtu_answer(stale, 1, 3, 100));
    lh_test_require(test, lh_mb_link_ask(&t.link, 10, 3));
    /* Read off the line before the question went out. */
    lh_test_check_eq(test, t.tcp.in_at, t.tcp.in_size);
    lh_byte_t fresh[LH_MB_ADU_MAX];
    append(&t, fresh, rtu_answer(fresh, 1, 3, 200));
    lh_test_require_eq(test, lh_mb_link_poll(&t.link, 1000000), lh_mb_link_answered);
    lh_test_check_eq(test, lh_mb_link_take(&t.link, &count)[0], (lh_u16_t)200);
}

lh_void
lh_mb_link_mbap_keeps_what_came_before_the_question(lh_test_t *test)
{
    lh_test_link_t t;
    link_setup(&t, LH_MB_FC_READ_HOLDING);
    feed(&t, k_read3_holding, (lh_u16_t)sizeof(k_read3_holding));
    lh_test_require(test, lh_mb_link_ask(&t.link, 10, 3));
    /* A transaction id tells it apart; nothing is thrown away. */
    lh_test_check_eq(test, t.tcp.in_at, (lh_u16_t)0);
}

lh_void
lh_mb_link_rtu_a_bad_crc_from_our_unit_fails_at_once(lh_test_t *test)
{
    lh_test_link_t t;
    setup_rtu(&t);
    lh_test_require(test, lh_mb_link_ask(&t.link, 10, 3));
    lh_byte_t answer[LH_MB_ADU_MAX];
    const lh_u16_t length = rtu_answer(answer, 1, 3, 7);
    answer[length - 1] ^= 0xFF;
    feed(&t, answer, length);
    /* No timeout: the answer is here. */
    lh_test_require_eq(test, lh_mb_link_poll(&t.link, 1000000), lh_mb_link_failed);
    lh_test_check_eq(test, lh_mb_link_get_reason(&t.link), lh_mb_status_crc);
    lh_test_check_eq(test, lh_mb_link_counters_get_failed(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)1);
}

lh_void
lh_mb_link_rtu_another_units_answer_and_ours_back_to_back(lh_test_t *test)
{
    lh_u16_t count = 0;

    lh_test_link_t t;
    setup_rtu(&t);
    lh_test_require(test, lh_mb_link_ask(&t.link, 10, 3));
    lh_byte_t other[LH_MB_ADU_MAX];
    feed(&t, other, rtu_answer(other, 2, 3, 50));
    lh_byte_t ours[LH_MB_ADU_MAX];
    append(&t, ours, rtu_answer(ours, 1, 3, 60));
    lh_test_require_eq(test, lh_mb_link_poll(&t.link, 1000000), lh_mb_link_answered);
    lh_test_check_eq(test, lh_mb_link_take(&t.link, &count)[0], (lh_u16_t)60);
}

lh_void
lh_mb_link_rtu_another_units_broken_frame_loses_the_place_and_not_the_question(lh_test_t *test)
{
    lh_test_link_t t;
    setup_rtu(&t);
    lh_test_require(test, lh_mb_link_ask(&t.link, 10, 3));
    lh_byte_t other[LH_MB_ADU_MAX];
    const lh_u16_t length = rtu_answer(other, 2, 3, 50);
    other[3] ^= 0x01;
    feed(&t, other, length);
    lh_test_check_eq(test, lh_mb_link_poll(&t.link, 1000000), lh_mb_link_waiting);
    lh_test_check_eq(test, lh_mb_link_get_held(&t.link), (lh_u16_t)0);
}

lh_void
lh_mb_link_rtu_silence_longer_than_the_gap_breaks_a_frame(lh_test_t *test)
{
    lh_test_link_t t;
    setup_rtu(&t);
    lh_mb_link_set_gap_us(&t.link, 4000);
    lh_test_require(test, lh_mb_link_ask(&t.link, 10, 3));
    lh_byte_t answer[LH_MB_ADU_MAX];
    const lh_u16_t length = rtu_answer(answer, 1, 3, 9);
    feed(&t, answer, 4);
    lh_test_check_eq(test, lh_mb_link_poll(&t.link, 1000000), lh_mb_link_waiting);
    t.now_us += 5000;
    append(&t, answer + 4, (lh_u16_t)(length - 4));
    /* The tail alone is no frame. */
    lh_test_check_eq(test, lh_mb_link_poll(&t.link, 1000000), lh_mb_link_waiting);
    lh_test_check_eq(test, lh_mb_link_get_held(&t.link), (lh_u16_t)(length - 4));
}

lh_void
lh_mb_link_rtu_silence_within_the_gap_does_not(lh_test_t *test)
{
    lh_test_link_t t;
    setup_rtu(&t);
    lh_mb_link_set_gap_us(&t.link, 4000);
    lh_test_require(test, lh_mb_link_ask(&t.link, 10, 3));
    lh_byte_t answer[LH_MB_ADU_MAX];
    const lh_u16_t length = rtu_answer(answer, 1, 3, 9);
    feed(&t, answer, 4);
    lh_test_check_eq(test, lh_mb_link_poll(&t.link, 1000000), lh_mb_link_waiting);
    t.now_us += 3000;
    append(&t, answer + 4, (lh_u16_t)(length - 4));
    lh_test_check_eq(test, lh_mb_link_poll(&t.link, 1000000), lh_mb_link_answered);
}

lh_void
lh_mb_link_rtu_a_broadcast_write_is_done_once_sent(lh_test_t *test)
{
    lh_test_link_t t;
    setup_rtu(&t);
    lh_mb_link_set_unit(&t.link, LH_MB_UNIT_BROADCAST);
    lh_test_check(test, lh_mb_link_is_broadcast(&t.link));
    lh_test_require(test, lh_mb_link_write_one(&t.link, 5, 6));
    lh_test_check_eq(test, lh_mb_link_get_state(&t.link), (lh_u8_t)lh_mb_link_answered);
    lh_test_check_eq(test, lh_mb_link_counters_get_done(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)1);
    lh_mb_link_release(&t.link);
    /* Nobody would answer a broadcast read. */
    lh_test_check(test, !lh_mb_link_ask(&t.link, 0, 1));
}

lh_void
lh_mb_link_mbap_unit_zero_is_not_a_broadcast(lh_test_t *test)
{
    lh_test_link_t t;
    link_setup(&t, LH_MB_FC_READ_HOLDING);
    lh_mb_link_set_unit(&t.link, LH_MB_UNIT_BROADCAST);
    lh_test_check(test, !lh_mb_link_is_broadcast(&t.link));
}

lh_void
lh_mb_link_a_refusal_keeps_its_exception_code_until_the_next_question(lh_test_t *test)
{
    const lh_byte_t busy[] = {0x00, 0x01, 0x00, 0x00, 0x00, 0x03, 0x01, 0x83, 0x06};

    lh_test_link_t t;
    link_setup(&t, LH_MB_FC_READ_HOLDING);
    lh_test_require(test, lh_mb_link_ask(&t.link, 10, 3));
    feed(&t, busy, (lh_u16_t)sizeof(busy));
    lh_test_require_eq(test, lh_mb_link_poll(&t.link, 1000000), lh_mb_link_failed);
    /* Busy: ask again, not stop asking. */
    lh_test_check_eq(test, lh_mb_link_get_exception(&t.link), (lh_u8_t)0x06);
    lh_test_require(test, lh_mb_link_ask(&t.link, 10, 3));
    lh_test_check_eq(test, lh_mb_link_get_exception(&t.link), (lh_u8_t)0);
}

lh_void
lh_mb_link_settle_sends_each_kind_of_answer_to_its_own_counter(lh_test_t *test)
{
    lh_test_link_t t;
    link_setup(&t, LH_MB_FC_READ_HOLDING);
    const lh_mb_link_counters_t *c = lh_mb_link_get_counters(&t.link);

    lh_test_check_eq(test, lh_mb_link_settle(&t.link, lh_mb_status_ok), lh_mb_link_answered);
    lh_test_check_eq(test, lh_mb_link_counters_get_done(c), (lh_u32_t)1);
    lh_test_check_eq(test, lh_mb_link_settle(&t.link, lh_mb_status_partial), lh_mb_link_failed);
    lh_test_check_eq(test, lh_mb_link_get_reason(&t.link), lh_mb_status_partial);
    /* A short answer is a fault. */
    lh_test_check_eq(test, lh_mb_link_counters_get_failed(c), (lh_u32_t)1);
    lh_test_check_eq(test, lh_mb_link_counters_get_done(c), (lh_u32_t)1);
    lh_test_check_eq(test, lh_mb_link_settle(&t.link, lh_mb_status_exception), lh_mb_link_failed);
    lh_test_check_eq(test, lh_mb_link_counters_get_refused(c), (lh_u32_t)1);
    /* A refusal is an answer. */
    lh_test_check_eq(test, lh_mb_link_counters_get_failed(c), (lh_u32_t)1);
    lh_test_check_eq(test, lh_mb_link_settle(&t.link, lh_mb_status_garbage), lh_mb_link_failed);
    lh_test_check_eq(test, lh_mb_link_counters_get_failed(c), (lh_u32_t)2);
    lh_test_check_eq(test, lh_mb_link_get_reason(&t.link), lh_mb_status_garbage);
    /* Failed is a result, not a place. */
    lh_test_check_eq(test, lh_mb_link_get_state(&t.link), (lh_u8_t)lh_mb_link_idle);
}

lh_void
lh_mb_link_rtu_a_flush_that_finds_the_stream_closed_loses_it(lh_test_t *test)
{
    lh_test_link_t t;
    link_setup(&t, LH_MB_FC_READ_HOLDING);
    lh_mb_link_set_framing(&t.link, lh_mb_framing_rtu);
    t.tcp.closed = lh_bool_true;
    lh_test_check(test, !lh_mb_link_try_flush(&t.link));
    lh_test_check_eq(test, lh_mb_link_get_reason(&t.link), lh_mb_status_lost);
    /* And no question goes out on it. */
    lh_test_check(test, !lh_mb_link_ask(&t.link, 0, 1));
}

/* -- RTU: an answer that comes after its question timed out --------------------
   An RTU answer carries no request id. A device that sits on a question longer than
   the timeout answers it after the next question has gone out, and the link reads that
   answer -- same unit, same function, same width -- as the answer to the next one, with
   the values of the one before. The only thing that tells them apart is time: a question
   goes out after a failed one only when the line has been quiet (::lh_mb_link_set_quiet_us),
   and what arrives meanwhile is thrown away. */

#define TIMEOUT_US 1000000
#define QUIET_US 500000

/* A question that nobody answers within the timeout; the link is idle and failed after it. */
lh_void
ask_and_time_out(lh_test_t *test, lh_test_link_t *t)
{
    lh_test_require(test, lh_mb_link_ask(&t->link, 10, 3));
    t->now_us += TIMEOUT_US + 1;
    lh_test_require_eq(test, lh_mb_link_poll(&t->link, TIMEOUT_US), lh_mb_link_failed);
    lh_test_require_eq(test, lh_mb_link_get_reason(&t->link), lh_mb_status_short);
}

lh_void
lh_mb_link_rtu_without_a_quiet_the_late_answer_is_taken_for_the_next_one(lh_test_t *test)
{
    lh_u16_t count = 0;
    lh_test_link_t t;

    setup_rtu(&t);
    ask_and_time_out(test, &t);
    lh_test_require(test, lh_mb_link_ask(&t.link, 10, 3));
    lh_byte_t late[LH_MB_ADU_MAX];
    feed(&t, late, rtu_answer(late, 1, 3, 100));
    lh_test_require_eq(test, lh_mb_link_poll(&t.link, TIMEOUT_US), lh_mb_link_answered);
    /* The values of the question before, accepted: the default does not guard. */
    lh_test_check_eq(test, lh_mb_link_take(&t.link, &count)[0], (lh_u16_t)100);
}

lh_void
lh_mb_link_rtu_a_late_answer_after_a_timeout_is_thrown_away(lh_test_t *test)
{
    lh_u16_t count = 0;
    lh_test_link_t t;

    setup_rtu(&t);
    lh_mb_link_set_quiet_us(&t.link, QUIET_US);
    ask_and_time_out(test, &t);
    const lh_u16_t first = t.tcp.out_size;

    lh_test_require(test, lh_mb_link_ask(&t.link, 10, 3));
    /* Held back: the line has not been quiet yet. */
    lh_test_check_eq(test, t.tcp.out_size, first);
    lh_test_check_eq(test, lh_mb_link_get_state(&t.link), (lh_u8_t)lh_mb_link_waiting);

    /* The device answers the first question now. */
    t.now_us += 100000;
    lh_byte_t late[LH_MB_ADU_MAX];
    feed(&t, late, rtu_answer(late, 1, 3, 100));
    lh_test_check_eq(test, lh_mb_link_poll(&t.link, TIMEOUT_US), lh_mb_link_waiting);
    /* Thrown away, not kept. */
    lh_test_check_eq(test, lh_mb_link_get_held(&t.link), (lh_u16_t)0);

    /* Quiet counts from the last byte: 400 ms after it is not enough, 500 ms is. */
    t.now_us += QUIET_US - 100000;
    lh_test_check_eq(test, lh_mb_link_poll(&t.link, TIMEOUT_US), lh_mb_link_waiting);
    lh_test_check_eq(test, t.tcp.out_size, first);
    t.now_us += 100000;
    lh_test_check_eq(test, lh_mb_link_poll(&t.link, TIMEOUT_US), lh_mb_link_waiting);
    /* Now the second question goes out. */
    lh_test_check_eq(test, t.tcp.out_size, (lh_u16_t)(2 * first));

    lh_byte_t fresh[LH_MB_ADU_MAX];
    feed(&t, fresh, rtu_answer(fresh, 1, 3, 200));
    lh_test_require_eq(test, lh_mb_link_poll(&t.link, TIMEOUT_US), lh_mb_link_answered);
    /* Its own answer. */
    lh_test_check_eq(test, lh_mb_link_take(&t.link, &count)[0], (lh_u16_t)200);
}

lh_void
lh_mb_link_rtu_the_timeout_of_a_held_back_question_starts_when_it_goes_out(lh_test_t *test)
{
    lh_u16_t count = 0;
    lh_test_link_t t;

    setup_rtu(&t);
    lh_mb_link_set_quiet_us(&t.link, QUIET_US);
    ask_and_time_out(test, &t);
    lh_test_require(test, lh_mb_link_ask(&t.link, 10, 3));
    t.now_us += QUIET_US;
    lh_test_check_eq(test, lh_mb_link_poll(&t.link, TIMEOUT_US), lh_mb_link_waiting);
    /* 900 ms after it went out, 1.4 s after it was asked: not a timeout yet. */
    t.now_us += 900000;
    lh_test_check_eq(test, lh_mb_link_poll(&t.link, TIMEOUT_US), lh_mb_link_waiting);
    lh_byte_t answer[LH_MB_ADU_MAX];
    feed(&t, answer, rtu_answer(answer, 1, 3, 7));
    lh_test_require_eq(test, lh_mb_link_poll(&t.link, TIMEOUT_US), lh_mb_link_answered);
    lh_test_check_eq(test, lh_mb_link_take(&t.link, &count)[0], (lh_u16_t)7);
}

lh_void
lh_mb_link_rtu_a_line_that_never_goes_quiet_ends_the_question_as_a_timeout(lh_test_t *test)
{
    lh_test_link_t t;

    setup_rtu(&t);
    lh_mb_link_set_quiet_us(&t.link, QUIET_US);
    ask_and_time_out(test, &t);
    const lh_u16_t first = t.tcp.out_size;

    lh_test_require(test, lh_mb_link_ask(&t.link, 10, 3));
    lh_byte_t noise[LH_MB_ADU_MAX];
    const lh_u16_t length = rtu_answer(noise, 1, 3, 1);
    lh_mb_link_state_t state = lh_mb_link_waiting;

    for (int i = 0; i < 20 && state == lh_mb_link_waiting; ++i)
    {
        t.now_us += 100000; /* a frame every 100 ms: never 500 ms of silence */
        feed(&t, noise, length);
        state = lh_mb_link_poll(&t.link, TIMEOUT_US);
    }
    lh_test_check_eq(test, state, lh_mb_link_failed);
    lh_test_check_eq(test, lh_mb_link_get_reason(&t.link), lh_mb_status_short);
    /* And nothing was sent into the noise. */
    lh_test_check_eq(test, t.tcp.out_size, first);
    lh_test_check_eq(test, lh_mb_link_get_pending_length(&t.link), (lh_u16_t)0);
}

lh_void
lh_mb_link_rtu_a_new_stream_has_to_be_heard_quiet_too(lh_test_t *test)
{
    lh_test_link_t t;

    setup_rtu(&t);
    lh_mb_link_set_quiet_us(&t.link, QUIET_US);
    lh_mb_link_set_stream(&t.link, &t.stream);
    lh_test_require(test, lh_mb_link_ask(&t.link, 10, 3));
    /* What the last session left may still come. */
    lh_test_check_eq(test, t.tcp.out_size, (lh_u16_t)0);
    t.now_us += QUIET_US;
    lh_test_check_eq(test, lh_mb_link_poll(&t.link, TIMEOUT_US), lh_mb_link_waiting);
    lh_test_check_gt(test, t.tcp.out_size, (lh_u16_t)0);
}

lh_void
lh_mb_link_rtu_a_line_just_opened_can_be_made_to_owe_more_than_a_failed_one(lh_test_t *test)
{
    lh_test_link_t t;

    setup_rtu(&t);
    lh_mb_link_set_quiet_us(&t.link, QUIET_US);
    lh_mb_link_require_quiet(&t.link, 3 * QUIET_US);
    lh_test_require(test, lh_mb_link_ask(&t.link, 10, 3));
    lh_test_check_eq(test, t.tcp.out_size, (lh_u16_t)0);

    /* Silence counts from the last byte: a frame at 1 s puts the end at 2.5 s. */
    t.now_us += 2 * QUIET_US;
    lh_byte_t late[LH_MB_ADU_MAX];
    feed(&t, late, rtu_answer(late, 1, 3, 100));
    lh_test_check_eq(test, lh_mb_link_poll(&t.link, TIMEOUT_US), lh_mb_link_waiting);
    t.now_us += 2 * QUIET_US;
    lh_test_check_eq(test, lh_mb_link_poll(&t.link, TIMEOUT_US), lh_mb_link_waiting);
    /* 0.5 s is the quiet after a failure, not this. */
    lh_test_check_eq(test, t.tcp.out_size, (lh_u16_t)0);
    t.now_us += QUIET_US;
    lh_test_check_eq(test, lh_mb_link_poll(&t.link, TIMEOUT_US), lh_mb_link_waiting);
    lh_test_check_gt(test, t.tcp.out_size, (lh_u16_t)0);
}

lh_void
lh_mb_link_rtu_a_failure_does_not_shorten_what_the_opening_asked_for(lh_test_t *test)
{
    lh_test_link_t t;

    setup_rtu(&t);
    lh_mb_link_set_quiet_us(&t.link, QUIET_US);
    lh_mb_link_require_quiet(&t.link, 3 * QUIET_US);
    lh_test_require(test, lh_mb_link_ask(&t.link, 10, 3));
    /* Noise all the way to the bound (the wait and the timeout) ends the question; the
       link goes on owing the longer of the two. */
    lh_byte_t noise[LH_MB_ADU_MAX];
    const lh_u16_t length = rtu_answer(noise, 1, 3, 1);
    lh_mb_link_state_t state = lh_mb_link_waiting;

    for (int i = 0; i < 40 && state == lh_mb_link_waiting; ++i)
    {
        t.now_us += 100000;
        feed(&t, noise, length);
        state = lh_mb_link_poll(&t.link, TIMEOUT_US);
    }
    lh_test_require_eq(test, state, lh_mb_link_failed);
    lh_test_check_eq(test, lh_mb_link_get_settle_us(&t.link), 3 * QUIET_US);
}

lh_void
lh_mb_link_rtu_a_question_after_an_answer_is_not_held_back(lh_test_t *test)
{
    lh_test_link_t t;

    setup_rtu(&t);
    lh_mb_link_set_quiet_us(&t.link, QUIET_US);
    lh_test_require(test, lh_mb_link_ask(&t.link, 10, 3));
    lh_byte_t answer[LH_MB_ADU_MAX];
    feed(&t, answer, rtu_answer(answer, 1, 3, 7));
    lh_test_require_eq(test, lh_mb_link_poll(&t.link, TIMEOUT_US), lh_mb_link_answered);
    lh_mb_link_release(&t.link);
    const lh_u16_t first = t.tcp.out_size;

    lh_test_require(test, lh_mb_link_ask(&t.link, 10, 3));
    /* A good answer leaves nothing to wait for. */
    lh_test_check_gt(test, t.tcp.out_size, first);
}

lh_void
lh_mb_link_rtu_a_refusal_is_an_answer_and_does_not_hold_the_next_question_back(lh_test_t *test)
{
    lh_test_link_t t;

    setup_rtu(&t);
    lh_mb_link_set_quiet_us(&t.link, QUIET_US);
    lh_test_require(test, lh_mb_link_ask(&t.link, 10, 3));
    const lh_u16_t first = t.tcp.out_size;
    lh_byte_t refusal[LH_MB_ADU_MAX];
    const lh_byte_t pdu[2] = {(lh_byte_t)(LH_MB_FC_READ_HOLDING | 0x80), 0x02};
    feed(&t, refusal, lh_mb_encode(lh_mb_framing_rtu, 1, 0, pdu, 2, refusal, LH_MB_ADU_MAX));
    lh_test_require_eq(test, lh_mb_link_poll(&t.link, TIMEOUT_US), lh_mb_link_failed);
    lh_test_require_eq(test, lh_mb_link_get_reason(&t.link), lh_mb_status_exception);

    lh_test_require(test, lh_mb_link_ask(&t.link, 10, 3));
    lh_test_check_gt(test, t.tcp.out_size, first);
}

lh_void
lh_mb_link_mbap_a_timeout_does_not_hold_the_next_question_back(lh_test_t *test)
{
    lh_test_link_t t;

    link_setup(&t, LH_MB_FC_READ_HOLDING);
    lh_mb_link_set_quiet_us(&t.link, QUIET_US);
    lh_test_require(test, lh_mb_link_ask(&t.link, 10, 3));
    const lh_u16_t first = t.tcp.out_size;
    t.now_us += TIMEOUT_US + 1;
    lh_test_require_eq(test, lh_mb_link_poll(&t.link, TIMEOUT_US), lh_mb_link_failed);
    lh_test_require(test, lh_mb_link_ask(&t.link, 10, 3));
    /* The transaction id tells a late answer; nothing waits. */
    lh_test_check_gt(test, t.tcp.out_size, first);
}

lh_void
lh_mb_link_rtu_a_broadcast_is_not_held_back(lh_test_t *test)
{
    lh_test_link_t t;

    setup_rtu(&t);
    lh_mb_link_set_quiet_us(&t.link, QUIET_US);
    ask_and_time_out(test, &t);
    const lh_u16_t first = t.tcp.out_size;
    const lh_u16_t value = 5;

    lh_mb_link_set_unit(&t.link, LH_MB_UNIT_BROADCAST);
    lh_test_require(test, lh_mb_link_write(&t.link, 0, &value, 1));
    /* Nobody answers it, so there is nothing to confuse. */
    lh_test_check_gt(test, t.tcp.out_size, first);
}

/* -- An answer of another width is not this question's answer --------------------
   A question for nineteen registers is answered with nineteen words. An RTU answer
   that carries one, with a good CRC, the right unit and the right function, is the late
   answer to some other question, and its words are the values of other registers: taken
   for the answer, they land in the image at the first address of this one. Asked for
   fewer is no kind of answer, so it fails the question, and on RTU it holds the next
   one back like any other failure. */
lh_void
lh_mb_link_rtu_an_answer_of_another_width_fails_the_question_and_holds_the_next_back(
    lh_test_t *test)
{
    lh_u16_t count = 0;
    lh_test_link_t t;

    setup_rtu(&t);
    lh_mb_link_set_quiet_us(&t.link, QUIET_US);
    lh_test_require(test, lh_mb_link_ask(&t.link, 10, 19));
    lh_byte_t late[LH_MB_ADU_MAX];
    feed(&t, late, rtu_answer(late, 1, 1, 8743));
    lh_test_require_eq(test, lh_mb_link_poll(&t.link, TIMEOUT_US), lh_mb_link_failed);
    lh_test_check_eq(test, lh_mb_link_get_reason(&t.link), lh_mb_status_partial);
    /* No words from a failed question. */
    lh_test_check_eq(test, lh_mb_link_take(&t.link, &count), lh_null);
    lh_test_check_eq(test, lh_mb_link_counters_get_failed(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)1);
    lh_test_check_eq(test, lh_mb_link_counters_get_done(lh_mb_link_get_counters(&t.link)),
                     (lh_u32_t)0);

    const lh_u16_t first = t.tcp.out_size;

    lh_test_require(test, lh_mb_link_ask(&t.link, 10, 19));
    /* Held back: the line has not been quiet yet. */
    lh_test_check_eq(test, t.tcp.out_size, first);
    lh_test_check_eq(test, lh_mb_link_get_state(&t.link), (lh_u8_t)lh_mb_link_waiting);
}

lh_void
lh_mb_link_rtu_the_whole_width_is_still_an_answer(lh_test_t *test)
{
    lh_u16_t count = 0;
    lh_test_link_t t;

    setup_rtu(&t);
    lh_mb_link_set_quiet_us(&t.link, QUIET_US);
    lh_test_require(test, lh_mb_link_ask(&t.link, 10, 19));
    lh_byte_t answer[LH_MB_ADU_MAX];
    feed(&t, answer, rtu_answer(answer, 1, 19, 100));
    lh_test_require_eq(test, lh_mb_link_poll(&t.link, TIMEOUT_US), lh_mb_link_answered);
    lh_test_check_ne(test, lh_mb_link_take(&t.link, &count), lh_null);
    lh_test_check_eq(test, count, (lh_u16_t)19);
}

lh_void
lh_mb_link_mbap_an_answer_of_another_width_fails_the_question_without_a_wait(lh_test_t *test)
{
    lh_u16_t count = 0;
    lh_test_link_t t;

    link_setup(&t, LH_MB_FC_READ_HOLDING);
    lh_test_require(test, lh_mb_link_ask(&t.link, 10, 19));
    const lh_byte_t pdu[4] = {LH_MB_FC_READ_HOLDING, 2, 0x22, 0x27};
    lh_byte_t frame[LH_MB_ADU_MAX];
    feed(&t, frame, lh_mb_encode(lh_mb_framing_mbap, 1, 1, pdu, 4, frame, LH_MB_ADU_MAX));
    lh_test_require_eq(test, lh_mb_link_poll(&t.link, TIMEOUT_US), lh_mb_link_failed);
    lh_test_check_eq(test, lh_mb_link_get_reason(&t.link), lh_mb_status_partial);
    lh_test_check_eq(test, lh_mb_link_take(&t.link, &count), lh_null);

    const lh_u16_t first = t.tcp.out_size;

    lh_test_require(test, lh_mb_link_ask(&t.link, 10, 19));
    /* A transaction id says what is late: nothing to wait for. */
    lh_test_check_gt(test, t.tcp.out_size, first);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(lh_mb_link, a_captured_tcp_frame_is_fifteen_bytes_and_not_sixteen),
    lh_test_entry_of(lh_mb_link, a_frame_is_not_complete_before_the_arithmetic_says_so),
    lh_test_entry_of(lh_mb_link, another_devices_frame_is_not_ours),
    lh_test_entry_of(lh_mb_link, the_pdu_of_a_captured_frame_is_what_is_left_after_the_header),
    lh_test_entry_of(lh_mb_link, decoding_does_not_truncate_the_final_register),
    lh_test_entry_of(lh_mb_link, an_encoded_tcp_request_is_twelve_bytes_with_no_byte_after_the_pdu),
    lh_test_entry_of(lh_mb_link, the_frame_buffer_holds_the_widest_answer_the_link_may_ask_for),
    lh_test_entry_of(lh_mb_link, a_link_asks_with_the_function_code_it_was_given),
    lh_test_entry_of(lh_mb_link, an_input_answer_does_not_answer_a_holding_question),
    lh_test_entry_of(lh_mb_link, a_holding_answer_answers_a_holding_question_in_both_banks),
    lh_test_entry_of(lh_mb_link, the_answer_a_device_sent_is_the_answer_the_link_holds),
    lh_test_entry_of(lh_mb_link, an_answer_arriving_one_byte_at_a_time_is_the_same_answer),
    lh_test_entry_of(lh_mb_link, a_timeout_leaves_the_link_able_to_be_asked_again),
    lh_test_entry_of(lh_mb_link, a_device_that_stops_answering_still_counts_as_failed),
    lh_test_entry_of(lh_mb_link, a_refusal_is_counted_as_a_refusal_and_not_as_a_failure),
    lh_test_entry_of(lh_mb_link, eight_refusals_in_a_row_are_not_eight_failures),
    lh_test_entry_of(lh_mb_link, asking_again_clears_the_verdict_of_the_last_question),
    lh_test_entry_of(lh_mb_link, a_socket_error_leaves_the_link_able_to_be_asked_again),
    lh_test_entry_of(lh_mb_link, an_answer_to_the_other_question_is_not_an_answer_to_this_one),
    lh_test_entry_of(lh_mb_link, a_link_works_on_a_machine_that_has_been_up_for_days),
    lh_test_entry_of(lh_mb_link, the_timestamp_is_as_wide_as_the_clock_that_fills_it),
    lh_test_entry_of(lh_mb_link, a_link_asks_one_question_at_a_time),
    lh_test_entry_of(lh_mb_link, a_link_does_not_wait_for_an_answer_it_has_not_asked_for),
    lh_test_entry_of(lh_mb_link, an_rtu_request_is_the_unit_the_pdu_and_two_crc_bytes),
    lh_test_entry_of(lh_mb_link, a_write_puts_the_captured_request_on_the_wire),
    lh_test_entry_of(lh_mb_link, the_echo_of_a_write_answers_it_and_carries_no_values),
    lh_test_entry_of(lh_mb_link, the_echo_of_another_write_is_not_this_one),
    lh_test_entry_of(lh_mb_link, a_refused_write_is_a_refusal_and_not_a_failure),
    lh_test_entry_of(lh_mb_link, after_a_write_the_link_reads_with_its_own_code_again),
    lh_test_entry_of(lh_mb_link, a_late_answer_is_not_the_answer_to_the_next_question),
    lh_test_entry_of(lh_mb_link, a_late_answer_and_this_one_in_one_recv_is_this_one),
    lh_test_entry_of(lh_mb_link, half_a_late_answer_is_completed_and_stepped_over),
    lh_test_entry_of(lh_mb_link, the_bytes_after_an_answer_are_the_next_frame),
    lh_test_entry_of(lh_mb_link, another_units_frame_is_stepped_over_without_a_timeout),
    lh_test_entry_of(lh_mb_link, a_header_that_is_not_modbus_fails_at_once),
    lh_test_entry_of(lh_mb_link, a_length_no_frame_can_have_fails_at_once),
    lh_test_entry_of(lh_mb_link, a_new_connection_starts_with_nothing_held),
    lh_test_entry_of(lh_mb_link, an_rtu_frame_for_another_unit_is_not_ours),
    lh_test_entry_of(lh_mb_link, a_single_write_puts_twelve_bytes_on_the_wire),
    lh_test_entry_of(lh_mb_link, the_echo_of_a_single_write_answers_it),
    lh_test_entry_of(lh_mb_link, the_echo_of_another_value_is_not_this_single_write),
    lh_test_entry_of(lh_mb_link, a_refused_single_write_is_a_refusal_and_not_a_failure),
    lh_test_entry_of(lh_mb_link, after_a_single_write_the_link_reads_again),
    lh_test_entry_of(lh_mb_link, nothing_yet_is_waiting_and_not_a_failure),
    lh_test_entry_of(lh_mb_link, the_end_of_the_stream_is_a_lost_stream),
    lh_test_entry_of(lh_mb_link, a_full_send_buffer_is_not_a_failure),
    lh_test_entry_of(lh_mb_link, half_a_request_out_is_a_lost_stream),
    lh_test_entry_of(lh_mb_link, a_new_stream_forgets_the_question_in_flight),
    lh_test_entry_of(lh_mb_link, rtu_what_came_before_the_question_is_not_its_answer),
    lh_test_entry_of(lh_mb_link, mbap_keeps_what_came_before_the_question),
    lh_test_entry_of(lh_mb_link, rtu_a_bad_crc_from_our_unit_fails_at_once),
    lh_test_entry_of(lh_mb_link, rtu_another_units_answer_and_ours_back_to_back),
    lh_test_entry_of(lh_mb_link,
                     rtu_another_units_broken_frame_loses_the_place_and_not_the_question),
    lh_test_entry_of(lh_mb_link, rtu_silence_longer_than_the_gap_breaks_a_frame),
    lh_test_entry_of(lh_mb_link, rtu_silence_within_the_gap_does_not),
    lh_test_entry_of(lh_mb_link, rtu_a_broadcast_write_is_done_once_sent),
    lh_test_entry_of(lh_mb_link, mbap_unit_zero_is_not_a_broadcast),
    lh_test_entry_of(lh_mb_link, a_refusal_keeps_its_exception_code_until_the_next_question),
    lh_test_entry_of(lh_mb_link, settle_sends_each_kind_of_answer_to_its_own_counter),
    lh_test_entry_of(lh_mb_link, rtu_a_flush_that_finds_the_stream_closed_loses_it),
    lh_test_entry_of(lh_mb_link, rtu_without_a_quiet_the_late_answer_is_taken_for_the_next_one),
    lh_test_entry_of(lh_mb_link, rtu_a_late_answer_after_a_timeout_is_thrown_away),
    lh_test_entry_of(lh_mb_link, rtu_the_timeout_of_a_held_back_question_starts_when_it_goes_out),
    lh_test_entry_of(lh_mb_link, rtu_a_line_that_never_goes_quiet_ends_the_question_as_a_timeout),
    lh_test_entry_of(lh_mb_link, rtu_a_new_stream_has_to_be_heard_quiet_too),
    lh_test_entry_of(lh_mb_link, rtu_a_line_just_opened_can_be_made_to_owe_more_than_a_failed_one),
    lh_test_entry_of(lh_mb_link, rtu_a_failure_does_not_shorten_what_the_opening_asked_for),
    lh_test_entry_of(lh_mb_link, rtu_a_question_after_an_answer_is_not_held_back),
    lh_test_entry_of(lh_mb_link,
                     rtu_a_refusal_is_an_answer_and_does_not_hold_the_next_question_back),
    lh_test_entry_of(lh_mb_link, mbap_a_timeout_does_not_hold_the_next_question_back),
    lh_test_entry_of(lh_mb_link, rtu_a_broadcast_is_not_held_back),
    lh_test_entry_of(lh_mb_link,
                     rtu_an_answer_of_another_width_fails_the_question_and_holds_the_next_back),
    lh_test_entry_of(lh_mb_link, rtu_the_whole_width_is_still_an_answer),
    lh_test_entry_of(lh_mb_link, mbap_an_answer_of_another_width_fails_the_question_without_a_wait),
};

const lh_test_list_t lh_core_net_modbus_link_tests = lh_test_list_initializer(entries);
