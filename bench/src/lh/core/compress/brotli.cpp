#include <benchmark/benchmark.h>

#include <lh/core/compress/brotli.h>

namespace
{

static const lh_byte_t brotli_repeat_q5[] = {0x1BU, 0xBFU, 0x00U, 0x00U, 0xA4U, 0x83U, 0x84U,
                                             0x86U, 0x88U, 0x84U, 0x68U, 0x01U, 0xD8U, 0xD8U};

static const lh_byte_t brotli_dict_q11[] = {
    0x1BU, 0x75U, 0x00U, 0x40U, 0x14U, 0xA1U, 0xD2U, 0x41U, 0x37U, 0x96U, 0xEAU, 0xCCU,
    0x55U, 0x38U, 0xF8U, 0x60U, 0xF2U, 0x20U, 0xC2U, 0xE4U, 0x20U, 0xB2U, 0x80U, 0xF0U,
    0x59U, 0xD0U, 0x3CU, 0xE2U, 0xA0U, 0x66U, 0x6DU, 0x50U, 0x97U, 0xBDU, 0x01U, 0xA5U,
    0x56U, 0xFEU, 0x62U, 0x6DU, 0x7DU, 0xFCU, 0x01U, 0xC9U, 0xE0U, 0x11U, 0xA1U, 0x4FU,
    0x46U, 0xBCU, 0x1AU, 0xC0U, 0x20U, 0x21U, 0x58U, 0xBDU, 0xC7U, 0x61U, 0x35U, 0x9EU,
    0xD6U, 0x8CU, 0x57U, 0x1AU, 0x41U, 0x1BU, 0x2FU, 0xDBU, 0x05U};

} // namespace

static void
BM_compress_brotli_decode_repeat(benchmark::State &state)
{
    lh_byte_t out[256];
    lh_usize_t out_sz = 0U;
    for (auto _ : state)
    {
        const lh_bool_t ok = lh_compress_brotli_try_decode(
            brotli_repeat_q5, sizeof(brotli_repeat_q5), out, sizeof(out), &out_sz);
        benchmark::DoNotOptimize(ok);
        benchmark::DoNotOptimize(out_sz);
    }
    state.SetBytesProcessed(static_cast<int64_t>(state.iterations()) * 192);
}

static void
BM_compress_brotli_decode_dict(benchmark::State &state)
{
    lh_byte_t out[256];
    lh_usize_t out_sz = 0U;
    for (auto _ : state)
    {
        const lh_bool_t ok = lh_compress_brotli_try_decode(brotli_dict_q11, sizeof(brotli_dict_q11),
                                                           out, sizeof(out), &out_sz);
        benchmark::DoNotOptimize(ok);
        benchmark::DoNotOptimize(out_sz);
    }
    state.SetBytesProcessed(static_cast<int64_t>(state.iterations()) * 118);
}

BENCHMARK(BM_compress_brotli_decode_repeat);
BENCHMARK(BM_compress_brotli_decode_dict);
