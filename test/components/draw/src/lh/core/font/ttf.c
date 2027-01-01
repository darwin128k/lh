/**
 * @file ttf.c
 * @brief Tests for ::lh_font_ttf_t parser, cmap lookup, AA rasterizer, and font builder.
 */

#include <string.h>

#include <lh/core/font/ttf.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
push_u16(lh_test_block_t *buf, lh_u16_t v)
{
    lh_test_block_append_byte(buf, (lh_byte_t)((v >> 8) & 0xFFU));
    lh_test_block_append_byte(buf, (lh_byte_t)(v & 0xFFU));
}

lh_void
push_s16(lh_test_block_t *buf, lh_s16_t v)
{
    push_u16(buf, (lh_u16_t)v);
}

lh_void
push_u32(lh_test_block_t *buf, lh_u32_t v)
{
    lh_test_block_append_byte(buf, (lh_byte_t)((v >> 24) & 0xFFU));
    lh_test_block_append_byte(buf, (lh_byte_t)((v >> 16) & 0xFFU));
    lh_test_block_append_byte(buf, (lh_byte_t)((v >> 8) & 0xFFU));
    lh_test_block_append_byte(buf, (lh_byte_t)(v & 0xFFU));
}

/* Build a valid minimal SFNT/TTF in memory with 2 glyphs:
   - glyph 0: empty .notdef (advance 500)
   - glyph 1 ('A'): triangle (100,0) -> (500,800) -> (900,0) (clockwise in TTF) */
struct table
{
    char tag[5];
    lh_test_block_t data;
};

typedef struct table table_t;

struct tables
{
    struct table items[7];
    lh_usize_t count;
};

typedef struct tables tables_t;

/* One more table of @p size zeros. */
lh_test_block_t *
add_table(struct tables *self, const char *tag, lh_usize_t size)
{
    struct table *t = &self->items[self->count++];

    memcpy(t->tag, tag, sizeof(t->tag));
    t->data = lh_test_block_from_byte(0U, size);
    return &t->data;
}

lh_test_block_t
make_minimal_ttf(lh_bool_t cyclic)
{
    static struct tables tables_t;
    tables_t.count = 0U;

    /* head (54 bytes) */
    {
        lh_test_block_t *t = add_table(&tables_t, "head", 54U);
        /* unitsPerEm = 1000 at offset 18 */
        t->data[18] = 0x03U;
        t->data[19] = 0xE8U;
        /* indexToLocFormat = 0 (short) at offset 50 */
    }

    /* maxp (6 bytes) */
    {
        lh_test_block_t *t = add_table(&tables_t, "maxp", 0U);
        push_u32(t, 0x00005000U);
        push_u16(t, 2U); /* numGlyphs = 2 */
    }

    /* hhea (36 bytes) */
    {
        lh_test_block_t *t = add_table(&tables_t, "hhea", 36U);
        /* ascent = 800 at 4, descent = -200 at 6 */
        t->data[4] = 0x03U;
        t->data[5] = 0x20U;
        t->data[6] = 0xFFU;
        t->data[7] = 0x38U;
        /* numberOfHMetrics = 2 at 34 */
        t->data[35] = 2U;
    }

    /* hmtx (8 bytes) */
    {
        lh_test_block_t *t = add_table(&tables_t, "hmtx", 0U);
        push_u16(t, 500U);
        push_s16(t, 0);
        push_u16(t, 1000U);
        push_s16(t, 100);
    }

    /* glyf: glyph 0 empty, glyph 1 triangle */
    lh_test_block_t *glyf = add_table(&tables_t, "glyf", 0U);
    if (cyclic)
    {
        for (lh_u16_t id = 0U; id < 2U; ++id)
        {
            push_s16(glyf, -1);
            for (unsigned i = 0; i < 4U; ++i)
            {
                push_s16(glyf, 0);
            }
            push_u16(glyf, 2U);
            push_u16(glyf, (lh_u16_t)(1U - id));
            push_u16(glyf, 0U);
        }
    }
    else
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
        lh_test_block_append_byte(glyf, 0x01U);
        lh_test_block_append_byte(glyf, 0x01U);
        lh_test_block_append_byte(glyf, 0x01U);
        /* dx: 100, +400, +400 */
        push_s16(glyf, 100);
        push_s16(glyf, 400);
        push_s16(glyf, 400);
        /* dy: 0, +800, -800 */
        push_s16(glyf, 0);
        push_s16(glyf, 800);
        push_s16(glyf, -800);
        if ((glyf->size & 1U) != 0U)
        {
            lh_test_block_append_byte(glyf, 0U);
        }
    }

    /* loca (short format: 3 entries for 2 glyphs) */
    {
        lh_test_block_t *t = add_table(&tables_t, "loca", 0U);
        push_u16(t, 0U);               /* glyph 0 start */
        push_u16(t, cyclic ? 8U : 0U); /* glyph 1 start */
        push_u16(t, (lh_u16_t)(glyf->size / 2U));
    }

    /* cmap format 4 mapping 'A' (65) -> glyph 1 */
    {
        lh_test_block_t *t = add_table(&tables_t, "cmap", 0U);
        push_u16(t, 0U); /* version */
        push_u16(t, 1U); /* numTables */
        push_u16(t, 3U); /* platformID = Windows */
        push_u16(t, 1U); /* encodingID = Unicode BMP */
        push_u32(t, 12U);
        /* subtable format 4 at offset 12 */
        push_u16(t, 4U);  /* format */
        push_u16(t, 32U); /* length */
        push_u16(t, 0U);  /* language */
        push_u16(t, 4U);  /* segCountX2 = 2 * 2 */
        push_u16(t, 4U);  /* searchRange */
        push_u16(t, 1U);  /* entrySelector */
        push_u16(t, 0U);  /* rangeShift */
        /* endCode: 'A', 0xFFFF */
        push_u16(t, (lh_u16_t)'A');
        push_u16(t, 0xFFFFU);
        push_u16(t, 0U); /* reservedPad */
        /* startCode: 'A', 0xFFFF */
        push_u16(t, (lh_u16_t)'A');
        push_u16(t, 0xFFFFU);
        /* idDelta: 1 - 'A', 1 */
        push_s16(t, (lh_s16_t)(1 - (int)'A'));
        push_s16(t, 1);
        /* idRangeOffset: 0, 0 */
        push_u16(t, 0U);
        push_u16(t, 0U);
    }

    lh_test_block_t sfnt;
    lh_test_block_clear(&sfnt);
    push_u32(&sfnt, 0x00010000U);
    push_u16(&sfnt, (lh_u16_t)tables_t.count);
    push_u16(&sfnt, 0U);
    push_u16(&sfnt, 0U);
    push_u16(&sfnt, 0U);

    lh_usize_t offset = 12U + tables_t.count * 16U;
    for (lh_usize_t i = 0U; i < tables_t.count; ++i)
    {
        const struct table *t = &tables_t.items[i];

        lh_test_block_append(&sfnt, t->tag, 4U);
        push_u32(&sfnt, 0U);
        push_u32(&sfnt, (lh_u32_t)offset);
        push_u32(&sfnt, (lh_u32_t)t->data.size);
        offset += (t->data.size + 3U) & ~(lh_usize_t)3U;
    }
    for (lh_usize_t i = 0U; i < tables_t.count; ++i)
    {
        const lh_test_block_t *data = &tables_t.items[i].data;

        lh_test_block_append(&sfnt, data->data, data->size);
        lh_test_block_resize(&sfnt, (sfnt.size + 3U) & ~(lh_usize_t)3U);
    }
    return sfnt;
}

lh_void
lh_font_ttf_rejects_invalid_data(lh_test_t *test)
{
    lh_font_ttf_t ttf;
    const lh_byte_t bad[16] = {0};
    lh_test_check_eq(test, lh_font_ttf_try_init(&ttf, lh_null, 0U), lh_bool_false);
    lh_test_check_eq(test, lh_font_ttf_try_init(&ttf, bad, sizeof(bad)), lh_bool_false);
}

lh_void
lh_font_ttf_parses_cmap_rasterizes_aa_and_builds_font(lh_test_t *test)
{
    const lh_test_block_t bytes = make_minimal_ttf(lh_bool_false);

    lh_font_ttf_t ttf;
    lh_test_require_eq(test, lh_font_ttf_try_init(&ttf, bytes.data, bytes.size), lh_bool_true);
    lh_test_check_eq(test, lh_font_ttf_get_units_per_em(&ttf), 1000U);
    lh_test_check_eq(test, lh_font_ttf_get_num_glyphs(&ttf), 2U);

    lh_u16_t gid = 0U;
    lh_test_require_eq(test, lh_font_ttf_try_find_glyph(&ttf, 'A', &gid), lh_bool_true);
    lh_test_check_eq(test, gid, 1U);
    lh_test_check_eq(test, lh_font_ttf_try_find_glyph(&ttf, 'B', &gid), lh_bool_false);

    _Alignas(8) lh_byte_t arena_buf[8192];
    _Alignas(8) lh_byte_t scratch_buf[48U * 1024U];
    lh_memory_arena_t scratch;
    lh_memory_arena_init(&scratch, scratch_buf, sizeof(scratch_buf));
    lh_memory_arena_t arena;
    lh_memory_arena_init(&arena, arena_buf, sizeof(arena_buf));

    lh_font_glyph_t g;
    lh_draw_mask_t m;
    lh_test_require_eq(test,
                       lh_font_ttf_try_rasterize_glyph(&ttf, 1U, 20, &arena, &scratch, &g, &m),
                       lh_bool_true);
    lh_test_check_eq(test, lh_font_glyph_get_advance(&g), 20U);
    lh_test_check_gt(test, lh_draw_mask_get_width(&m), 0U);
    lh_test_check_gt(test, lh_draw_mask_get_height(&m), 0U);

    /* Diagonal triangle edges must produce anti-aliased coverage (0 < v < 255) and solid core. */
    const lh_byte_t *px = lh_draw_mask_get_pixels(&m);
    const lh_usize_t total = (lh_usize_t)lh_draw_mask_get_width(&m) * lh_draw_mask_get_height(&m);
    lh_bool_t has_aa = lh_bool_false;
    lh_bool_t has_solid = lh_bool_false;
    for (lh_usize_t i = 0U; i < total; ++i)
    {
        if (px[i] > 0U && px[i] < 255U)
        {
            has_aa = lh_bool_true;
        }
        if (px[i] == 255U)
        {
            has_solid = lh_bool_true;
        }
    }
    lh_test_check(test, has_aa);
    lh_test_check(test, has_solid);

    /* Build full lh_font_t via arena and measure text. */
    lh_memory_arena_reset(&arena);
    lh_font_range_t range;
    lh_font_range_init(&range, 'A', 1U, 0U);
    lh_font_t font;
    lh_test_require_eq(test,
                       lh_font_ttf_try_build_font(&ttf, 20, &range, 1U, &arena, &scratch, &font),
                       lh_bool_true);
    lh_test_check_eq(test, lh_font_get_glyph_count(&font), 1U);

    lh_u16_t idx = 99U;
    lh_test_require_eq(test, lh_font_try_find_glyph(&font, 'A', &idx), lh_bool_true);
    lh_test_check_eq(test, idx, 0U);

    lh_math_size_t sz;
    lh_str_view_t txt;
    lh_str_view_init_by_size(&txt, "AAA", 3U);
    lh_font_measure_text(&font, txt, &sz);
    lh_test_check_eq(test, lh_math_size_get_width(&sz), 60);
    lh_test_check_gt(test, lh_math_size_get_height(&sz), 0);
}

lh_void
lh_font_ttf_rejects_cyclic_composite_glyph_and_preserves_scratch(lh_test_t *test)
{
    lh_test_block_t bytes = make_minimal_ttf(lh_bool_false);
    lh_font_ttf_t ttf;
    lh_test_require_eq(test, lh_font_ttf_try_init(&ttf, bytes.data, bytes.size), lh_bool_true);
    const lh_usize_t glyph = lh_font_ttf_get_glyf_offset(&ttf);
    /* Replace the triangle with a composite referencing glyph 1 (itself). */
    bytes.data[glyph] = 0xFF;
    bytes.data[glyph + 1] = 0xFF;
    bytes.data[glyph + 10] = 0;
    bytes.data[glyph + 11] = 2;
    bytes.data[glyph + 12] = 0;
    bytes.data[glyph + 13] = 1;
    bytes.data[glyph + 14] = 0;
    bytes.data[glyph + 15] = 0;

    _Alignas(8) lh_byte_t output[1024], temporary[16U * 1024U];
    lh_memory_arena_t arena, scratch;
    lh_memory_arena_init(&arena, output, sizeof(output));
    lh_memory_arena_init(&scratch, temporary, sizeof(temporary));
    lh_test_require_ne(test, lh_memory_arena_try_alloc(&scratch, 8U), lh_null);
    const lh_usize_t mark = lh_memory_arena_get_offset(&scratch);
    lh_font_glyph_t g;
    lh_draw_mask_t m;
    lh_test_check_eq(test, lh_font_ttf_try_rasterize_glyph(&ttf, 1U, 20, &arena, &scratch, &g, &m),
                     lh_bool_false);
    lh_test_check_eq(test, lh_memory_arena_get_offset(&scratch), mark);
    lh_test_check_eq(test, lh_memory_arena_get_offset(&arena), 0U);
}

lh_void
lh_font_ttf_small_scratch_fails_cleanly_and_reusable_scratch_succeeds(lh_test_t *test)
{
    const lh_test_block_t bytes = make_minimal_ttf(lh_bool_false);
    lh_font_ttf_t ttf;
    lh_test_require_eq(test, lh_font_ttf_try_init(&ttf, bytes.data, bytes.size), lh_bool_true);
    _Alignas(8) lh_byte_t output[1024], temporary[16U * 1024U];
    lh_memory_arena_t arena, scratch;
    lh_memory_arena_init(&arena, output, sizeof(output));
    lh_memory_arena_init(&scratch, temporary, 8U);
    lh_font_glyph_t g;
    lh_draw_mask_t m;
    lh_test_check_eq(test, lh_font_ttf_try_rasterize_glyph(&ttf, 1U, 20, &arena, &scratch, &g, &m),
                     lh_bool_false);
    lh_test_check_eq(test, lh_memory_arena_get_offset(&arena), 0U);
    lh_test_check_eq(test, lh_memory_arena_get_offset(&scratch), 0U);
    lh_memory_arena_init(&scratch, temporary, sizeof(temporary));
    lh_test_require_ne(test, lh_memory_arena_try_alloc(&scratch, 8U), lh_null);
    const lh_usize_t mark = lh_memory_arena_get_offset(&scratch);
    for (unsigned i = 0; i < 2; ++i)
    {
        lh_test_require_eq(test,
                           lh_font_ttf_try_rasterize_glyph(&ttf, 1U, 20, &arena, &scratch, &g, &m),
                           lh_bool_true);
        lh_test_check_eq(test, lh_memory_arena_get_offset(&scratch), mark);
    }
}

lh_void
lh_font_ttf_rejects_indirect_composite_cycle(lh_test_t *test)
{
    const lh_test_block_t bytes = make_minimal_ttf(lh_bool_true);
    lh_font_ttf_t ttf;
    lh_test_require_eq(test, lh_font_ttf_try_init(&ttf, bytes.data, bytes.size), lh_bool_true);
    _Alignas(8) lh_byte_t output[1024], temporary[16U * 1024U];
    lh_memory_arena_t arena, scratch;
    lh_memory_arena_init(&arena, output, sizeof(output));
    lh_memory_arena_init(&scratch, temporary, sizeof(temporary));
    lh_font_glyph_t g;
    lh_draw_mask_t m;
    lh_test_check_eq(test, lh_font_ttf_try_rasterize_glyph(&ttf, 1U, 20, &arena, &scratch, &g, &m),
                     lh_bool_false);
    lh_test_check_eq(test, lh_memory_arena_get_offset(&scratch), 0U);
    lh_test_check_eq(test, lh_memory_arena_get_offset(&arena), 0U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(lh_font_ttf, rejects_invalid_data),
    lh_test_entry_of(lh_font_ttf, parses_cmap_rasterizes_aa_and_builds_font),
    lh_test_entry_of(lh_font_ttf, rejects_cyclic_composite_glyph_and_preserves_scratch),
    lh_test_entry_of(lh_font_ttf, small_scratch_fails_cleanly_and_reusable_scratch_succeeds),
    lh_test_entry_of(lh_font_ttf, rejects_indirect_composite_cycle),
};

const lh_test_list_t lh_core_font_ttf_tests = lh_test_list_initializer(entries);
