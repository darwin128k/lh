#include <benchmark/benchmark.h>

#include <lh/core/font/ttf.h>

#include <vector>

namespace
{

void
push_u16(std::vector<lh_byte_t> &buf, lh_u16_t v)
{
    buf.push_back(static_cast<lh_byte_t>((v >> 8) & 0xFFU));
    buf.push_back(static_cast<lh_byte_t>(v & 0xFFU));
}

void
push_s16(std::vector<lh_byte_t> &buf, lh_s16_t v)
{
    push_u16(buf, static_cast<lh_u16_t>(v));
}

void
push_u32(std::vector<lh_byte_t> &buf, lh_u32_t v)
{
    buf.push_back(static_cast<lh_byte_t>((v >> 24) & 0xFFU));
    buf.push_back(static_cast<lh_byte_t>((v >> 16) & 0xFFU));
    buf.push_back(static_cast<lh_byte_t>((v >> 8) & 0xFFU));
    buf.push_back(static_cast<lh_byte_t>(v & 0xFFU));
}

std::vector<lh_byte_t>
make_bench_ttf()
{
    struct table_blob
    {
        char tag[4];
        std::vector<lh_byte_t> data;
    };

    std::vector<table_blob> tables;

    table_blob head{{'h', 'e', 'a', 'd'}, std::vector<lh_byte_t>(54U, 0U)};
    head.data[18] = 0x03U;
    head.data[19] = 0xE8U;
    tables.push_back(head);

    table_blob maxp{{'m', 'a', 'x', 'p'}, {}};
    push_u32(maxp.data, 0x00005000U);
    push_u16(maxp.data, 2U);
    tables.push_back(maxp);

    table_blob hhea{{'h', 'h', 'e', 'a'}, std::vector<lh_byte_t>(36U, 0U)};
    hhea.data[4] = 0x03U;
    hhea.data[5] = 0x20U;
    hhea.data[6] = 0xFFU;
    hhea.data[7] = 0x38U;
    hhea.data[35] = 2U;
    tables.push_back(hhea);

    table_blob hmtx{{'h', 'm', 't', 'x'}, {}};
    push_u16(hmtx.data, 500U);
    push_s16(hmtx.data, 0);
    push_u16(hmtx.data, 1000U);
    push_s16(hmtx.data, 100);
    tables.push_back(hmtx);

    std::vector<lh_byte_t> glyf;
    push_s16(glyf, 1);
    push_s16(glyf, 100);
    push_s16(glyf, 0);
    push_s16(glyf, 900);
    push_s16(glyf, 800);
    push_u16(glyf, 2U);
    push_u16(glyf, 0U);
    glyf.push_back(0x01U);
    glyf.push_back(0x01U);
    glyf.push_back(0x01U);
    push_s16(glyf, 100);
    push_s16(glyf, 400);
    push_s16(glyf, 400);
    push_s16(glyf, 0);
    push_s16(glyf, 800);
    push_s16(glyf, -800);
    if ((glyf.size() & 1U) != 0U)
    {
        glyf.push_back(0U);
    }
    tables.push_back(table_blob{{'g', 'l', 'y', 'f'}, glyf});

    table_blob loca{{'l', 'o', 'c', 'a'}, {}};
    push_u16(loca.data, 0U);
    push_u16(loca.data, 0U);
    push_u16(loca.data, static_cast<lh_u16_t>(glyf.size() / 2U));
    tables.push_back(loca);

    table_blob cmap{{'c', 'm', 'a', 'p'}, {}};
    push_u16(cmap.data, 0U);
    push_u16(cmap.data, 1U);
    push_u16(cmap.data, 3U);
    push_u16(cmap.data, 1U);
    push_u32(cmap.data, 12U);
    push_u16(cmap.data, 4U);
    push_u16(cmap.data, 32U);
    push_u16(cmap.data, 0U);
    push_u16(cmap.data, 4U);
    push_u16(cmap.data, 4U);
    push_u16(cmap.data, 1U);
    push_u16(cmap.data, 0U);
    push_u16(cmap.data, static_cast<lh_u16_t>('A'));
    push_u16(cmap.data, 0xFFFFU);
    push_u16(cmap.data, 0U);
    push_u16(cmap.data, static_cast<lh_u16_t>('A'));
    push_u16(cmap.data, 0xFFFFU);
    push_s16(cmap.data, static_cast<lh_s16_t>(1 - static_cast<int>('A')));
    push_s16(cmap.data, 1);
    push_u16(cmap.data, 0U);
    push_u16(cmap.data, 0U);
    tables.push_back(cmap);

    std::vector<lh_byte_t> sfnt;
    push_u32(sfnt, 0x00010000U);
    push_u16(sfnt, static_cast<lh_u16_t>(tables.size()));
    push_u16(sfnt, 0U);
    push_u16(sfnt, 0U);
    push_u16(sfnt, 0U);
    lh_usize_t offset = 12U + tables.size() * 16U;
    for (const auto &tb : tables)
    {
        sfnt.push_back(static_cast<lh_byte_t>(tb.tag[0]));
        sfnt.push_back(static_cast<lh_byte_t>(tb.tag[1]));
        sfnt.push_back(static_cast<lh_byte_t>(tb.tag[2]));
        sfnt.push_back(static_cast<lh_byte_t>(tb.tag[3]));
        push_u32(sfnt, 0U);
        push_u32(sfnt, static_cast<lh_u32_t>(offset));
        push_u32(sfnt, static_cast<lh_u32_t>(tb.data.size()));
        offset += (tb.data.size() + 3U) & ~static_cast<lh_usize_t>(3U);
    }
    for (const auto &tb : tables)
    {
        sfnt.insert(sfnt.end(), tb.data.begin(), tb.data.end());
        while ((sfnt.size() & 3U) != 0U)
        {
            sfnt.push_back(0U);
        }
    }
    return sfnt;
}

} // namespace

static void
BM_font_ttf_rasterize_glyph(benchmark::State &state)
{
    const lh_s32_t px = static_cast<lh_s32_t>(state.range(0));
    const std::vector<lh_byte_t> bytes = make_bench_ttf();
    lh_font_ttf_t ttf;
    lh_font_ttf_try_init(&ttf, bytes.data(), bytes.size());

    alignas(8) lh_byte_t arena_buf[8192];
    alignas(8) lh_byte_t scratch_buf[48U * 1024U];
    lh_memory_arena_t scratch;
    lh_memory_arena_init(&scratch, scratch_buf, sizeof(scratch_buf));
    lh_memory_arena_t arena;
    lh_memory_arena_init(&arena, arena_buf, sizeof(arena_buf));

    lh_font_glyph_t g;
    lh_draw_mask_t m;
    for (auto _ : state)
    {
        lh_memory_arena_reset(&arena);
        const lh_bool_t ok =
            lh_font_ttf_try_rasterize_glyph(&ttf, 1U, px, &arena, &scratch, &g, &m);
        benchmark::DoNotOptimize(ok);
    }
}

BENCHMARK(BM_font_ttf_rasterize_glyph)->Arg(16)->Arg(32);
