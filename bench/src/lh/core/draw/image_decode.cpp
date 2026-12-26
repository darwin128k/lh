#include <benchmark/benchmark.h>

#include <lh/core/compress/deflate.h>
#include <lh/core/draw/bmp.h>
#include <lh/core/draw/jpeg.h>
#include <lh/core/draw/png.h>
#include <lh/core/hash/crc.h>

#include <memory>
#include <vector>

namespace
{
void
push_le16(std::vector<lh_byte_t> &out, lh_u16_t v)
{
    out.push_back(static_cast<lh_byte_t>(v & 0xFFU));
    out.push_back(static_cast<lh_byte_t>((v >> 8U) & 0xFFU));
}

void
push_le32(std::vector<lh_byte_t> &out, lh_u32_t v)
{
    out.push_back(static_cast<lh_byte_t>(v & 0xFFU));
    out.push_back(static_cast<lh_byte_t>((v >> 8U) & 0xFFU));
    out.push_back(static_cast<lh_byte_t>((v >> 16U) & 0xFFU));
    out.push_back(static_cast<lh_byte_t>((v >> 24U) & 0xFFU));
}

void
push_be32(std::vector<lh_byte_t> &out, lh_u32_t v)
{
    out.push_back(static_cast<lh_byte_t>((v >> 24U) & 0xFFU));
    out.push_back(static_cast<lh_byte_t>((v >> 16U) & 0xFFU));
    out.push_back(static_cast<lh_byte_t>((v >> 8U) & 0xFFU));
    out.push_back(static_cast<lh_byte_t>(v & 0xFFU));
}

void
push_chunk(std::vector<lh_byte_t> &out, const char tag[4], const std::vector<lh_byte_t> &payload)
{
    push_be32(out, static_cast<lh_u32_t>(payload.size()));
    const lh_usize_t tag_pos = out.size();
    out.insert(out.end(), tag, tag + 4);
    out.insert(out.end(), payload.begin(), payload.end());
    const lh_u32_t crc = lh_hash_crc32_update(0U, out.data() + tag_pos, payload.size() + 4U);
    push_be32(out, crc);
}

std::vector<lh_byte_t>
make_bench_bmp_480x320()
{
    const lh_u32_t w = 480U;
    const lh_u32_t h = 320U;
    const lh_usize_t px_bytes = static_cast<lh_usize_t>(w) * h * 4U;
    std::vector<lh_byte_t> bmp;
    bmp.reserve(54U + px_bytes);
    bmp.push_back('B');
    bmp.push_back('M');
    push_le32(bmp, static_cast<lh_u32_t>(54U + px_bytes));
    push_le16(bmp, 0U);
    push_le16(bmp, 0U);
    push_le32(bmp, 54U);
    push_le32(bmp, 40U);
    push_le32(bmp, w);
    push_le32(bmp, h);
    push_le16(bmp, 1U);
    push_le16(bmp, 32U);
    push_le32(bmp, 0U);
    push_le32(bmp, static_cast<lh_u32_t>(px_bytes));
    push_le32(bmp, 0U);
    push_le32(bmp, 0U);
    push_le32(bmp, 0U);
    push_le32(bmp, 0U);

    for (lh_u32_t y = 0U; y < h; ++y)
    {
        for (lh_u32_t x = 0U; x < w; ++x)
        {
            bmp.push_back(static_cast<lh_byte_t>(x ^ y));
            bmp.push_back(static_cast<lh_byte_t>(y));
            bmp.push_back(static_cast<lh_byte_t>(x));
            bmp.push_back(0xFFU);
        }
    }
    return bmp;
}

std::vector<lh_byte_t>
make_bench_png_480x320()
{
    const lh_u32_t w = 480U;
    const lh_u32_t h = 320U;
    std::vector<lh_byte_t> raw;
    raw.reserve(static_cast<lh_usize_t>(h) * (1U + w * 4U));
    for (lh_u32_t y = 0U; y < h; ++y)
    {
        raw.push_back(1U); // Sub filter
        for (lh_u32_t x = 0U; x < w; ++x)
        {
            raw.push_back(static_cast<lh_byte_t>((x + y) & 0xFFU));
            raw.push_back(static_cast<lh_byte_t>((x * 3U) & 0xFFU));
            raw.push_back(static_cast<lh_byte_t>((y * 5U) & 0xFFU));
            raw.push_back(0xFFU);
        }
    }

    std::vector<lh_byte_t> png = {0x89U, 0x50U, 0x4EU, 0x47U, 0x0DU, 0x0AU, 0x1AU, 0x0AU};
    std::vector<lh_byte_t> ihdr;
    push_be32(ihdr, w);
    push_be32(ihdr, h);
    ihdr.push_back(8U);
    ihdr.push_back(6U);
    ihdr.push_back(0U);
    ihdr.push_back(0U);
    ihdr.push_back(0U);
    push_chunk(png, "IHDR", ihdr);

    std::vector<lh_byte_t> zlib_data = {0x78U, 0x9CU};
    auto encoder = std::make_unique<lh_compress_deflate_encoder_t>();
    std::vector<lh_byte_t> deflated(raw.size() * 2U + 128U, 0U);
    lh_usize_t written = 0U;
    lh_compress_deflate_try_encode(encoder.get(), raw.data(), raw.size(), deflated.data(),
                                   deflated.size(), &written);
    zlib_data.insert(zlib_data.end(), deflated.begin(), deflated.begin() + written);
    push_be32(zlib_data, 1U);
    push_chunk(png, "IDAT", zlib_data);
    push_chunk(png, "IEND", {});
    return png;
}

std::vector<lh_byte_t>
make_bench_jpeg_480x320()
{
    const lh_u16_t w = 480U;
    const lh_u16_t h = 320U;
    std::vector<lh_byte_t> j = {0xFFU, 0xD8U};

    // DQT 0
    j.push_back(0xFFU);
    j.push_back(0xDBU);
    j.push_back(0U);
    j.push_back(67U);
    j.push_back(0U);
    for (int i = 0; i < 64; ++i)
    {
        j.push_back(1U);
    }

    // SOF0 480x320 YCbCr 4:4:4 (3 components, 1x1)
    j.push_back(0xFFU);
    j.push_back(0xC0U);
    j.push_back(0U);
    j.push_back(17U);
    j.push_back(8U);
    j.push_back(static_cast<lh_byte_t>(h >> 8U));
    j.push_back(static_cast<lh_byte_t>(h & 0xFFU));
    j.push_back(static_cast<lh_byte_t>(w >> 8U));
    j.push_back(static_cast<lh_byte_t>(w & 0xFFU));
    j.push_back(3U);
    for (lh_byte_t c = 1U; c <= 3U; ++c)
    {
        j.push_back(c);
        j.push_back(0x11U);
        j.push_back(0U);
    }

    // DHT DC0 & AC0 (1 code of length 1 -> symbol 0 '0')
    for (lh_byte_t tc = 0U; tc <= 1U; ++tc)
    {
        j.push_back(0xFFU);
        j.push_back(0xC4U);
        j.push_back(0U);
        j.push_back(20U);
        j.push_back(static_cast<lh_byte_t>(tc << 4U));
        j.push_back(1U);
        for (int i = 1; i < 16; ++i)
        {
            j.push_back(0U);
        }
        j.push_back(0U);
    }

    // SOS (3 components)
    j.push_back(0xFFU);
    j.push_back(0xDAU);
    j.push_back(0U);
    j.push_back(12U);
    j.push_back(3U);
    for (lh_byte_t c = 1U; c <= 3U; ++c)
    {
        j.push_back(c);
        j.push_back(0x00U);
    }
    j.push_back(0U);
    j.push_back(63U);
    j.push_back(0U);

    // 60*40 = 2400 MCUs * 3 blocks * 2 bits = 14400 bits = 1800 zero bytes
    j.insert(j.end(), 1800U, 0x00U);
    j.push_back(0xFFU);
    j.push_back(0xD9U);
    return j;
}
} // namespace

static void
bm_draw_bmp_decode_480x320(benchmark::State &state)
{
    const auto bmp = make_bench_bmp_480x320();
    std::vector<lh_byte_t> rgba(480U * 320U * 4U, 0U);
    lh_u32_t w = 0U;
    lh_u32_t h = 0U;

    for (auto _ : state)
    {
        const lh_bool_t ok =
            lh_draw_bmp_try_decode(bmp.data(), bmp.size(), rgba.data(), rgba.size(), &w, &h);
        benchmark::DoNotOptimize(ok);
        benchmark::DoNotOptimize(rgba.data());
    }
    state.SetBytesProcessed(static_cast<int64_t>(state.iterations()) *
                            static_cast<int64_t>(rgba.size()));
}

static void
bm_draw_png_decode_480x320(benchmark::State &state)
{
    const auto png = make_bench_png_480x320();
    std::vector<lh_byte_t> rgba(480U * 320U * 4U, 0U);
    lh_u32_t w = 0U;
    lh_u32_t h = 0U;

    for (auto _ : state)
    {
        const lh_bool_t ok =
            lh_draw_png_try_decode(png.data(), png.size(), rgba.data(), rgba.size(), &w, &h);
        benchmark::DoNotOptimize(ok);
        benchmark::DoNotOptimize(rgba.data());
    }
    state.SetBytesProcessed(static_cast<int64_t>(state.iterations()) *
                            static_cast<int64_t>(rgba.size()));
}

BENCHMARK(bm_draw_bmp_decode_480x320);
BENCHMARK(bm_draw_png_decode_480x320);

static void
bm_draw_jpeg_decode_480x320(benchmark::State &state)
{
    const auto jpg = make_bench_jpeg_480x320();
    std::vector<lh_byte_t> rgba(480U * 320U * 4U, 0U);
    lh_u32_t w = 0U;
    lh_u32_t h = 0U;

    for (auto _ : state)
    {
        const lh_bool_t ok =
            lh_draw_jpeg_try_decode(jpg.data(), jpg.size(), rgba.data(), rgba.size(), &w, &h);
        benchmark::DoNotOptimize(ok);
        benchmark::DoNotOptimize(rgba.data());
    }
    state.SetBytesProcessed(static_cast<int64_t>(state.iterations()) *
                            static_cast<int64_t>(rgba.size()));
}

BENCHMARK(bm_draw_jpeg_decode_480x320);
