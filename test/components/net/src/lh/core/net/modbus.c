#include <stdio.h>
#include <string.h>

#include <lh/core/net/modbus.h>
#include <lh/core/net/modbus/initializer.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/* -- CRC -------------------------------------------------------------------
   One external anchor: the check value the specification publishes, for the nine
   digits and nothing else. The string has to be exactly "123456789" — an "ABCD"
   in front of it is still a perfectly good string to checksum and a completely
   different answer, and a test that puts one there stops testing the vector. */

lh_void
lh_mb_crc16_matches_the_vector_of_the_specification(lh_test_t *test)
{
    const lh_byte_t digits[] = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
    const lh_byte_t empty[1] = {0};

    lh_test_check_eq(test, lh_mb_crc16(digits, (lh_u16_t)sizeof(digits)), (lh_u16_t)0x4B37);
    lh_test_check_eq(test, lh_mb_crc16(empty, 0), (lh_u16_t)0xFFFF);
}

lh_void
lh_mb_crc16_of_nothing_is_the_seed_and_not_zero(lh_test_t *test)
{
    /* A CRC that starts at zero reads a line that never sent anything as a frame
       that sent exactly the right things. */
    lh_test_check_eq(test, lh_mb_crc16(lh_null, 8), (lh_u16_t)0xFFFF);
}

/* -- Frames ----------------------------------------------------------------
   The bytes of a request are asserted directly. Its CRC is **not** asserted as a
   constant, because a constant here is a number remembered rather than derived —
   and a remembered number is how this file came to claim a frame was 0xF5C8 when
   both halves of the code agreed it was 0x0E04. The CRC is anchored once, above,
   and every frame below is checked by the same function a device's frame goes
   through, which is the check that actually matters. */

lh_void
lh_mb_a_read_is_the_request_and_its_crc_low_byte_first(lh_test_t *test)
{
    lh_byte_t adu[LH_MB_ADU_MAX];
    const lh_u16_t length =
        lh_mb_build_read(adu, LH_MB_ADU_MAX, 1, LH_MB_FC_READ_HOLDING, 0x0010, 3);
    const lh_byte_t request[] = {0x01, 0x03, 0x00, 0x10, 0x00, 0x03};
    const lh_u16_t crc = lh_mb_crc16(adu, (lh_u16_t)sizeof(request));

    /* Unit, code, address, count, CRC. */
    lh_test_check_eq(test, length, (lh_u16_t)8);
    for (lh_u16_t i = 0; i < sizeof(request); ++i)
    {
        lh_test_at(test, i);
        lh_test_check_eq(test, adu[i], request[i]);
    }
    /* Low byte first: the CRC goes out least significant byte first, and a frame
       that gets this backwards is refused by every device and by every parser
       that checks. */
    lh_test_check_eq(test, adu[6], (lh_byte_t)(crc & 0xFF));
    lh_test_check_eq(test, adu[7], (lh_byte_t)(crc >> 8));
}

lh_void
lh_mb_a_read_that_the_protocol_forbids_is_not_built(lh_test_t *test)
{
    lh_byte_t adu[LH_MB_ADU_MAX];

    /* Zero registers is not a question. */
    lh_test_check_eq(test, lh_mb_build_read(adu, LH_MB_ADU_MAX, 1, LH_MB_FC_READ_HOLDING, 0, 0),
                     (lh_u16_t)0);
    /* 126 registers is past what one read may ask for. */
    lh_test_check_eq(
        test, lh_mb_build_read(adu, LH_MB_ADU_MAX, 1, LH_MB_FC_READ_HOLDING, 0, LH_MB_READ_MAX + 1),
        (lh_u16_t)0);
    /* A buffer that cannot hold the frame gets no frame. */
    lh_test_check_eq(test, lh_mb_build_read(adu, 4, 1, LH_MB_FC_READ_HOLDING, 0, 1), (lh_u16_t)0);
    /* A function code that is not a read is not a read. */
    lh_test_check_eq(test, lh_mb_build_read(adu, LH_MB_ADU_MAX, 1, 0x2B, 0, 1), (lh_u16_t)0);
}

lh_void
lh_mb_a_write_carries_the_words_and_stays_inside_the_frame(lh_test_t *test)
{
    const lh_u16_t values[2] = {0x1234, 0xABCD};
    lh_byte_t adu[LH_MB_ADU_MAX];
    const lh_u16_t length = lh_mb_build_write(adu, LH_MB_ADU_MAX, 1, 0x0020, values, 2);

    /* Unit, code, address, count, bytes, two words, CRC. */
    lh_test_check_eq(test, length, (lh_u16_t)13);
    lh_test_check_eq(test, adu[0], 0x01);
    lh_test_check_eq(test, adu[1], LH_MB_FC_WRITE_MANY);
    /* Four bytes for two registers. */
    lh_test_check_eq(test, adu[6], 4);
    lh_test_check_eq(test, adu[7], 0x12);
    lh_test_check_eq(test, adu[8], 0x34);
    /* The second word sits at bytes 9 and 10. */
    lh_test_check_eq(test, adu[10], 0xCD);
    /* The frame it built has to pass the same check every frame from a device
       passes, or a device that answers us correctly would be the only one whose
       words we trusted. */
    lh_test_check_eq(test, lh_mb_crc16(adu, (lh_u16_t)(length - 2)),
                     (lh_u16_t)((lh_u16_t)adu[length - 1] << 8 | adu[length - 2]));
}

lh_void
lh_mb_a_write_of_many_stops_at_123_registers_and_not_at_the_read_limit(lh_test_t *test)
{
    lh_u16_t values[LH_MB_READ_MAX] = {0};

    /* 0x10 carries a byte count, an address and a quantity on top of its words, and
       its limit is 123 (0x7B). 124 and 125 are reads' numbers: a device asked to
       write them refuses with "illegal data value". */
    lh_test_check_eq(test, LH_MB_WRITE_MAX, (lh_u16_t)123);
    lh_byte_t pdu[LH_MB_ADU_MAX];
    /* 123 registers is a write. */
    lh_test_check_eq(test, lh_mb_build_pdu_write(pdu, (lh_u16_t)sizeof(pdu), 0, values, 123),
                     (lh_u16_t)(6 + 123 * 2));
    /* 124 is past what one write may carry. */
    lh_test_check_eq(test, lh_mb_build_pdu_write(pdu, (lh_u16_t)sizeof(pdu), 0, values, 124),
                     (lh_u16_t)0);
    /* And the read limit is not the write limit. */
    lh_test_check_eq(test,
                     lh_mb_build_pdu_write(pdu, (lh_u16_t)sizeof(pdu), 0, values, LH_MB_READ_MAX),
                     (lh_u16_t)0);
}

/* -- Write one register (0x06) ---------------------------------------------
   Written out byte by byte from the specification, not round-tripped through our
   own builder: 0x1234 to register 10 is `06 00 0A 12 34`, and the device answers
   with the same five bytes. */

lh_void
lh_mb_a_single_write_is_the_code_the_address_and_the_value(lh_test_t *test)
{
    const lh_byte_t expected[] = {0x06, 0x00, 0x0A, 0x12, 0x34};
    lh_byte_t pdu[LH_MB_ADU_MAX];

    lh_test_require_eq(test, lh_mb_build_pdu_write_one(pdu, (lh_u16_t)sizeof(pdu), 10, 0x1234),
                       (lh_u16_t)5);
    lh_test_check_eq(test, memcmp(pdu, expected, sizeof(expected)), 0);
    /* Five bytes do not fit in four. */
    lh_test_check_eq(test, lh_mb_build_pdu_write_one(pdu, 4, 10, 0x1234), (lh_u16_t)0);
}

lh_void
lh_mb_the_echo_of_a_single_write_answers_it_with_the_value(lh_test_t *test)
{
    const lh_byte_t echo[] = {0x06, 0x00, 0x0A, 0x12, 0x34};
    const lh_byte_t other_value[] = {0x06, 0x00, 0x0A, 0x12, 0x35};
    const lh_byte_t refused[] = {0x86, 0x02};
    lh_u8_t exception = 0;

    lh_test_check_eq(test, lh_mb_parse_pdu_write_one(echo, 5, 10, 0x1234, lh_null),
                     lh_mb_status_ok);
    /* An echo of another value is not this write having happened. */
    lh_test_check_eq(test, lh_mb_parse_pdu_write_one(other_value, 5, 10, 0x1234, lh_null),
                     lh_mb_status_garbage);
    /* Nor is an echo of another address. */
    lh_test_check_eq(test, lh_mb_parse_pdu_write_one(echo, 5, 11, 0x1234, lh_null),
                     lh_mb_status_garbage);
    lh_test_check_eq(test, lh_mb_parse_pdu_write_one(refused, 2, 10, 0x1234, lh_addr_of(exception)),
                     lh_mb_status_exception);
    /* Illegal data address. */
    lh_test_check_eq(test, exception, 0x02);
    lh_test_check_eq(test, lh_mb_parse_pdu_write_one(echo, 4, 10, 0x1234, lh_null),
                     lh_mb_status_short);
    lh_test_check_eq(test, lh_mb_parse_pdu_write_one(echo, 5, 10, 0x1234, lh_null),
                     lh_mb_status_ok);
    {
        const lh_byte_t many_echo[] = {0x10, 0x00, 0x0A, 0x00, 0x01};

        /* The echo of a 0x10 is not the answer to a 0x06. */
        lh_test_check_eq(test, lh_mb_parse_pdu_write_one(many_echo, 5, 10, 1, lh_null),
                         lh_mb_status_wrong_code);
    }
}

/* -- Answers ---------------------------------------------------------------
   The frame a device sends back for the read above: unit 1, code 3, two words. */

lh_void
mb_answer(lh_byte_t *adu, lh_u8_t unit, lh_u8_t fc, const lh_u16_t *values, lh_u16_t count,
          lh_u16_t *length)
{
    adu[0] = unit;
    adu[1] = fc;
    adu[2] = (lh_byte_t)(count * 2);
    for (lh_u16_t i = 0; i < count; ++i)
    {
        adu[3 + i * 2] = (lh_byte_t)(values[i] >> 8);
        adu[4 + i * 2] = (lh_byte_t)(values[i] & 0xFF);
    }
    {
        const lh_u16_t crc = lh_mb_crc16(adu, (lh_u16_t)(3 + count * 2));
        const lh_u16_t at = (lh_u16_t)(3 + count * 2);

        adu[at] = (lh_byte_t)(crc & 0xFF);
        adu[at + 1] = (lh_byte_t)(crc >> 8);
        lh_ptr_deref(length) = (lh_u16_t)(at + 2);
    }
}

lh_void
lh_mb_an_answer_comes_back_as_the_words_it_carried(lh_test_t *test)
{
    lh_u16_t values[4] = {0, 0, 0, 0};
    const lh_u16_t sent[2] = {0x1234, 0xABCD};
    lh_u16_t length = 0;
    lh_u16_t got = 0;

    lh_byte_t adu[LH_MB_ADU_MAX];
    mb_answer(adu, 1, LH_MB_FC_READ_HOLDING, sent, 2, lh_addr_of(length));

    lh_test_check_eq(test,
                     lh_mb_parse_read(adu, length, 1, LH_MB_FC_READ_HOLDING, 2, values, 4,
                                      lh_addr_of(got), lh_null),
                     lh_mb_status_ok);
    lh_test_at(test, got);
    lh_test_check_eq(test, got, (lh_u16_t)2);
    lh_test_check_eq(test, values[0], 0x1234);
    lh_test_check_eq(test, values[1], 0xABCD);
}

lh_void
lh_mb_a_frame_that_has_not_all_arrived_asks_for_the_rest(lh_test_t *test)
{
    const lh_u16_t sent[2] = {1, 2};
    lh_u16_t length = 0;

    lh_byte_t adu[LH_MB_ADU_MAX];
    mb_answer(adu, 1, LH_MB_FC_READ_HOLDING, sent, 2, lh_addr_of(length));

    /* Every prefix of a frame is a frame that has not finished arriving, and the
       last one in particular: the byte count inside a frame whose CRC has not
       been read yet cannot be trusted to be a length. */
    lh_u16_t values[4];
    for (lh_u16_t i = 0; i < length; ++i)
    {
        const lh_mb_status_t status =
            lh_mb_parse_read(adu, i, 1, LH_MB_FC_READ_HOLDING, 2, values, 4, lh_null, lh_null);
        lh_test_at(test, i);
        lh_test_check_ne(test, status, lh_mb_status_ok);
    }
}

lh_void
lh_mb_a_frame_for_another_unit_is_not_ours_and_not_a_fault(lh_test_t *test)
{
    const lh_u16_t sent[2] = {1, 2};
    lh_u16_t length = 0;

    lh_byte_t adu[LH_MB_ADU_MAX];
    mb_answer(adu, 7, LH_MB_FC_READ_HOLDING, sent, 2, lh_addr_of(length));

    lh_u16_t values[4];
    /* A bus carries every unit's traffic; that is the bus working. */
    lh_test_check_eq(
        test,
        lh_mb_parse_read(adu, length, 1, LH_MB_FC_READ_HOLDING, 2, values, 4, lh_null, lh_null),
        lh_mb_status_wrong_unit);
}

lh_void
lh_mb_a_device_that_refuses_says_which_way_and_by_how_much(lh_test_t *test)
{
    lh_u8_t exception = 0;
    const lh_byte_t body[] = {0x01, 0x83, 0x02};
    const lh_u16_t crc = lh_mb_crc16(body, 3);

    lh_byte_t adu[LH_MB_ADU_MAX];
    adu[0] = body[0];
    adu[1] = body[1];
    adu[2] = body[2];
    adu[3] = (lh_byte_t)(crc & 0xFF);
    adu[4] = (lh_byte_t)(crc >> 8);

    lh_test_check_eq(test,
                     lh_mb_parse_read(adu, 5, 1, LH_MB_FC_READ_HOLDING, 1, lh_null, 0, lh_null,
                                      lh_addr_of(exception)),
                     lh_mb_status_exception);
    /* Illegal data address: the register is not there. */
    lh_test_check_eq(test, exception, 2);
}

lh_void
lh_mb_a_tcp_exception_is_two_bytes_and_that_is_a_whole_answer(lh_test_t *test)
{
    /* The PDU out of a Modbus TCP refusal, taken off a controller: asked for 126
       holding registers at 30259, which the protocol does not allow, and what came
       back inside the MBAP header was `83 03`. Two bytes.

       The test above is the same refusal over RTU, where the unit byte and the CRC
       make it five. **Only the five-byte shape was ever tested**, because only RTU
       was tested with one, and the four-byte "function code, byte count, one word"
       check that ::lh_mb_parse_pdu did before looking for an exception is right for
       an answer and wrong for a refusal: it called this device a sentence with the
       last word missing.

       Which is the whole ninth failure in one line: the client could not tell a
       device that said no from a device that had not finished talking, and on a
       panel those two are the difference between an address to stop asking and a
       device to open a ticket about. */
    lh_u16_t values[4] = {0, 0, 0, 0};
    lh_u8_t exception = 0;
    lh_u16_t got = 99;
    const lh_byte_t pdu[] = {0x83, 0x03};

    /* 0x03 is illegal data value: the question was well formed and the answer is no. */
    lh_test_check_eq(test,
                     lh_mb_parse_pdu(pdu, (lh_u16_t)sizeof(pdu), LH_MB_FC_READ_HOLDING, 125, values,
                                     (lh_u16_t)(sizeof(values) / sizeof(values[0])),
                                     lh_addr_of(got), lh_addr_of(exception)),
                     lh_mb_status_exception);
    lh_test_check_eq(test, exception, 3);
    /* And it carried no registers, which is the whole of what a refusal says. */
    lh_test_check_eq(test, got, 0);

    /* One byte is not an answer at all: not even a reason fits. */
    /* Under two bytes there is no reason to read, so 'not yet' is the honest answer. */
    lh_test_check_eq(test,
                     lh_mb_parse_pdu(pdu, 1, LH_MB_FC_READ_HOLDING, 125, values, 4, lh_addr_of(got),
                                     lh_addr_of(exception)),
                     lh_mb_status_short);
}

lh_void
lh_mb_an_exception_to_another_function_is_not_our_answer(lh_test_t *test)
{
    /* We asked 0x04 and something answered 0x83 — which is 0x03 with the high bit
       set, i.e. somebody else's refusal. Reading its reason as ours would report
       another unit's complaint about its own registers as this device's. */

    lh_u8_t exception = 0;
    lh_u16_t values[4] = {0, 0, 0, 0};
    const lh_byte_t pdu[] = {0x83, 0x02, 0x00, 0x00};

    lh_test_check_eq(test,
                     lh_mb_parse_pdu(pdu, (lh_u16_t)sizeof(pdu), LH_MB_FC_READ_INPUT, 1, values,
                                     (lh_u16_t)(sizeof(values) / sizeof(values[0])), lh_null,
                                     lh_addr_of(exception)),
                     lh_mb_status_wrong_code);
    /* And its reason is not ours to report. */
    lh_test_check_eq(test, exception, 0);

    /* The same two bytes, but asking the function it actually refuses: now it is
       ours, and the order of the two checks is what tells the two apart. */
    /* 0x83 | 0x03 is the high bit on the function we sent, and it arrived complete. */
    lh_test_check_eq(test,
                     lh_mb_parse_pdu(pdu, 2, LH_MB_FC_READ_HOLDING, 1, values, 4, lh_null,
                                     lh_addr_of(exception)),
                     lh_mb_status_exception);
    lh_test_check_eq(test, exception, 2);
}

lh_void
lh_mb_a_frame_with_a_broken_crc_is_not_read_as_its_bytes_say(lh_test_t *test)
{
    lh_u16_t values[4] = {0, 0, 0, 0};
    const lh_u16_t sent[2] = {0x1234, 0xABCD};
    lh_u16_t length = 0;

    lh_byte_t adu[LH_MB_ADU_MAX];
    mb_answer(adu, 1, LH_MB_FC_READ_HOLDING, sent, 2, lh_addr_of(length));
    adu[3] ^= 0x01; /* one bit, in the first word */

    lh_test_check_eq(
        test,
        lh_mb_parse_read(adu, length, 1, LH_MB_FC_READ_HOLDING, 2, values, 4, lh_null, lh_null),
        lh_mb_status_crc);
    /* The words were taken out of a frame nobody should believe. */
    lh_test_check_eq(test, values[0], (lh_u16_t)0);
}

/* -- The plan --------------------------------------------------------------
   This is the number the speed claim is made of, so every test here says how many
   requests a list costs — and one of them compares the planner against the
   counter, because a slide and the code that produces it disagreeing is the whole
   failure this pair exists to catch. */

lh_void
lh_mb_a_run_of_neighbours_is_one_request(lh_test_t *test)
{
    const lh_mb_want_t wants[4] = {{0x8010, 1}, {0x8011, 1}, {0x8012, 1}, {0x8013, 1}};
    lh_mb_read_t reads[4];

    /* Four adjacent registers are one question. */
    lh_test_check_eq(test, lh_mb_plan_reads(wants, 4, reads, 4), (lh_u16_t)1);
    lh_test_check_eq(test, reads[0].start, 0x8010);
    lh_test_check_eq(test, reads[0].count, 4);
    lh_test_check_eq(test, reads[0].first, 0);
    lh_test_check_eq(test, reads[0].last, 3);
}

lh_void
lh_mb_a_gap_bigger_than_it_is_worth_crossing_costs_a_second_request(lh_test_t *test)
{
    /* The gap has to be one the **gap** rule rejects and the 125-register rule
       does not: a gap of a thousand is rejected by both, so a test that used one
       proved nothing about the rule it was written for — it passed with the gap
       cap set to anything at all, because the read limit had already split the
       list on its own. 0x40 is 47 registers past the first want and the whole run
       is 49, which one read may still ask for. */
    const lh_mb_want_t wants[2] = {{0x0010, 1}, {0x0040, 1}};
    lh_mb_read_t reads[4];

    /* Crossing 47 registers nobody asked for is not free. */
    lh_test_check_eq(test, lh_mb_plan_reads(wants, 2, reads, 4), (lh_u16_t)2);
}

lh_void
lh_mb_a_gap_of_a_thousand_registers_is_split_by_the_read_limit_too(lh_test_t *test)
{
    /* The other rule, with the same care: this one is not about the gap at all,
       and a test that only used small gaps would pass with the read limit gone. */
    const lh_mb_want_t wants[2] = {{0x0010, 1}, {0x0400, 1}};
    lh_mb_read_t reads[4];

    /* One read may not ask for a thousand registers. */
    lh_test_check_eq(test, lh_mb_plan_reads(wants, 2, reads, 4), (lh_u16_t)2);
}

lh_void
lh_mb_a_gap_inside_the_worth_crossing_is_crossed(lh_test_t *test)
{
    const lh_mb_want_t wants[2] = {{0x0010, 1}, {0x0016, 1}};
    lh_mb_read_t reads[4];

    lh_test_check_eq(test, lh_mb_plan_reads(wants, 2, reads, 4), (lh_u16_t)1);
    lh_test_check_eq(test, reads[0].start, 0x0010);
    /* 0x10..0x16 is seven registers, and the gap is asked for too: the device sends it either way.
     */
    lh_test_check_eq(test, reads[0].count, 7);
}

lh_void
lh_mb_a_run_longer_than_one_read_may_ask_for_is_cut_where_the_protocol_says(lh_test_t *test)
{
    lh_mb_want_t wants[LH_MB_READ_MAX + 4];

    for (lh_u16_t i = 0; i < LH_MB_READ_MAX + 4; ++i)
    {
        wants[i].address = (lh_u16_t)(0x1000 + i);
        wants[i].registers = 1;
    }

    lh_mb_read_t reads[4];
    lh_test_check_eq(test, lh_mb_plan_reads(wants, (lh_u16_t)(LH_MB_READ_MAX + 4), reads, 4),
                     (lh_u16_t)2);
    lh_test_check_eq(test, reads[0].count, LH_MB_READ_MAX);
    lh_test_check_eq(test, reads[1].start, (lh_u16_t)(0x1000 + LH_MB_READ_MAX));
    lh_test_check_eq(test, reads[1].count, (lh_u16_t)4);
}

lh_void
lh_mb_the_counter_agrees_with_the_planner_on_every_shape(lh_test_t *test)
{
    /* The two are the same walk written twice on purpose, so the check is that
       they never part company: a count that says 3 while the plan builds 5 means
       one of them is dropping wants, and nobody finds out until a device is sent
       a question about a register it was never asked. */
    struct shape
    {
        const char *name;
        lh_u16_t count;
        lh_u16_t stride;
        lh_u16_t width;
    };
    const struct shape all[] = {
        {"one", 1, 1, 1},           {"dense", 200, 1, 1},
        {"every eighth", 40, 8, 1}, {"every fortieth", 40, 40, 1},
        {"pairs", 60, 6, 2},        {"past the read limit", 300, 1, 1},
    };
    lh_mb_want_t wants[300];
    lh_mb_read_t reads[300];

    for (const struct shape *each = all; each != all + 6; ++each)
    {
        for (lh_u16_t i = 0; i < each->count; ++i)
        {
            wants[i].address = (lh_u16_t)(0x2000 + i * each->stride);
            wants[i].registers = each->width;
        }
        const lh_u16_t planned = lh_mb_plan_reads(wants, each->count, reads, 300);
        const lh_u16_t counted = lh_mb_count_requests(wants, each->count);

        fprintf(stderr, "        %-20s %u wants -> %u requests\n", each->name, each->count,
                planned);
        lh_test_at(test, each->name);
        lh_test_check_eq(test, planned, counted);

        /* And the plan has to actually cover every want: no gaps, no overlap. */
        lh_u16_t next = 0;
        for (lh_u16_t r = 0; r < planned; ++r)
        {
            lh_test_at(test, each->name);
            lh_test_check_eq(test, reads[r].first, next);
            lh_test_check_eq(test, reads[r].last, (lh_u16_t)(reads[r].last));
            lh_test_check_gt(test, reads[r].last, reads[r].first - 1);
            lh_test_check_le(test, reads[r].count, LH_MB_READ_MAX);
            next = (lh_u16_t)(reads[r].last + 1);
        }
        lh_test_at(test, each->name);
        lh_test_check_eq(test, next, each->count);
    }
}

lh_void
lh_mb_a_scattered_card_costs_far_fewer_requests_than_registers(lh_test_t *test)
{
    /* What the claim is: a card of a few hundred scattered registers is not a few
       hundred questions. The number is printed so the claim and the measurement
       are the same number and not two numbers from two runs. */
    lh_mb_want_t wants[128];

    for (lh_u16_t i = 0; i < 128; ++i)
    {
        wants[i].address = (lh_u16_t)(0x8000 + i * 6);
        wants[i].registers = 2;
    }
    lh_mb_read_t reads[128];
    const lh_u16_t planned = lh_mb_plan_reads(wants, 128, reads, 128);

    fprintf(stderr, "        128 registers, 6 apart: %u requests\n", planned);
    /* A register at a time is what this avoids. */
    lh_test_check_lt(test, planned, (lh_u16_t)40);
    lh_test_check_eq(test, planned, lh_mb_count_requests(wants, 128));
}

lh_void
lh_mb_nothing_to_ask_is_no_requests_rather_than_one_empty_one(lh_test_t *test)
{
    lh_mb_read_t reads[4];

    lh_test_check_eq(test, lh_mb_plan_reads(lh_null, 4, reads, 4), (lh_u16_t)0);
    lh_test_check_eq(test, lh_mb_count_requests(lh_null, 4), (lh_u16_t)0);
}

lh_void
mb_want_initializer_fills_address_then_registers(lh_test_t *test)
{
    const lh_mb_want_t want = lh_mb_want_initializer(100, 4);

    lh_test_check_eq(test, want.address, 100);
    lh_test_check_eq(test, want.registers, 4);
}

lh_void
mb_read_initializer_fills_members_in_order(lh_test_t *test)
{
    const lh_mb_read_t read = lh_mb_read_initializer(100, 8, 0, 1);

    lh_test_check_eq(test, read.start, 100);
    lh_test_check_eq(test, read.count, 8);
    lh_test_check_eq(test, read.first, 0);
    lh_test_check_eq(test, read.last, 1);
}

lh_void
lh_mb_an_rtu_crc_checks_its_own_frame_and_nothing_else(lh_test_t *test)
{
    lh_byte_t adu[16];
    const lh_u16_t length =
        lh_mb_build_read(adu, (lh_u16_t)sizeof(adu), 1, LH_MB_FC_READ_HOLDING, 0, 10);

    lh_test_require_eq(test, length, (lh_u16_t)8);
    lh_test_check(test, lh_mb_rtu_is_crc_valid(adu, length));
    adu[3] ^= 0x01;
    lh_test_check(test, !lh_mb_rtu_is_crc_valid(adu, length));
    /* No room for a unit, a code and a CRC. */
    lh_test_check(test, !lh_mb_rtu_is_crc_valid(adu, 3));
    lh_test_check(test, !lh_mb_rtu_is_crc_valid(lh_null, 8));
}

lh_void
lh_mb_more_words_than_asked_for_is_not_an_answer(lh_test_t *test)
{
    /* Three words to a question for two. */
    const lh_byte_t pdu[] = {0x03, 0x06, 0x00, 0x01, 0x00, 0x02, 0x00, 0x03};
    lh_u16_t values[4] = {0};
    lh_u16_t got = 0;

    lh_test_check_eq(test,
                     lh_mb_parse_pdu(pdu, (lh_u16_t)sizeof(pdu), LH_MB_FC_READ_HOLDING, 2, values,
                                     4, &got, lh_null),
                     lh_mb_status_garbage);
    lh_test_check_eq(test,
                     lh_mb_parse_pdu(pdu, (lh_u16_t)sizeof(pdu), LH_MB_FC_READ_HOLDING, 3, values,
                                     4, &got, lh_null),
                     lh_mb_status_ok);
}

lh_void
lh_mb_a_want_for_the_last_register_is_planned_and_read(lh_test_t *test)
{
    /* The end of register 65535 is 65536, which 16 bits hold as 0: a want for it
       behind another want folded into a request that ended before it. */
    const lh_mb_want_t wants[2] = {{65530, 1}, {65535, 1}};
    lh_mb_read_t reads[4];

    lh_test_check_eq(test, lh_mb_want_get_end(&wants[1]), 65536U);
    lh_test_require_eq(test, lh_mb_plan_reads(wants, 2, reads, 4), 1);
    lh_test_check_eq(test, lh_mb_read_get_start(&reads[0]), 65530);
    /* 65530 up to and including 65535. */
    lh_test_check_eq(test, lh_mb_read_get_count(&reads[0]), 6);
    lh_test_check_eq(test, lh_mb_count_requests(wants, 2), 1);

    /* 65411..65527, a gap of 7 (under LH_MB_GAP_MAX), then 65535: exactly 125 registers
       to the end of the address space, one read. */
    const lh_mb_want_t top[2] = {{65411, 117}, {65535, 1}};
    lh_test_require_eq(test, lh_mb_plan_reads(top, 2, reads, 4), 1);
    lh_test_check_eq(test, lh_mb_read_get_start(&reads[0]), 65411);
    lh_test_check_eq(test, lh_mb_read_get_count(&reads[0]), LH_MB_READ_MAX);
    /* One register more at the front: 126, which no read may ask for. */
    const lh_mb_want_t over[2] = {{65410, 118}, {65535, 1}};
    lh_test_check_eq(test, lh_mb_plan_reads(over, 2, reads, 4), 2);
    lh_test_check_eq(test, lh_mb_count_requests(over, 2), 2);
}

lh_void
lh_mb_the_run_of_a_request_ends_where_the_rule_says(lh_test_t *test)
{
    const lh_mb_want_t wants[3] = {{10, 2}, {14, 0}, {40, 1}};
    lh_u32_t end = 0;

    /* A gap of 2 is crossed, of 25 not. */
    lh_test_check_eq(test, lh_mb_find_run_last(wants, 3, 0, &end), 1);
    /* A want of 0 registers is one register. */
    lh_test_check_eq(test, end, 15U);
    lh_test_check_eq(test, lh_mb_find_run_last(wants, 3, 2, &end), 2);
    lh_test_check_eq(test, end, 41U);
}

lh_void
lh_mb_a_wider_gap_folds_values_ten_registers_apart_into_one_read(lh_test_t *test)
{
    /* Values every ten registers, as status words of slots are laid out: a gap of nine
       registers between each. LH_MB_GAP_MAX (8) does not cross it; 16 does. */
    const lh_mb_want_t wants[4] = {{32831, 1}, {32841, 1}, {32851, 1}, {32861, 1}};
    lh_mb_read_t reads[4];

    lh_test_check_eq(test, lh_mb_plan_reads(wants, 4, reads, 4), 4);
    /* The form without a gap is this one with LH_MB_GAP_MAX. */
    lh_test_check_eq(test, lh_mb_plan_reads_with_gap(wants, 4, LH_MB_GAP_MAX, reads, 4), 4);
    lh_test_require_eq(test, lh_mb_plan_reads_with_gap(wants, 4, 16, reads, 4), 1);
    lh_test_check_eq(test, lh_mb_read_get_start(&reads[0]), 32831);
    lh_test_check_eq(test, lh_mb_read_get_count(&reads[0]), 31);
    lh_test_check_eq(test, lh_mb_count_requests_with_gap(wants, 4, 16), 1);
    /* A gap of exactly nine. */
    lh_test_check_eq(test, lh_mb_count_requests_with_gap(wants, 4, 9), 1);
    lh_test_check_eq(test, lh_mb_count_requests_with_gap(wants, 4, 8), 4);
    /* No gap at all. */
    lh_test_check_eq(test, lh_mb_plan_reads_with_gap(wants, 4, 0, reads, 4), 4);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(lh_mb, crc16_matches_the_vector_of_the_specification),
    lh_test_entry_of(lh_mb, crc16_of_nothing_is_the_seed_and_not_zero),
    lh_test_entry_of(lh_mb, a_read_is_the_request_and_its_crc_low_byte_first),
    lh_test_entry_of(lh_mb, a_read_that_the_protocol_forbids_is_not_built),
    lh_test_entry_of(lh_mb, a_write_carries_the_words_and_stays_inside_the_frame),
    lh_test_entry_of(lh_mb, a_write_of_many_stops_at_123_registers_and_not_at_the_read_limit),
    lh_test_entry_of(lh_mb, a_single_write_is_the_code_the_address_and_the_value),
    lh_test_entry_of(lh_mb, the_echo_of_a_single_write_answers_it_with_the_value),
    lh_test_entry_of(lh_mb, an_answer_comes_back_as_the_words_it_carried),
    lh_test_entry_of(lh_mb, a_frame_that_has_not_all_arrived_asks_for_the_rest),
    lh_test_entry_of(lh_mb, a_frame_for_another_unit_is_not_ours_and_not_a_fault),
    lh_test_entry_of(lh_mb, a_device_that_refuses_says_which_way_and_by_how_much),
    lh_test_entry_of(lh_mb, a_tcp_exception_is_two_bytes_and_that_is_a_whole_answer),
    lh_test_entry_of(lh_mb, an_exception_to_another_function_is_not_our_answer),
    lh_test_entry_of(lh_mb, a_frame_with_a_broken_crc_is_not_read_as_its_bytes_say),
    lh_test_entry_of(lh_mb, a_run_of_neighbours_is_one_request),
    lh_test_entry_of(lh_mb, a_gap_bigger_than_it_is_worth_crossing_costs_a_second_request),
    lh_test_entry_of(lh_mb, a_gap_of_a_thousand_registers_is_split_by_the_read_limit_too),
    lh_test_entry_of(lh_mb, a_gap_inside_the_worth_crossing_is_crossed),
    lh_test_entry_of(lh_mb, a_run_longer_than_one_read_may_ask_for_is_cut_where_the_protocol_says),
    lh_test_entry_of(lh_mb, the_counter_agrees_with_the_planner_on_every_shape),
    lh_test_entry_of(lh_mb, a_scattered_card_costs_far_fewer_requests_than_registers),
    lh_test_entry_of(lh_mb, nothing_to_ask_is_no_requests_rather_than_one_empty_one),
    lh_test_entry_of(mb_want_initializer, fills_address_then_registers),
    lh_test_entry_of(mb_read_initializer, fills_members_in_order),
    lh_test_entry_of(lh_mb, an_rtu_crc_checks_its_own_frame_and_nothing_else),
    lh_test_entry_of(lh_mb, more_words_than_asked_for_is_not_an_answer),
    lh_test_entry_of(lh_mb, a_want_for_the_last_register_is_planned_and_read),
    lh_test_entry_of(lh_mb, the_run_of_a_request_ends_where_the_rule_says),
    lh_test_entry_of(lh_mb, a_wider_gap_folds_values_ten_registers_apart_into_one_read),
};

const lh_test_list_t lh_core_net_modbus_tests = lh_test_list_initializer(entries);
