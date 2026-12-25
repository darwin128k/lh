/**
 * @file ttf.cpp
 * @brief Tests for ::lh_font_ttf_t parser, cmap lookup, AA rasterizer, and font builder.
 */

#include <gtest/gtest.h>

#include <lh/core/font/ttf.h>

#include <cstring>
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

/* Build a valid minimal SFNT/TTF in memory with 2 glyphs:
   - glyph 0: empty .notdef (advance 500)
   - glyph 1 ('A'): triangle (100,0) -> (500,800) -> (900,0) (clockwise in TTF) */
std::vector<lh_byte_t>
make_minimal_ttf()
{
    struct table_blob
    {
        char tag[4];
        std::vector<lh_byte_t> data;
    };

    std::vector<table_blob> tables;

    /* head (54 bytes) */
    {
        table_blob t{{'h', 'e', 'a', 'd'}, std::vector<lh_byte_t>(54U, 0U)};
        /* unitsPerEm = 1000 at offset 18 */
        t.data[18] = 0x03U;
        t.data[19] = 0xE8U;
        /* indexToLocFormat = 0 (short) at offset 50 */
        tables.push_back(t);
    }

    /* maxp (6 bytes) */
    {
        table_blob t{{'m', 'a', 'x', 'p'}, {}};
        push_u32(t.data, 0x00005000U);
        push_u16(t.data, 2U); /* numGlyphs = 2 */
        tables.push_back(t);
    }

    /* hhea (36 bytes) */
    {
        table_blob t{{'h', 'h', 'e', 'a'}, std::vector<lh_byte_t>(36U, 0U)};
        /* ascent = 800 at 4, descent = -200 at 6 */
        t.data[4] = 0x03U;
        t.data[5] = 0x20U;
        t.data[6] = 0xFFU;
        t.data[7] = 0x38U;
        /* numberOfHMetrics = 2 at 34 */
        t.data[35] = 2U;
        tables.push_back(t);
    }

    /* hmtx (8 bytes) */
    {
        table_blob t{{'h', 'm', 't', 'x'}, {}};
        push_u16(t.data, 500U);
        push_s16(t.data, 0);
        push_u16(t.data, 1000U);
        push_s16(t.data, 100);
        tables.push_back(t);
    }

    /* glyf: glyph 0 empty, glyph 1 triangle */
    std::vector<lh_byte_t> glyf;
    {
        /* glyph 1 starts at 0 */
        push_s16(glyf, 1);   /* numContours = 1 */
        push_s16(glyf, 100); /* xMin */
        push_s16(glyf, 0);   /* yMin */
        push_s16(glyf, 900); /* xMax */
        push_s16(glyf, 800); /* yMax */
        push_u16(glyf, 2U);  /* endPtsOfContours[0] = 2 */
        push_u16(glyf, 0U);  /* instructionLength = 0 */
        /* flags: 3 on-curve points (0x01), 2-byte x/y (!0x02, !0x04, !0x10, !0x20) */
        glyf.push_back(0x01U);
        glyf.push_back(0x01U);
        glyf.push_back(0x01U);
        /* dx: 100, +400, +400 */
        push_s16(glyf, 100);
        push_s16(glyf, 400);
        push_s16(glyf, 400);
        /* dy: 0, +800, -800 */
        push_s16(glyf, 0);
        push_s16(glyf, 800);
        push_s16(glyf, -800);
        if ((glyf.size() & 1U) != 0U)
        {
            glyf.push_back(0U);
        }
        tables.push_back(table_blob{{'g', 'l', 'y', 'f'}, glyf});
    }

    /* loca (short format: 3 entries for 2 glyphs) */
    {
        table_blob t{{'l', 'o', 'c', 'a'}, {}};
        push_u16(t.data, 0U); /* glyph 0 start */
        push_u16(t.data, 0U); /* glyph 1 start */
        push_u16(t.data, static_cast<lh_u16_t>(glyf.size() / 2U));
        tables.push_back(t);
    }

    /* cmap format 4 mapping 'A' (65) -> glyph 1 */
    {
        table_blob t{{'c', 'm', 'a', 'p'}, {}};
        push_u16(t.data, 0U); /* version */
        push_u16(t.data, 1U); /* numTables */
        push_u16(t.data, 3U); /* platformID = Windows */
        push_u16(t.data, 1U); /* encodingID = Unicode BMP */
        push_u32(t.data, 12U);
        /* subtable format 4 at offset 12 */
        push_u16(t.data, 4U);  /* format */
        push_u16(t.data, 32U); /* length */
        push_u16(t.data, 0U);  /* language */
        push_u16(t.data, 4U);  /* segCountX2 = 2 * 2 */
        push_u16(t.data, 4U);  /* searchRange */
        push_u16(t.data, 1U);  /* entrySelector */
        push_u16(t.data, 0U);  /* rangeShift */
        /* endCode: 'A', 0xFFFF */
        push_u16(t.data, static_cast<lh_u16_t>('A'));
        push_u16(t.data, 0xFFFFU);
        push_u16(t.data, 0U); /* reservedPad */
        /* startCode: 'A', 0xFFFF */
        push_u16(t.data, static_cast<lh_u16_t>('A'));
        push_u16(t.data, 0xFFFFU);
        /* idDelta: 1 - 'A', 1 */
        push_s16(t.data, static_cast<lh_s16_t>(1 - static_cast<int>('A')));
        push_s16(t.data, 1);
        /* idRangeOffset: 0, 0 */
        push_u16(t.data, 0U);
        push_u16(t.data, 0U);
        tables.push_back(t);
    }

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

TEST(lh_font_ttf, RejectsInvalidData)
{
    lh_font_ttf_t ttf;
    const lh_byte_t bad[16] = {0};
    EXPECT_EQ(lh_font_ttf_try_init(&ttf, nullptr, 0U), lh_bool_false);
    EXPECT_EQ(lh_font_ttf_try_init(&ttf, bad, sizeof(bad)), lh_bool_false);
}

TEST(lh_font_ttf, ParsesCmapRasterizesAAAndBuildsFont)
{
    const std::vector<lh_byte_t> bytes = make_minimal_ttf();

    lh_font_ttf_t ttf;
    ASSERT_EQ(lh_font_ttf_try_init(&ttf, bytes.data(), bytes.size()), lh_bool_true);
    EXPECT_EQ(lh_font_ttf_get_units_per_em(&ttf), 1000U);
    EXPECT_EQ(lh_font_ttf_get_num_glyphs(&ttf), 2U);

    lh_u16_t gid = 0U;
    ASSERT_EQ(lh_font_ttf_try_find_glyph(&ttf, 'A', &gid), lh_bool_true);
    EXPECT_EQ(gid, 1U);
    EXPECT_EQ(lh_font_ttf_try_find_glyph(&ttf, 'B', &gid), lh_bool_false);

    lh_byte_t arena_buf[8192];
    lh_memory_arena_t arena;
    lh_memory_arena_init(&arena, arena_buf, sizeof(arena_buf));

    lh_font_glyph_t g;
    lh_draw_mask_t m;
    ASSERT_EQ(lh_font_ttf_try_rasterize_glyph(&ttf, 1U, 20, &arena, &g, &m), lh_bool_true);
    EXPECT_EQ(lh_font_glyph_get_advance(&g), 20U);
    EXPECT_GT(lh_draw_mask_get_width(&m), 0U);
    EXPECT_GT(lh_draw_mask_get_height(&m), 0U);

    /* Diagonal triangle edges must produce anti-aliased coverage (0 < v < 255) and solid core. */
    const lh_byte_t *px = lh_draw_mask_get_pixels(&m);
    const lh_usize_t total =
        static_cast<lh_usize_t>(lh_draw_mask_get_width(&m)) * lh_draw_mask_get_height(&m);
    bool has_aa = false;
    bool has_solid = false;
    for (lh_usize_t i = 0U; i < total; ++i)
    {
        if (px[i] > 0U && px[i] < 255U)
        {
            has_aa = true;
        }
        if (px[i] == 255U)
        {
            has_solid = true;
        }
    }
    EXPECT_TRUE(has_aa);
    EXPECT_TRUE(has_solid);

    /* Build full lh_font_t via arena and measure text. */
    lh_memory_arena_reset(&arena);
    lh_font_range_t range;
    lh_font_range_init(&range, 'A', 1U, 0U);
    lh_font_t font;
    ASSERT_EQ(lh_font_ttf_try_build_font(&ttf, 20, &range, 1U, &arena, &font), lh_bool_true);
    EXPECT_EQ(lh_font_get_glyph_count(&font), 1U);

    lh_u16_t idx = 99U;
    ASSERT_EQ(lh_font_try_find_glyph(&font, 'A', &idx), lh_bool_true);
    EXPECT_EQ(idx, 0U);

    lh_math_size_t sz;
    lh_str_view_t txt;
    lh_str_view_init_by_size(&txt, "AAA", 3U);
    lh_font_measure_text(&font, txt, &sz);
    EXPECT_EQ(lh_math_size_get_width(&sz), 60);
    EXPECT_GT(lh_math_size_get_height(&sz), 0);
}
