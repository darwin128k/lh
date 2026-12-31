/**
 * @file modbus.h
 * @brief Modbus RTU: the wire, and how to ask for a lot of it at once.
 *
 * A device configuration tool does not read a handful of registers. A device card is a few
 * hundred of them, several devices answer at once, and there is no real device on
 * the desk to develop against — so the two things worth getting right here are the
 * ones that do not need one:
 *
 * - **the wire** — build a request, parse a response, check the CRC. All of it
 *   arithmetic over bytes, all of it testable with a device that never existed;
 * - **the plan** — a card is address-ordered, and consecutive registers that are
 *   wanted with the same function code can be asked for in **one** request
 *   instead of one each (::lh_mb_plan_reads). This is where the speed comes from
 *   and it is decided by the map, not by the loop: a hundred scattered registers
 *   become tens of requests, and a device is asked less often than a naive
 *   register-at-a-time reader asks it.
 *
 * Nothing here talks to anything. A transport (::lh_mb_transport_t) hands bytes in
 * and gets bytes out, so the same plan runs over TCP, over a COM port, or over a
 * pair of arrays in a test.
 *
 * @see lh_mb_plan_reads, lh_mb_crc16, lh_mb_link
 */

#ifndef LH_NET_MODBUS_H
#define LH_NET_MODBUS_H

#include <lh/core/net/modbus/read.h>

/* -- The wire -------------------------------------------------------------- */

/** @brief Function code: read holding registers. */
#define LH_MB_FC_READ_HOLDING (lh_cast_static(lh_u8_t, 0x03))
/** @brief Function code: read input registers. */
#define LH_MB_FC_READ_INPUT (lh_cast_static(lh_u8_t, 0x04))
/** @brief Function code: write one register. */
#define LH_MB_FC_WRITE_ONE (lh_cast_static(lh_u8_t, 0x06))
/** @brief Function code: write many registers. */
#define LH_MB_FC_WRITE_MANY (lh_cast_static(lh_u8_t, 0x10))

/** @brief Unit 0: every unit on the line is meant, and nobody answers. */
#define LH_MB_UNIT_BROADCAST (lh_cast_static(lh_u8_t, 0x00))

/**
 * @brief Longest ADU, the whole frame in whichever envelope it travels.
 *
 * The widest answer a link can ask for is a read of ::LH_MB_READ_MAX registers, and
 * its two framings do **not** come out the same size:
 *
 * - **RTU** — unit, function code, byte count, 250 data bytes, CRC low byte first:
 *   1 + 1 + 1 + 250 + 2 = **255**;
 * - **Modbus TCP** — transaction id, protocol id, length, unit, then the same PDU
 *   with no CRC at all: 7 + 1 + 1 + 250 = **259**.
 *
 * The larger one is what a buffer has to be. It used to be 256, which is the RTU
 * answer with a round number added and is **too small for TCP**: a full 125-register
 * read over a network is a 259-byte frame, `recv` is asked for at most 256 of it, the
 * last three bytes are never requested and so never arrive, and the request waits out
 * its timeout on a device that had already answered perfectly. Nothing crashes and
 * nothing is logged: the answer is simply never completed, which looks exactly like a
 * device that stopped answering halfway.
 *
 * So 260, with the arithmetic above rather than a remembered number — the figure 256
 * is the number that was remembered, and it was wrong for one of the two framings this
 * library speaks.
 */
#define LH_MB_ADU_MAX (lh_cast_static(lh_u16_t, 260))

/**
 * @brief Most registers one read may ask for.
 *
 * 125 is the protocol's own limit (0x7D), and it is also the widest answer that
 * fits a 256-byte frame once the unit, the code, the byte count and the CRC are
 * taken off it.
 */
#define LH_MB_READ_MAX (lh_cast_static(lh_u16_t, 125))

/**
 * @brief Most registers one "write many registers" (0x10) may carry.
 *
 * 123 (0x7B), and **not** ::LH_MB_READ_MAX. A write carries a byte count, an
 * address and a quantity on top of its words, so the protocol's limit for it is two
 * registers less than for a read, and a device asked to write 124 refuses with
 * "illegal data value". The two used to be one constant, which let a write through
 * that every conforming device turns down.
 */
#define LH_MB_WRITE_MAX (lh_cast_static(lh_u16_t, 123))

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief CRC-16 as Modbus uses it: reflected, polynomial 0xA001.
 *
 * The one piece of arithmetic every frame depends on, and the one a device that
 * answers anyway will notice first.
 */
lh_u16_t
lh_mb_crc16(const lh_byte_ptr bytes, lh_u16_t length);

/**
 * @brief Whether the last two bytes of an RTU frame are the CRC of the bytes before
 *        them, low byte first.
 *
 * @param frame  A whole RTU frame: unit, PDU, CRC.
 * @param length How many bytes @p frame holds.
 *
 * @return ::lh_bool_true when the CRC checks; ::lh_bool_false when it does not,
 *         when @p frame is `lh_null` or when it is too short to hold a unit, a
 *         function code and a CRC (4 bytes).
 */
lh_bool_t
lh_mb_rtu_is_crc_valid(const lh_byte_ptr frame, lh_u16_t length);

/**
 * @brief Build a read request into @p adu.
 *
 * @param adu   Buffer for the whole frame, CRC included.
 * @param cap   How much @p adu really has.
 * @param unit  Slave address, 1..247, or ::LH_MB_UNIT_BROADCAST.
 * @param fc    ::LH_MB_FC_READ_HOLDING or ::LH_MB_FC_READ_INPUT.
 * @param address First register.
 * @param count How many, 1..::LH_MB_READ_MAX.
 *
 * @return Length of the frame in bytes, 0 when it does not fit or the request is
 *         not one Modbus allows. A request that cannot be sent is not an error the
 *         caller has to distinguish from one that can: both mean "do not send
 *         this", and the plan below never builds one.
 */
lh_u16_t
lh_mb_build_read(lh_byte_ptr adu, lh_u16_t cap, lh_u8_t unit, lh_u8_t fc, lh_u16_t address,
                 lh_u16_t count);

/**
 * @brief Build a "write many registers" request into @p adu.
 *
 * @param adu    Buffer for the whole frame, CRC included.
 * @param cap    How much @p adu really has.
 * @param unit   Slave address, 1..247.
 * @param address First register.
 * @param values What to write, first register first.
 * @param count  How many.
 *
 * @return Length of the frame in bytes, 0 when it does not fit.
 */
lh_u16_t
lh_mb_build_write(lh_byte_ptr adu, lh_u16_t cap, lh_u8_t unit, lh_u16_t address,
                  const lh_u16_t *values, lh_u16_t count);

/* The PDU — function code and data, no unit and no CRC — is the part of a frame
   that is the same on every line, and it is what `lh/core/net/modbus/link.h` hands to
   whichever framing it has. The three below are the PDU on its own; the three after
   them are the same work with the envelope still on. */

/**
 * @brief Build a read request **PDU** — function code and data, no unit, no CRC.
 *
 * @param pdu    Where the PDU goes.
 * @param cap    How much @p pdu really has; 6 bytes is enough for a read.
 * @param fc     ::LH_MB_FC_READ_HOLDING or ::LH_MB_FC_READ_INPUT.
 * @param address First register.
 * @param count  How many, 1..::LH_MB_READ_MAX.
 *
 * @return Length of the PDU, 0 when it does not fit or is not one Modbus allows.
 */
lh_u16_t
lh_mb_build_pdu_read(lh_byte_ptr pdu, lh_u16_t cap, lh_u8_t fc, lh_u16_t address, lh_u16_t count);

/**
 * @brief Build a "write many registers" **PDU** — no unit, no CRC.
 *
 * Writes `0x10`, the big-endian address and count, the byte count
 * (`2 * @p count`) and the words, big-endian first register first. @p cap must
 * hold `6 + 2 * @p count` bytes; the buffer is not written when the request
 * cannot be built.
 *
 * @param pdu    Where the PDU goes.
 * @param cap    How much @p pdu really has; at least `6 + 2 * @p count`.
 * @param address First register.
 * @param values  What to write, first register first.
 * @param count  How many, 1..::LH_MB_WRITE_MAX.
 *
 * @return Length of the PDU in bytes, or 0 when @p pdu or @p values is null,
 *         @p count is 0 or above ::LH_MB_WRITE_MAX, or @p cap is too small.
 *         On 0 nothing was written to @p pdu.
 */
lh_u16_t
lh_mb_build_pdu_write(lh_byte_ptr pdu, lh_u16_t cap, lh_u16_t address, const lh_u16_t *values,
                      lh_u16_t count);

/**
 * @brief Build a "write one register" (0x06) **PDU** — no unit, no CRC.
 *
 * Five bytes: the code, the address and the value. The function some devices
 * accept where they refuse 0x10, and the cheaper one for a single word either way.
 *
 * @return Length of the PDU, 0 when it does not fit.
 */
lh_u16_t
lh_mb_build_pdu_write_one(lh_byte_ptr pdu, lh_u16_t cap, lh_u16_t address, lh_u16_t value);

/**
 * @brief Read what a device answered, from the **PDU** of its answer.
 *
 * No unit and no CRC here: those belong to the framing and have been checked by the
 * time a PDU gets this far (::lh_mb_decode). ::lh_mb_parse_read is this plus the
 * envelope, and takes a frame that still has both.
 *
 * @param pdu       Function code and data, as it came off the wire.
 * @param length    How many bytes @p pdu holds.
 * @param fc        The function code that was sent.
 * @param expect    How many registers were asked for.
 * @param values    Where the words go.
 * @param cap       How many words @p values really holds.
 * @param out       How many words arrived; `lh_null` to not care.
 * @param exception The device's exception code, when it refused.
 *
 * @return What came back. @see lh_mb_status_t
 */
lh_mb_status_t
lh_mb_parse_pdu(const lh_byte_ptr pdu, lh_u16_t length, lh_u8_t fc, lh_u16_t expect,
                lh_u16_t *values, lh_u16_t cap, lh_u16_t *out, lh_u8_t *exception);

/**
 * @brief Read what a device answered into @p values.
 *
 * @param adu      The frame as it came off the wire.
 * @param length   How many bytes @p adu holds.
 * @param unit     The unit that was asked.
 * @param fc       The function code that was sent.
 * @param expect   How many registers were asked for.
 * @param values   Where the words go.
 * @param cap      How many words @p values really holds.
 * @param out      How many words arrived; `lh_null` to not care.
 * @param exception The device's exception code, when it refused.
 *
 * @return What came back.
 *
 * @note A frame for another unit is not an error and not garbage: a line carries
 *       every unit's traffic, and a device that is not ours answering means
 *       somebody else is on the bus. Treating it as a failure is what makes a bus
 *       with eight devices look like eight broken ones.
 */
lh_mb_status_t
lh_mb_parse_read(const lh_byte_ptr adu, lh_u16_t length, lh_u8_t unit, lh_u8_t fc, lh_u16_t expect,
                 lh_u16_t *values, lh_u16_t cap, lh_u16_t *out, lh_u8_t *exception);

/**
 * @brief Read what a device answered to "write many registers", from the **PDU**.
 *
 * The answer to a write is its own header echoed: the function code, the address and
 * the count, five bytes. It is checked against what was sent, because an echo of a
 * different address is not this write being done -- or a refusal, two bytes, exactly
 * as for a read.
 *
 * @param pdu       Function code and data, as it came off the wire.
 * @param length    How many bytes @p pdu holds.
 * @param address   The address that was written.
 * @param count     How many registers were written.
 * @param exception The device's exception code, when it refused; `lh_null` to not care.
 *
 * @return ::lh_mb_status_ok when the echo is this write's. @see lh_mb_status_t
 */
lh_mb_status_t
lh_mb_parse_pdu_write(const lh_byte_ptr pdu, lh_u16_t length, lh_u16_t address, lh_u16_t count,
                      lh_u8_t *exception);

/**
 * @brief Read what a device answered to "write one register" (0x06), from the **PDU**.
 *
 * The answer is the request echoed, all five bytes of it, so it is checked against
 * the address **and the value**: an echo of another value is a write that did not
 * happen as asked. A refusal is two bytes, `0x86` and the exception code.
 *
 * @param pdu       Function code and data, as it came off the wire.
 * @param length    How many bytes @p pdu holds.
 * @param address   The address that was written.
 * @param value     The value that was written.
 * @param exception The device's exception code, when it refused; `lh_null` to not care.
 *
 * @return ::lh_mb_status_ok when the echo is this write's. @see lh_mb_status_t
 */
lh_mb_status_t
lh_mb_parse_pdu_write_one(const lh_byte_ptr pdu, lh_u16_t length, lh_u16_t address, lh_u16_t value,
                          lh_u8_t *exception);

/* -- The server's side of the wire ------------------------------------------
   What a device does with a request: tell how long it is, and build the answer or
   the refusal. `lh/core/net/modbus/server.h` is the device built on these. */

LH_COMPILER_EXTERN_C_END

/** @brief Exception code: the function code is not one the device supports. */
#define LH_MB_EXCEPTION_ILLEGAL_FUNCTION (lh_cast_static(lh_u8_t, 0x01))
/** @brief Exception code: an address in the request is not on the device. */
#define LH_MB_EXCEPTION_ILLEGAL_ADDRESS (lh_cast_static(lh_u8_t, 0x02))
/** @brief Exception code: a value in the request is not one the protocol allows. */
#define LH_MB_EXCEPTION_ILLEGAL_VALUE (lh_cast_static(lh_u8_t, 0x03))
/** @brief Exception code: the device failed doing what was asked. */
#define LH_MB_EXCEPTION_DEVICE_FAILURE (lh_cast_static(lh_u8_t, 0x04))
/** @brief Exception code: the device is busy; ask again later. */
#define LH_MB_EXCEPTION_DEVICE_BUSY (lh_cast_static(lh_u8_t, 0x06))
/** @brief Exception code a gateway answers with: it has no path to the unit asked. */
#define LH_MB_EXCEPTION_GATEWAY_PATH (lh_cast_static(lh_u8_t, 0x0A))
/** @brief Exception code a gateway answers with: the unit behind it did not answer. */
#define LH_MB_EXCEPTION_GATEWAY_TARGET (lh_cast_static(lh_u8_t, 0x0B))

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Whether @p fc is a function code LH speaks: ::LH_MB_FC_READ_HOLDING,
 *        ::LH_MB_FC_READ_INPUT, ::LH_MB_FC_WRITE_ONE or ::LH_MB_FC_WRITE_MANY.
 *
 * Every one of them has a request whose length can be told from its first bytes;
 * a code outside the set can only be framed by the silence after it.
 */
lh_bool_t
lh_mb_is_fc_supported(lh_u8_t fc);

/**
 * @brief How long the RTU **request** that starts @p frame is, CRC included.
 *
 * The request and the answer to it are different lengths, so this is not
 * ::lh_mb_rtu_frame_length, which sizes answers: a read request is always 8 bytes,
 * "write one register" 8, and "write many registers" 9 plus the byte count it
 * carries in its seventh byte.
 *
 * @param frame What has arrived, unit first.
 * @param have  How many bytes of it.
 *
 * @return The length, or 0 while it cannot be told yet (fewer than 2 bytes, or a
 *         "write many" with fewer than 7), when @p frame is `lh_null`, and for a
 *         function code ::lh_mb_is_fc_supported does not know.
 */
lh_u16_t
lh_mb_rtu_request_length(const lh_byte_ptr frame, lh_u16_t have);

/**
 * @brief Build a refusal **PDU**: @p fc with its high bit set, and @p code.
 *
 * @param pdu  Where the PDU goes.
 * @param cap  How much @p pdu really has; 2 bytes is enough.
 * @param fc   The function code that was asked.
 * @param code The exception code (::LH_MB_EXCEPTION_ILLEGAL_ADDRESS, ...).
 *
 * @return 2, or 0 when @p pdu is `lh_null` or @p cap is under 2.
 */
lh_u16_t
lh_mb_build_pdu_exception(lh_byte_ptr pdu, lh_u16_t cap, lh_u8_t fc, lh_u8_t code);

/**
 * @brief Build the **PDU** of the answer to a read: @p fc, the byte count, and the
 *        @p count words of @p values, high byte first.
 *
 * @param pdu    Where the PDU goes.
 * @param cap    How much @p pdu really has: 2 + 2 · @p count bytes.
 * @param fc     ::LH_MB_FC_READ_HOLDING or ::LH_MB_FC_READ_INPUT.
 * @param values The words, first register first.
 * @param count  How many, 1..::LH_MB_READ_MAX.
 *
 * @return The length of the PDU, or 0 when it does not fit, @p count is out of
 *         range or a pointer is `lh_null`.
 */
lh_u16_t
lh_mb_build_pdu_read_answer(lh_byte_ptr pdu, lh_u16_t cap, lh_u8_t fc, const lh_u16_t *values,
                            lh_u16_t count);

/* -- The plan -------------------------------------------------------------- */

LH_COMPILER_EXTERN_C_END

/**
 * @brief How many registers of a gap to cross for the sake of a wanted one.
 *
 * A device sends every register between two ends whether or not anybody asked for
 * it, so a run of two registers is one request either way and crossing a gap of
 * eight is free. Crossing two hundred to save one request is not: the words are
 * received, copied, checked and thrown away, and that is the whole cost this
 * program is trying to avoid.
 *
 * `8` is the default for a serial line, where every register read costs its two
 * bytes on the wire. Over Modbus TCP a request costs a round trip and the bytes
 * almost nothing, so wider gaps pay: the `_with_gap` forms below take the gap as an
 * argument. Measured on a real register map with values every second scattered ten
 * registers apart: a gap of 8 needs 24 requests for them, a gap of 16 needs 8.
 */
#define LH_MB_GAP_MAX (lh_cast_static(lh_u16_t, 8))

LH_COMPILER_EXTERN_C_BEGIN

/** How far a run that starts at `start` and currently ends at `end` (one past its last
   register, up to 65536) reaches once `next` is folded in, or 0 when it must not be —
   the two reasons being a gap not worth crossing and a run longer than one read may
   ask for. 32 bits: see ::lh_mb_want_get_end. */
lh_u32_t
lh_mb_reach(lh_u16_t start, lh_u32_t end, const lh_mb_want_t *next);

/** ::lh_mb_reach with a gap of at most @p gap unwanted registers instead of
   ::LH_MB_GAP_MAX. */
lh_u32_t
lh_mb_reach_with_gap(lh_u16_t start, lh_u32_t end, const lh_mb_want_t *next, lh_u16_t gap);

/**
 * @brief The last want of the request that starts at want @p first: every want after
 *        it that ::lh_mb_reach lets the request carry.
 *
 * The one rule both ::lh_mb_plan_reads and ::lh_mb_count_requests follow, so the
 * two cannot disagree.
 *
 * @param wants The registers, address-ordered and non-overlapping.
 * @param count How many there are.
 * @param first The want the request starts at, below @p count.
 * @param end   Where one past the request's last register goes (up to 65536).
 *
 * @return The index of the request's last want, @p first or above.
 */
lh_u16_t
lh_mb_find_run_last(const lh_mb_want_t *wants, lh_u16_t count, lh_u16_t first, lh_u32_t *end);

/** ::lh_mb_find_run_last crossing gaps of at most @p gap unwanted registers. */
lh_u16_t
lh_mb_find_run_last_with_gap(const lh_mb_want_t *wants, lh_u16_t count, lh_u16_t first,
                             lh_u16_t gap, lh_u32_t *end);

/**
 * @brief Turn a sorted list of wants into the fewest requests that cover them.
 *
 * A run of wants merges into one request when the run does not cross more than
 * ::LH_MB_GAP_MAX unwanted registers and does not go over ::LH_MB_READ_MAX. Both
 * ends are the protocol's and the wire's, and a plan that broke either of them
 * would be a plan that sends a request the device refuses.
 *
 * @param wants The registers, address-ordered and non-overlapping.
 * @param count How many there are.
 * @param reads Where the requests go.
 * @param cap   How many @p reads really holds.
 *
 * @return How many requests were produced, 0 when there is nothing to ask or no
 *         room to ask it in.
 *
 * @note Overlapping wants are the caller's problem to avoid: a merged request that
 *       covers two wants for the same register would store the second answer over
 *       the first, and the value that survives is the one that was asked for
 *       twice.
 */
lh_u16_t
lh_mb_plan_reads(const lh_mb_want_t *wants, lh_u16_t count, lh_mb_read_t *reads, lh_u16_t cap);

/**
 * @brief ::lh_mb_plan_reads crossing gaps of at most @p gap unwanted registers.
 *
 * A wider gap trades bytes for requests: worth it where a request costs more than
 * the registers it carries (Modbus TCP, a line with a long turnaround).
 *
 * @param wants The registers, address-ordered and non-overlapping.
 * @param count How many there are.
 * @param gap   The most unwanted registers one request may carry between two wants.
 * @param reads Where the requests go.
 * @param cap   How many @p reads really holds.
 *
 * @return How many requests were produced, as ::lh_mb_plan_reads.
 */
lh_u16_t
lh_mb_plan_reads_with_gap(const lh_mb_want_t *wants, lh_u16_t count, lh_u16_t gap,
                          lh_mb_read_t *reads, lh_u16_t cap);

/**
 * @brief How many requests a list of wants would need, without building them.
 *
 * The number to put in front of a customer, and the one to check against
 * ::lh_mb_plan_reads — a plan that returns more reads than this says are two paths
 * that disagree, and a plan that returns fewer is dropping something.
 */
lh_u16_t
lh_mb_count_requests(const lh_mb_want_t *wants, lh_u16_t count);

/** ::lh_mb_count_requests crossing gaps of at most @p gap unwanted registers. */
lh_u16_t
lh_mb_count_requests_with_gap(const lh_mb_want_t *wants, lh_u16_t count, lh_u16_t gap);

LH_COMPILER_EXTERN_C_END

#endif /* LH_NET_MODBUS_H */
