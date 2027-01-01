/**
 * @file gzip.c
 * @brief Gzip member checks and independent compression vectors.
 */

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include <lh/core/compress/gzip.h>
#include <lh/core/compress/gzip/header/decoder.h>
#include <lh/core/compress/gzip/reader.h>
#include <lh/core/hash/crc.h>
#include <lh/core/size/limits.h>
#include <lh/test/buffer.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

static const lh_byte_t gzip_sample[] = {31,  139, 8,   0,   0,   0,   0,   0,   2,   255, 243,
                                        72,  205, 201, 201, 87,  72,  175, 202, 44,  80,  100,
                                        240, 24,  101, 143, 178, 71,  217, 163, 236, 65,  204,
                                        6,   0,   141, 195, 147, 162, 176, 4,   0,   0};

lh_void
compress_gzip_decodes_concatenated_members_and_checks_trailer(lh_test_t *test)
{
    lh_test_buffer_t input;

    lh_test_buffer_init_from(&input, gzip_sample, sizeof(gzip_sample));
    lh_test_buffer_append(&input, gzip_sample, sizeof(gzip_sample));
    lh_test_buffer_t expected = {0};
    for (int i = 0; i < 200; ++i)
    {
        lh_test_buffer_append(&expected, "Hello gzip!\0", 12);
    }
    lh_test_buffer_t output;

    lh_test_buffer_init(&output, expected.size, 0u);
    lh_usize_t written = 0;
    lh_test_require(test, lh_compress_gzip_try_decode(input.data, input.size, output.data,
                                                      output.size, &written));
    lh_test_check_eq(test, written, expected.size);
    lh_test_check_eq(test, output.size, expected.size);
    lh_test_check_bytes_eq(test, output.data, expected.data, expected.size);
    input.data[input.size - 1u] ^= 1U;
    written = 42;
    lh_test_check(test, !lh_compress_gzip_try_decode(input.data, input.size, output.data,
                                                     output.size, &written));
    lh_test_check_eq(test, written, 42U);
    lh_test_check_death(
        test, lh_compress_gzip_decode(input.data, input.size, output.data, output.size, &written));
    lh_test_check(test, !lh_compress_gzip_try_decode(input.data, input.size - 1, output.data,
                                                     output.size, &written));
    lh_test_buffer_deinit(&input);
    lh_test_buffer_deinit(&expected);
    lh_test_buffer_deinit(&output);
}

lh_void
compress_gzip_validates_optional_header_fields_and_header_crc(lh_test_t *test)
{
    lh_test_buffer_t wire;

    static const lh_byte_t wire_bytes[] = {31, 139, 8,   30,  0,   0,   0,   0,   2,   255, 3,   0,
                                           97, 98,  99,  102, 105, 108, 101, 110, 97,  109, 101, 0,
                                           99, 111, 109, 109, 101, 110, 116, 0,   121, 41,  203, 47,
                                           40, 201, 204, 207, 75,  204, 81,  200, 72,  77,  76,  73,
                                           45, 2,   0,   135, 48,  239, 52,  15,  0,   0,   0};

    lh_test_buffer_init_from(&wire, wire_bytes, sizeof(wire_bytes));
    lh_usize_t written = 0;
    lh_byte_t out[64];
    lh_test_require(test,
                    lh_compress_gzip_try_decode(wire.data, wire.size, out, sizeof(out), &written));
    lh_test_check_chars_eq(test, (char *)out, written, "optional header");
    wire.data[13] ^= 1U;
    lh_test_check(test,
                  !lh_compress_gzip_try_decode(wire.data, wire.size, out, sizeof(out), &written));
    wire.data[3] |= 128U;
    lh_test_check(test,
                  !lh_compress_gzip_try_decode(wire.data, wire.size, out, sizeof(out), &written));
    lh_test_buffer_deinit(&wire);
}

lh_void
compress_gzip_header_validates_and_preserves_result_on_failure(lh_test_t *test)
{
    lh_usize_t size = 77U;
    lh_compress_gzip_header(gzip_sample, sizeof(gzip_sample), &size);
    lh_test_check_eq(test, size, 10U);
    size = 77U;
    lh_test_check(test, !lh_compress_gzip_try_header(gzip_sample, 9U, &size));
    lh_test_check_eq(test, size, 77U);
    lh_test_check_death(test, lh_compress_gzip_header(gzip_sample, 9U, &size));
}

lh_void
compress_gzip_trailer_verifies_content_and_length(lh_test_t *test)
{
    lh_test_buffer_t decoded = {0};
    for (int i = 0; i < 100; ++i)
    {
        lh_test_buffer_append(&decoded, "Hello gzip!\0", 12);
    }
    const lh_byte_t *trailer = gzip_sample + sizeof(gzip_sample) - 8U;
    lh_compress_gzip_trailer(trailer, 8U, (const lh_byte_t *)decoded.data, decoded.size);
    lh_test_check(test, !lh_compress_gzip_try_trailer(trailer, 7U, (const lh_byte_t *)decoded.data,
                                                      decoded.size));
    lh_test_check(test, !lh_compress_gzip_try_trailer(trailer, 8U, (const lh_byte_t *)decoded.data,
                                                      decoded.size - 1U));
    lh_test_check_death(
        test, lh_compress_gzip_trailer(trailer, 7U, (const lh_byte_t *)decoded.data, decoded.size));
    lh_test_buffer_deinit(&decoded);
}

lh_void
compress_gzip_header_decoder_resumes_one_byte_at_a_time_and_stops_at_payload(lh_test_t *test)
{
    const lh_byte_t input[] = {31, 139, 8,   30,  0,   0,   0,   0,   2,   255, 3,   0,
                               97, 98,  99,  102, 105, 108, 101, 110, 97,  109, 101, 0,
                               99, 111, 109, 109, 101, 110, 116, 0,   121, 41,  75,  73,
                               44, 73,  4,   0,   99,  243, 243, 173, 4,   0,   0,   0};
    lh_compress_gzip_header_decoder_t decoder;
    lh_compress_gzip_header_decoder_init(&decoder, sizeof(input));
    lh_usize_t total = 0U;
    while (lh_compress_gzip_header_decoder_get_phase(&decoder) !=
           lh_compress_gzip_header_decoder_phase_done)
    {
        lh_usize_t consumed = 99U;
        lh_test_require_lt(test, total, sizeof(input));
        const lh_compress_gzip_header_decoder_phase_t phase =
            lh_compress_gzip_header_decoder_feed(&decoder, input + total, 1U, &consumed);
        lh_test_require_ne(test, phase, lh_compress_gzip_header_decoder_phase_error);
        lh_test_require_eq(test, consumed, 1U);
        total += consumed;
    }
    lh_test_check_eq(test, total, 34U);
    lh_test_check_eq(test, lh_compress_gzip_header_decoder_get_size(&decoder), total);
    lh_usize_t consumed = 99U;
    lh_test_check_eq(test,
                     lh_compress_gzip_header_decoder_feed(&decoder, input + total,
                                                          sizeof(input) - total, &consumed),
                     lh_compress_gzip_header_decoder_phase_done);
    lh_test_check_eq(test, consumed, 0U);
}

lh_void
compress_gzip_header_decoder_enforces_header_limit_and_sticky_errors(lh_test_t *test)
{
    lh_compress_gzip_header_decoder_t decoder;
    lh_compress_gzip_header_decoder_init(&decoder, 9U);
    lh_usize_t consumed = 99U;
    lh_test_check_eq(test,
                     lh_compress_gzip_header_decoder_try_feed(&decoder, gzip_sample,
                                                              sizeof(gzip_sample), &consumed),
                     lh_compress_gzip_header_decoder_phase_error);
    lh_test_check_eq(test, consumed, 9U);
    lh_test_check_eq(test, lh_compress_gzip_header_decoder_get_size(&decoder), 9U);
    lh_test_check_eq(test,
                     lh_compress_gzip_header_decoder_try_feed(&decoder, gzip_sample,
                                                              sizeof(gzip_sample), &consumed),
                     lh_compress_gzip_header_decoder_phase_error);
    lh_test_check_eq(test, consumed, 0U);
    lh_compress_gzip_header_decoder_init(&decoder, 10U);
    lh_test_check_eq(
        test,
        lh_compress_gzip_header_decoder_feed(&decoder, gzip_sample, sizeof(gzip_sample), &consumed),
        lh_compress_gzip_header_decoder_phase_done);
    lh_test_check_eq(test, consumed, 10U);
}

lh_void
compress_gzip_header_decoder_rejects_bad_magic_and_bad_header_crc(lh_test_t *test)
{
    lh_byte_t bad_magic[] = {0, 139, 8, 0};
    lh_compress_gzip_header_decoder_t decoder;
    lh_compress_gzip_header_decoder_init(&decoder, 100U);
    lh_usize_t consumed = 0U;
    lh_test_check_eq(
        test,
        lh_compress_gzip_header_decoder_try_feed(&decoder, bad_magic, sizeof(bad_magic), &consumed),
        lh_compress_gzip_header_decoder_phase_error);
    lh_test_check_eq(test, consumed, 1U);
    lh_compress_gzip_header_decoder_init(&decoder, 100U);
    lh_test_check_death(test, lh_compress_gzip_header_decoder_feed(&decoder, bad_magic,
                                                                   sizeof(bad_magic), &consumed));
    lh_byte_t bad_crc[] = {31, 139, 8,   30,  0,   0,   0,   0,   2,   255, 3,   0,
                           97, 98,  99,  102, 105, 108, 101, 110, 97,  109, 101, 0,
                           99, 111, 109, 109, 101, 110, 116, 0,   121, 40};
    lh_compress_gzip_header_decoder_init(&decoder, sizeof(bad_crc));
    lh_test_check_eq(
        test,
        lh_compress_gzip_header_decoder_try_feed(&decoder, bad_crc, sizeof(bad_crc), &consumed),
        lh_compress_gzip_header_decoder_phase_error);
    lh_test_check_eq(test, consumed, sizeof(bad_crc));
}

lh_void
compress_gzip_trailer_values_validates_incrementally_computed_crc(lh_test_t *test)
{
    lh_test_buffer_t decoded = {0};
    for (int i = 0; i < 100; ++i)
    {
        lh_test_buffer_append(&decoded, "Hello gzip!\0", 12);
    }
    const lh_u32_t first = lh_hash_crc32_update(0U, decoded.data, 37U);
    const lh_u32_t crc = lh_hash_crc32_update(first, decoded.data + 37U, decoded.size - 37U);
    const lh_byte_t *trailer = gzip_sample + sizeof(gzip_sample) - 8U;
    lh_compress_gzip_trailer_values(trailer, 8U, crc, decoded.size);
    lh_test_check(test, !lh_compress_gzip_try_trailer_values(trailer, 8U, crc ^ 1U, decoded.size));
    lh_test_check(test, !lh_compress_gzip_try_trailer_values(trailer, 7U, crc, decoded.size));
    lh_test_check_death(test, lh_compress_gzip_trailer_values(trailer, 8U, crc ^ 1U, decoded.size));
    lh_test_buffer_deinit(&decoded);
}

struct gzip_reader_test_source
{
    const lh_byte_t *data;
    size_t size;
    size_t position;
    lh_bool_t pending;
};

typedef struct gzip_reader_test_source gzip_reader_test_source_t;

lh_ssize_t
gzip_reader_test_read(lh_self_ptr context, lh_ptr output, lh_usize_t size)
{
    gzip_reader_test_source_t *source = (gzip_reader_test_source_t *)context;
    if (size == 0U)
    {
        return 0;
    }
    if (source->pending)
    {
        source->pending = lh_bool_false;
        return LH_IO_PENDING;
    }
    source->pending = lh_bool_true;
    if (source->position == source->size)
    {
        return 0;
    }
    *(lh_byte_t *)output = source->data[source->position++];
    return 1;
}

lh_void
compress_gzip_reader_streams_concatenated_members_across_pending_boundaries(lh_test_t *test)
{
    lh_test_buffer_t input;

    lh_test_buffer_init_from(&input, gzip_sample, sizeof(gzip_sample));
    lh_test_buffer_append(&input, gzip_sample, sizeof(gzip_sample));
    gzip_reader_test_source_t source = {input.data, input.size, 0U, lh_bool_false};
    lh_io_reader_t io;
    lh_io_reader_init(&io, gzip_reader_test_read, &source);
    lh_compress_gzip_header_decoder_t header;
    lh_compress_deflate_reader_t deflate;
    lh_byte_t scratch[LH_COMPRESS_DEFLATE_READER_INPUT_SIZE];
    lh_byte_t history[LH_COMPRESS_DEFLATE_READER_HISTORY_SIZE];
    lh_compress_gzip_reader_t gzip;
    lh_compress_gzip_reader_init(&gzip, &io, &header, &deflate, scratch, history, 2400U, 36U);
    lh_io_reader_t reader;
    lh_compress_gzip_reader_get_reader(&gzip, &reader);
    lh_test_buffer_t result = {0};
    for (;;)
    {
        lh_byte_t out[7];
        const lh_ssize_t n = lh_io_reader_read(&reader, out, sizeof(out));
        if (n == LH_IO_PENDING)
        {
            continue;
        }
        lh_test_require_ge(test, n, 0);
        if (n == 0)
        {
            break;
        }
        lh_test_buffer_append(&result, out, (lh_usize_t)n);
    }
    lh_test_buffer_t expected = {0};
    for (int i = 0; i < 200; ++i)
    {
        lh_test_buffer_append(&expected, "Hello gzip!\0", 12);
    }
    lh_test_check(test, lh_test_buffer_is_equal(&result, &expected));
    lh_test_check_eq(test, source.position, input.size);
    lh_test_check_eq(test, lh_compress_gzip_reader_get_total(&gzip), 2400U);
    lh_test_check_eq(test, lh_compress_gzip_reader_get_metadata(&gzip), 36U);
    lh_test_buffer_deinit(&input);
    lh_test_buffer_deinit(&result);
    lh_test_buffer_deinit(&expected);
}

lh_void
compress_gzip_reader_reports_bad_crc_and_independent_limits_after_partial_output(lh_test_t *test)
{
    for (int scenario = 0; scenario < 4; ++scenario)
    {
        lh_test_buffer_t input;

        lh_test_buffer_init_from(&input, gzip_sample, sizeof(gzip_sample));
        if (scenario == 0)
        {
            input.data[input.size - 8] ^= 1U;
        }
        if (scenario == 3)
        {
            lh_test_buffer_resize(&input, input.size - 1u);
        }
        gzip_reader_test_source_t source = {input.data, input.size, 0U, lh_bool_false};
        lh_io_reader_t io;
        lh_io_reader_init(&io, gzip_reader_test_read, &source);
        lh_compress_gzip_header_decoder_t header;
        lh_compress_deflate_reader_t deflate;
        lh_byte_t scratch[LH_COMPRESS_DEFLATE_READER_INPUT_SIZE];
        lh_byte_t history[LH_COMPRESS_DEFLATE_READER_HISTORY_SIZE];
        lh_compress_gzip_reader_t reader;
        lh_compress_gzip_reader_init(&reader, &io, &header, &deflate, scratch, history,
                                     scenario == 1 ? 100U : 1200U, scenario == 2 ? 17U : 18U);
        lh_byte_t out[31];
        size_t total = 0U;
        for (;;)
        {
            const lh_ssize_t n = lh_compress_gzip_reader_read(&reader, out, sizeof(out));
            if (n == LH_IO_PENDING)
            {
                continue;
            }
            if (n > 0)
            {
                total += (size_t)n;
                continue;
            }
            lh_test_at(test, scenario);
            lh_test_check_eq(test, n, LH_IO_ERROR);
            break;
        }
        lh_test_at(test, scenario);
        lh_test_check_gt(test, total, 0U);
        lh_test_check_eq(test, lh_compress_gzip_reader_read(&reader, out, sizeof(out)),
                         LH_IO_ERROR);
        lh_test_buffer_deinit(&input);
    }
}

lh_void
compress_gzip_reader_header_byte_checks_invalid_header(lh_test_t *test)
{
    lh_io_reader_t source;
    lh_io_reader_init(&source, gzip_reader_test_read, lh_null);
    lh_compress_gzip_header_decoder_t header;
    lh_compress_deflate_reader_t deflate;
    lh_byte_t scratch[LH_COMPRESS_DEFLATE_READER_INPUT_SIZE];
    lh_byte_t history[LH_COMPRESS_DEFLATE_READER_HISTORY_SIZE];
    lh_compress_gzip_reader_t reader;
    lh_compress_gzip_reader_init(&reader, &source, &header, &deflate, scratch, history, 1U, 18U);
    lh_test_check(test, !lh_compress_gzip_reader_try_header_byte(&reader, 0U));
    lh_compress_gzip_reader_init(&reader, &source, &header, &deflate, scratch, history, 1U, 18U);
    lh_test_check_death(test, lh_compress_gzip_reader_header_byte(&reader, 0U));
}

lh_void
compress_gzip_reader_streams_optional_header_and_rejects_bad_header_crc(lh_test_t *test)
{
    const lh_byte_t fixture[] = {31, 139, 8,   30,  0,   0,   0,   0,   2,   255, 3,   0,
                                 97, 98,  99,  102, 105, 108, 101, 110, 97,  109, 101, 0,
                                 99, 111, 109, 109, 101, 110, 116, 0,   121, 41,  203, 47,
                                 40, 201, 204, 207, 75,  204, 81,  200, 72,  77,  76,  73,
                                 45, 2,   0,   135, 48,  239, 52,  15,  0,   0,   0};
    const lh_bool_t corrupts[] = {lh_bool_false, lh_bool_true};

    for (lh_usize_t i_corrupt = 0; i_corrupt < sizeof(corrupts) / sizeof(corrupts[0]); ++i_corrupt)
    {
        const lh_bool_t corrupt = corrupts[i_corrupt];

        lh_test_buffer_t data;

        lh_test_buffer_init_from(&data, fixture, sizeof(fixture));
        if (corrupt)
        {
            data.data[33] ^= 1U;
        }
        gzip_reader_test_source_t source = {data.data, data.size, 0U, lh_bool_false};
        lh_io_reader_t io;
        lh_io_reader_init(&io, gzip_reader_test_read, &source);
        lh_compress_gzip_header_decoder_t header;
        lh_compress_deflate_reader_t deflate;
        lh_byte_t scratch[LH_COMPRESS_DEFLATE_READER_INPUT_SIZE];
        lh_byte_t history[LH_COMPRESS_DEFLATE_READER_HISTORY_SIZE];
        lh_compress_gzip_reader_t reader;
        lh_compress_gzip_reader_init(&reader, &io, &header, &deflate, scratch, history, 100U, 100U);
        lh_test_buffer_t result = {0};
        for (;;)
        {
            lh_byte_t out[3];
            const lh_ssize_t n = lh_compress_gzip_reader_read(&reader, out, sizeof(out));
            if (n == LH_IO_PENDING)
            {
                continue;
            }
            if (n <= 0)
            {
                lh_test_check_eq(test, n, corrupt ? LH_IO_ERROR : 0);
                break;
            }
            lh_test_buffer_append(&result, out, (lh_usize_t)n);
        }
        lh_test_check_string_eq(test,
                                lh_test_string_from_bytes((const char *)result.data, result.size),
                                corrupt ? "" : "optional header");
        lh_test_buffer_deinit(&data);
        lh_test_buffer_deinit(&result);
    }
}

lh_void
compress_gzip_reader_step_header_handles_pending_and_completes_header(lh_test_t *test)
{
    gzip_reader_test_source_t source = {gzip_sample, sizeof(gzip_sample), 0U, lh_bool_false};
    lh_io_reader_t io;
    lh_io_reader_init(&io, gzip_reader_test_read, &source);
    lh_compress_gzip_header_decoder_t header;
    lh_compress_deflate_reader_t deflate;
    lh_byte_t scratch[LH_COMPRESS_DEFLATE_READER_INPUT_SIZE];
    lh_byte_t history[LH_COMPRESS_DEFLATE_READER_HISTORY_SIZE];
    lh_compress_gzip_reader_t reader;
    lh_compress_gzip_reader_init(&reader, &io, &header, &deflate, scratch, history, 1200U, 18U);
    lh_test_check_eq(test, lh_compress_gzip_reader_step_header(&reader), 0);
    lh_test_check_eq(test, lh_compress_gzip_reader_step_header(&reader), LH_IO_PENDING);
    while (lh_compress_gzip_reader_get_phase(&reader) == lh_compress_gzip_reader_phase_header)
    {
        const lh_ssize_t n = lh_compress_gzip_reader_step_header(&reader);
        lh_test_require(test, n == 0 || n == LH_IO_PENDING);
    }
    lh_test_check_eq(test, lh_compress_gzip_reader_get_phase(&reader),
                     lh_compress_gzip_reader_phase_deflate);
    lh_test_check_eq(test, source.position, 10U);
}

lh_void
compress_gzip_reader_step_deflate_accumulates_crc_before_trailer(lh_test_t *test)
{
    gzip_reader_test_source_t source = {gzip_sample, sizeof(gzip_sample), 0U, lh_bool_false};
    lh_io_reader_t io;
    lh_io_reader_init(&io, gzip_reader_test_read, &source);
    lh_compress_gzip_header_decoder_t header;
    lh_compress_deflate_reader_t deflate;
    lh_byte_t scratch[LH_COMPRESS_DEFLATE_READER_INPUT_SIZE];
    lh_byte_t history[LH_COMPRESS_DEFLATE_READER_HISTORY_SIZE];
    lh_compress_gzip_reader_t reader;
    lh_compress_gzip_reader_init(&reader, &io, &header, &deflate, scratch, history, 1200U, 18U);
    while (lh_compress_gzip_reader_get_phase(&reader) == lh_compress_gzip_reader_phase_header)
    {
        const lh_ssize_t n = lh_compress_gzip_reader_step_header(&reader);
        lh_test_require(test, n == 0 || n == LH_IO_PENDING);
    }
    lh_test_buffer_t decoded = {0};
    while (lh_compress_gzip_reader_get_phase(&reader) == lh_compress_gzip_reader_phase_deflate)
    {
        lh_byte_t out[17];
        const lh_ssize_t n = lh_compress_gzip_reader_step_deflate(&reader, out, sizeof(out));
        if (n == LH_IO_PENDING)
        {
            continue;
        }
        lh_test_require_ge(test, n, 0);
        if (n > 0)
        {
            lh_test_buffer_append(&decoded, out, (lh_usize_t)n);
        }
    }
    lh_test_check_eq(test, decoded.size, 1200U);
    lh_test_check_eq(test, lh_compress_gzip_reader_get_member_size(&reader), decoded.size);
    lh_test_check_eq(test, lh_compress_gzip_reader_get_crc(&reader),
                     lh_hash_crc32(decoded.data, decoded.size));
    lh_test_check_eq(test, lh_compress_gzip_reader_get_phase(&reader),
                     lh_compress_gzip_reader_phase_trailer);
    lh_test_buffer_deinit(&decoded);
}

lh_void
compress_gzip_reader_step_trailer_validates_crc_and_advances_member(lh_test_t *test)
{
    gzip_reader_test_source_t source = {gzip_sample + sizeof(gzip_sample) - 8U, 8U, 0U,
                                        lh_bool_false};
    lh_io_reader_t io;
    lh_io_reader_init(&io, gzip_reader_test_read, &source);
    lh_compress_gzip_header_decoder_t header;
    lh_compress_deflate_reader_t deflate;
    lh_byte_t scratch[LH_COMPRESS_DEFLATE_READER_INPUT_SIZE];
    lh_byte_t history[LH_COMPRESS_DEFLATE_READER_HISTORY_SIZE];
    lh_compress_gzip_reader_t reader;
    lh_compress_gzip_reader_init(&reader, &io, &header, &deflate, scratch, history, 1200U, 18U);
    lh_test_buffer_t decoded = {0};
    for (int i = 0; i < 100; ++i)
    {
        lh_test_buffer_append(&decoded, "Hello gzip!\0", 12);
    }
    lh_compress_gzip_reader_set_crc(&reader, lh_hash_crc32(decoded.data, decoded.size));
    lh_compress_gzip_reader_set_member_size(&reader, decoded.size);
    lh_compress_gzip_reader_set_metadata(&reader, 10U);
    lh_compress_gzip_reader_set_phase(&reader, lh_compress_gzip_reader_phase_trailer);
    while (lh_compress_gzip_reader_get_phase(&reader) == lh_compress_gzip_reader_phase_trailer)
    {
        const lh_ssize_t n = lh_compress_gzip_reader_step_trailer(&reader);
        lh_test_require(test, n == 0 || n == LH_IO_PENDING);
    }
    lh_test_check_eq(test, lh_compress_gzip_reader_get_total(&reader), 1200U);
    lh_test_check_eq(test, lh_compress_gzip_reader_get_metadata(&reader), 18U);
    lh_test_check_eq(test, lh_compress_gzip_reader_get_phase(&reader),
                     lh_compress_gzip_reader_phase_next);
    lh_test_buffer_deinit(&decoded);
}

lh_void
compress_gzip_reader_step_marks_source_error_sticky(lh_test_t *test)
{
    gzip_reader_test_source_t source = {gzip_sample, 0U, 0U, lh_bool_false};
    lh_io_reader_t io;
    lh_io_reader_init(&io, gzip_reader_test_read, &source);
    lh_compress_gzip_header_decoder_t header;
    lh_compress_deflate_reader_t deflate;
    lh_byte_t scratch[LH_COMPRESS_DEFLATE_READER_INPUT_SIZE];
    lh_byte_t history[LH_COMPRESS_DEFLATE_READER_HISTORY_SIZE];
    lh_compress_gzip_reader_t reader;
    lh_compress_gzip_reader_init(&reader, &io, &header, &deflate, scratch, history, 1U, 18U);
    lh_byte_t out;
    lh_test_check_eq(test, lh_compress_gzip_reader_try_step(&reader, &out, 1U), LH_IO_ERROR);
    lh_test_check_eq(test, lh_compress_gzip_reader_get_phase(&reader),
                     lh_compress_gzip_reader_phase_error);
    lh_test_check_eq(test, lh_compress_gzip_reader_try_step(&reader, &out, 1U), LH_IO_ERROR);
    lh_test_check_death(test, lh_compress_gzip_reader_step(&reader, &out, 1U));
}

lh_void
compress_gzip_reader_checked_steps_report_header_deflate_and_trailer_errors(lh_test_t *test)
{
    gzip_reader_test_source_t source = {lh_null, 0U, 0U, lh_bool_false};
    lh_io_reader_t io;
    lh_io_reader_init(&io, gzip_reader_test_read, &source);
    lh_compress_gzip_header_decoder_t header;
    lh_compress_deflate_reader_t deflate;
    lh_byte_t scratch[LH_COMPRESS_DEFLATE_READER_INPUT_SIZE];
    lh_byte_t history[LH_COMPRESS_DEFLATE_READER_HISTORY_SIZE];
    lh_compress_gzip_reader_t reader;
    lh_compress_gzip_reader_init(&reader, &io, &header, &deflate, scratch, history, 10U, 18U);
    lh_test_check_eq(test, lh_compress_gzip_reader_try_step_header(&reader), LH_IO_ERROR);
    source.pending = lh_bool_false;
    lh_test_check_death(test, lh_compress_gzip_reader_step_header(&reader));
    lh_compress_deflate_reader_init(&deflate, &io, scratch, sizeof(scratch), history, 10U);
    lh_compress_deflate_reader_set_phase(&deflate, lh_compress_deflate_reader_phase_error);
    lh_compress_gzip_reader_set_phase(&reader, lh_compress_gzip_reader_phase_deflate);
    lh_byte_t out;
    lh_test_check_eq(test, lh_compress_gzip_reader_try_step_deflate(&reader, &out, 1U),
                     LH_IO_ERROR);
    lh_test_check_death(test, lh_compress_gzip_reader_step_deflate(&reader, &out, 1U));
    lh_compress_gzip_reader_set_phase(&reader, lh_compress_gzip_reader_phase_trailer);
    lh_compress_gzip_reader_set_metadata(&reader, 18U);
    lh_test_check_eq(test, lh_compress_gzip_reader_try_step_trailer(&reader), LH_IO_ERROR);
    lh_test_check_death(test, lh_compress_gzip_reader_step_trailer(&reader));
}

lh_void
compress_gzip_put_header_appends_minimal_header_the_decoder_accepts(lh_test_t *test)
{
    lh_byte_t output[12] = {'x', 'y'};
    lh_usize_t written = 2U;
    lh_compress_gzip_put_header(output, sizeof(output), &written);
    lh_test_check_eq(test, written, 12U);
    const lh_byte_t expected[] = {31, 139, 8, 0, 0, 0, 0, 0, 0, 255};
    lh_test_check(test, (memcmp(expected, output + 2, sizeof(expected)) == 0));
    lh_usize_t consumed = 0U;
    lh_compress_gzip_header(output + 2, 10U, &consumed);
    lh_test_check_eq(test, consumed, LH_COMPRESS_GZIP_HEADER_SIZE);
    written = 3U;
    lh_test_check(test, !lh_compress_gzip_try_put_header(output, sizeof(output), &written));
    lh_test_check_eq(test, written, 3U);
    lh_test_check_death(test, lh_compress_gzip_put_header(output, sizeof(output), &written));
}

lh_void
compress_gzip_put_trailer_appends_values_the_trailer_check_accepts(lh_test_t *test)
{
    lh_byte_t output[9] = {0};
    lh_usize_t written = 1U;
    lh_compress_gzip_put_trailer(0x11223344U, (lh_usize_t)0x100000005ULL, output, sizeof(output),
                                 &written);
    lh_test_check_eq(test, written, 9U);
    lh_test_check_eq(test, output[1], 0x44U);
    lh_test_check_eq(test, output[5], 0x05U);
    lh_test_check(test, lh_compress_gzip_try_trailer_values(output + 1, 8U, 0x11223344U, 5U));
    written = 2U;
    lh_test_check(test,
                  !lh_compress_gzip_try_put_trailer(1U, 1U, output, sizeof(output), &written));
    lh_test_check_eq(test, written, 2U);
    lh_test_check_death(test,
                        lh_compress_gzip_put_trailer(1U, 1U, output, sizeof(output), &written));
}

lh_void
compress_gzip_bound_adds_header_and_trailer_to_the_stream_bound(lh_test_t *test)
{
    lh_usize_t bound = 0U;
    lh_compress_gzip_bound(0U, &bound);
    lh_test_check_eq(test, bound, 23U);
    lh_compress_gzip_bound(65536U, &bound);
    lh_test_check_eq(test, bound, 65574U);
    bound = 1U;
    lh_test_check(test, !lh_compress_gzip_try_bound(LH_USIZE_T_MAX - 20U, &bound));
    lh_test_check_eq(test, bound, 1U);
    lh_test_check_death(test, lh_compress_gzip_bound(LH_USIZE_T_MAX, &bound));
}

lh_void
compress_gzip_encode_writes_members_the_decoders_accept(lh_test_t *test)
{
    lh_compress_deflate_encoder_t *encoder = malloc(sizeof(*encoder));
    lh_compress_deflate_encoder_init(encoder, LH_COMPRESS_DEFLATE_MATCHER_CHAIN_LIMIT);
    lh_test_buffer_t text = {0};
    for (int i = 0; i < 400; ++i)
    {
        char row[32];

        snprintf(row, sizeof(row), "<li>item %d</li>\n", i % 17);
        lh_test_buffer_append_text(&text, row);
    }
    lh_test_buffer_t empty = {0};
    lh_test_buffer_t hello = {0};
    lh_test_buffer_append_text(&hello, "Hello");
    const lh_test_buffer_t *const inputs[] = {&empty, &hello, &text};
    lh_test_buffer_t joined = {0};
    lh_test_buffer_t expected = {0};
    for (lh_usize_t i_input = 0; i_input < sizeof(inputs) / sizeof(inputs[0]); ++i_input)
    {
        const lh_test_buffer_t *input = inputs[i_input];

        lh_usize_t bound = 0U;
        lh_compress_gzip_bound(input->size, &bound);
        lh_test_buffer_t member;

        lh_test_buffer_init(&member, bound, 0u);
        lh_usize_t written = 0U;
        lh_compress_gzip_encode(encoder, (const lh_byte_t *)input->data, input->size, member.data,
                                member.size, &written);
        lh_test_buffer_resize(&member, written);
        lh_test_buffer_t decoded;

        lh_test_buffer_init(&decoded, input->size + 1U, 0u);
        lh_usize_t size = 0U;
        lh_test_require(test, lh_compress_gzip_try_decode(member.data, member.size, decoded.data,
                                                          decoded.size, &size));
        lh_test_check_eq(test, size, input->size);
        lh_test_check_bytes_eq(test, decoded.data, input->data, size);
        lh_test_buffer_append(&joined, member.data, member.size);
        lh_test_buffer_append(&expected, input->data, input->size);
        lh_test_buffer_deinit(&member);
        lh_test_buffer_deinit(&decoded);
    }
    lh_test_check_lt(test, joined.size, text.size / 4U);
    lh_test_buffer_t decoded;

    lh_test_buffer_init(&decoded, expected.size, 0u);
    lh_usize_t size = 0U;
    lh_compress_gzip_decode(joined.data, joined.size, decoded.data, decoded.size, &size);
    lh_test_check_eq(test, size, expected.size);
    lh_test_check_bytes_eq(test, decoded.data, expected.data, expected.size);
    free(encoder);
    lh_test_buffer_deinit(&text);
    lh_test_buffer_deinit(&empty);
    lh_test_buffer_deinit(&hello);
    lh_test_buffer_deinit(&joined);
    lh_test_buffer_deinit(&expected);
    lh_test_buffer_deinit(&decoded);
}

lh_void
compress_gzip_encode_reports_insufficient_output(lh_test_t *test)
{
    lh_compress_deflate_encoder_t *encoder = malloc(sizeof(*encoder));
    lh_compress_deflate_encoder_init(encoder, LH_COMPRESS_DEFLATE_MATCHER_CHAIN_LIMIT);
    const lh_byte_t input[] = {'a', 'b', 'c'};
    lh_usize_t written = 7U;
    lh_byte_t output[64];
    lh_test_check(
        test, !lh_compress_gzip_try_encode(encoder, input, sizeof(input), output, 12U, &written));
    lh_test_check(
        test, !lh_compress_gzip_try_encode(encoder, input, sizeof(input), output, 20U, &written));
    lh_test_check_eq(test, written, 7U);
    lh_test_check(test, lh_compress_gzip_try_encode(encoder, input, sizeof(input), output,
                                                    sizeof(output), &written));
    lh_test_check_eq(test, written, 23U);
    lh_test_check_death(
        test, lh_compress_gzip_encode(encoder, input, sizeof(input), output, 12U, &written));
    free(encoder);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(compress_gzip, decodes_concatenated_members_and_checks_trailer),
    lh_test_entry_of(compress_gzip, validates_optional_header_fields_and_header_crc),
    lh_test_entry_of(compress_gzip_header, validates_and_preserves_result_on_failure),
    lh_test_entry_of(compress_gzip_trailer, verifies_content_and_length),
    lh_test_entry_of(compress_gzip_header_decoder, resumes_one_byte_at_a_time_and_stops_at_payload),
    lh_test_entry_of(compress_gzip_header_decoder, enforces_header_limit_and_sticky_errors),
    lh_test_entry_of(compress_gzip_header_decoder, rejects_bad_magic_and_bad_header_crc),
    lh_test_entry_of(compress_gzip_trailer_values, validates_incrementally_computed_crc),
    lh_test_entry_of(compress_gzip_reader, streams_concatenated_members_across_pending_boundaries),
    lh_test_entry_of(compress_gzip_reader,
                     reports_bad_crc_and_independent_limits_after_partial_output),
    lh_test_entry_of(compress_gzip_reader_header_byte, checks_invalid_header),
    lh_test_entry_of(compress_gzip_reader, streams_optional_header_and_rejects_bad_header_crc),
    lh_test_entry_of(compress_gzip_reader_step_header, handles_pending_and_completes_header),
    lh_test_entry_of(compress_gzip_reader_step_deflate, accumulates_crc_before_trailer),
    lh_test_entry_of(compress_gzip_reader_step_trailer, validates_crc_and_advances_member),
    lh_test_entry_of(compress_gzip_reader_step, marks_source_error_sticky),
    lh_test_entry_of(compress_gzip_reader_checked_steps, report_header_deflate_and_trailer_errors),
    lh_test_entry_of(compress_gzip_put_header, appends_minimal_header_the_decoder_accepts),
    lh_test_entry_of(compress_gzip_put_trailer, appends_values_the_trailer_check_accepts),
    lh_test_entry_of(compress_gzip_bound, adds_header_and_trailer_to_the_stream_bound),
    lh_test_entry_of(compress_gzip_encode, writes_members_the_decoders_accept),
    lh_test_entry_of(compress_gzip_encode, reports_insufficient_output),
};

const lh_test_list_t lh_core_compress_gzip_tests = lh_test_list_initializer(entries);
