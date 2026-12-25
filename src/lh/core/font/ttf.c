#include <lh/core/font/ttf.h>

#include <lh/core/math.h>
#include <lh/core/null.h>
#include <lh/core/ptr.h>
#include <lh/core/util/return.h>

#define LH_FONT_TTF_TAG(a, b, c, d)                                                                \
    ((lh_cast_static(lh_u32_t, (a)) << 24) | (lh_cast_static(lh_u32_t, (b)) << 16) |               \
     (lh_cast_static(lh_u32_t, (c)) << 8) | lh_cast_static(lh_u32_t, (d)))

#define LH_FONT_TTF_U16(p, off)                                                                    \
    (lh_cast_static(lh_u16_t, (lh_cast_static(lh_u16_t, (p)[(off)]) << 8) |                        \
                                  lh_cast_static(lh_u16_t, (p)[(off) + 1U])))

#define LH_FONT_TTF_S16(p, off) lh_cast_static(lh_s16_t, LH_FONT_TTF_U16((p), (off)))

#define LH_FONT_TTF_U32(p, off)                                                                    \
    ((lh_cast_static(lh_u32_t, (p)[(off)]) << 24) |                                                \
     (lh_cast_static(lh_u32_t, (p)[(off) + 1U]) << 16) |                                           \
     (lh_cast_static(lh_u32_t, (p)[(off) + 2U]) << 8) | lh_cast_static(lh_u32_t, (p)[(off) + 3U]))

#define LH_FONT_TTF_MAX_EDGES 2048U
#define LH_FONT_TTF_MAX_PTS 1024U
#define LH_FONT_TTF_MAX_ENDS 128U
#define LH_FONT_TTF_MAX_COMP 16U
#define LH_FONT_TTF_SCAN_MAX 512U

typedef struct lh_font_ttf_edge
{
    float x0;
    float y0;
    float x1;
    float y1;
} lh_font_ttf_edge_t;

typedef struct lh_font_ttf_comp
{
    lh_u16_t glyph_id;
    float m00;
    float m01;
    float m10;
    float m11;
    float tx;
    float ty;
} lh_font_ttf_comp_t;

const lh_byte_t *
lh_font_ttf_get_data(const lh_font_ttf_t *self)
{
    return self->data;
}

lh_void
lh_font_ttf_set_data(lh_font_ttf_t *self, const lh_byte_t *data)
{
    self->data = data;
}

lh_usize_t
lh_font_ttf_get_size(const lh_font_ttf_t *self)
{
    return self->size;
}

lh_void
lh_font_ttf_set_size(lh_font_ttf_t *self, lh_usize_t size)
{
    self->size = size;
}

lh_usize_t
lh_font_ttf_get_cmap_offset(const lh_font_ttf_t *self)
{
    return self->cmap_offset;
}

lh_void
lh_font_ttf_set_cmap_offset(lh_font_ttf_t *self, lh_usize_t cmap_offset)
{
    self->cmap_offset = cmap_offset;
}

lh_usize_t
lh_font_ttf_get_cmap_length(const lh_font_ttf_t *self)
{
    return self->cmap_length;
}

lh_void
lh_font_ttf_set_cmap_length(lh_font_ttf_t *self, lh_usize_t cmap_length)
{
    self->cmap_length = cmap_length;
}

lh_usize_t
lh_font_ttf_get_hmtx_offset(const lh_font_ttf_t *self)
{
    return self->hmtx_offset;
}

lh_void
lh_font_ttf_set_hmtx_offset(lh_font_ttf_t *self, lh_usize_t hmtx_offset)
{
    self->hmtx_offset = hmtx_offset;
}

lh_usize_t
lh_font_ttf_get_hmtx_length(const lh_font_ttf_t *self)
{
    return self->hmtx_length;
}

lh_void
lh_font_ttf_set_hmtx_length(lh_font_ttf_t *self, lh_usize_t hmtx_length)
{
    self->hmtx_length = hmtx_length;
}

lh_usize_t
lh_font_ttf_get_loca_offset(const lh_font_ttf_t *self)
{
    return self->loca_offset;
}

lh_void
lh_font_ttf_set_loca_offset(lh_font_ttf_t *self, lh_usize_t loca_offset)
{
    self->loca_offset = loca_offset;
}

lh_usize_t
lh_font_ttf_get_loca_length(const lh_font_ttf_t *self)
{
    return self->loca_length;
}

lh_void
lh_font_ttf_set_loca_length(lh_font_ttf_t *self, lh_usize_t loca_length)
{
    self->loca_length = loca_length;
}

lh_usize_t
lh_font_ttf_get_glyf_offset(const lh_font_ttf_t *self)
{
    return self->glyf_offset;
}

lh_void
lh_font_ttf_set_glyf_offset(lh_font_ttf_t *self, lh_usize_t glyf_offset)
{
    self->glyf_offset = glyf_offset;
}

lh_usize_t
lh_font_ttf_get_glyf_length(const lh_font_ttf_t *self)
{
    return self->glyf_length;
}

lh_void
lh_font_ttf_set_glyf_length(lh_font_ttf_t *self, lh_usize_t glyf_length)
{
    self->glyf_length = glyf_length;
}

lh_u16_t
lh_font_ttf_get_units_per_em(const lh_font_ttf_t *self)
{
    return self->units_per_em;
}

lh_void
lh_font_ttf_set_units_per_em(lh_font_ttf_t *self, lh_u16_t units_per_em)
{
    self->units_per_em = units_per_em;
}

lh_s16_t
lh_font_ttf_get_ascent(const lh_font_ttf_t *self)
{
    return self->ascent;
}

lh_void
lh_font_ttf_set_ascent(lh_font_ttf_t *self, lh_s16_t ascent)
{
    self->ascent = ascent;
}

lh_s16_t
lh_font_ttf_get_descent(const lh_font_ttf_t *self)
{
    return self->descent;
}

lh_void
lh_font_ttf_set_descent(lh_font_ttf_t *self, lh_s16_t descent)
{
    self->descent = descent;
}

lh_s16_t
lh_font_ttf_get_line_gap(const lh_font_ttf_t *self)
{
    return self->line_gap;
}

lh_void
lh_font_ttf_set_line_gap(lh_font_ttf_t *self, lh_s16_t line_gap)
{
    self->line_gap = line_gap;
}

lh_u16_t
lh_font_ttf_get_num_glyphs(const lh_font_ttf_t *self)
{
    return self->num_glyphs;
}

lh_void
lh_font_ttf_set_num_glyphs(lh_font_ttf_t *self, lh_u16_t num_glyphs)
{
    self->num_glyphs = num_glyphs;
}

lh_u16_t
lh_font_ttf_get_num_hmetrics(const lh_font_ttf_t *self)
{
    return self->num_hmetrics;
}

lh_void
lh_font_ttf_set_num_hmetrics(lh_font_ttf_t *self, lh_u16_t num_hmetrics)
{
    self->num_hmetrics = num_hmetrics;
}

lh_s16_t
lh_font_ttf_get_index_to_loc_format(const lh_font_ttf_t *self)
{
    return self->index_to_loc_format;
}

lh_void
lh_font_ttf_set_index_to_loc_format(lh_font_ttf_t *self, lh_s16_t index_to_loc_format)
{
    self->index_to_loc_format = index_to_loc_format;
}

lh_bool_t
lh_font_ttf_try_find_table(const lh_byte_t *data, lh_usize_t size, lh_u32_t tag,
                           lh_usize_t *out_offset, lh_usize_t *out_length)
{
    lh_return_if(lh_null_eq(data) || lh_null_eq(out_offset) || lh_null_eq(out_length),
                 lh_bool_false);
    lh_return_if(size < 12U, lh_bool_false);

    const lh_u32_t sfnt = LH_FONT_TTF_U32(data, 0U);
    if (sfnt != 0x00010000U && sfnt != LH_FONT_TTF_TAG('t', 'r', 'u', 'e'))
    {
        return lh_bool_false;
    }

    const lh_u16_t num_tables = LH_FONT_TTF_U16(data, 4U);
    if (size < 12U + lh_cast_static(lh_usize_t, num_tables) * 16U)
    {
        return lh_bool_false;
    }

    for (lh_u16_t i = 0U; i < num_tables; ++i)
    {
        const lh_usize_t rec = 12U + lh_cast_static(lh_usize_t, i) * 16U;
        if (LH_FONT_TTF_U32(data, rec) == tag)
        {
            const lh_usize_t off = LH_FONT_TTF_U32(data, rec + 8U);
            const lh_usize_t len = LH_FONT_TTF_U32(data, rec + 12U);
            if (off > size || len > size - off)
            {
                return lh_bool_false;
            }
            *out_offset = off;
            *out_length = len;
            return lh_bool_true;
        }
    }
    return lh_bool_false;
}

lh_bool_t
lh_font_ttf_try_init(lh_font_ttf_t *self, const lh_byte_t *data, lh_usize_t size)
{
    lh_return_if(lh_null_eq(self) || lh_null_eq(data), lh_bool_false);

    lh_usize_t head_off = 0U;
    lh_usize_t head_len = 0U;
    lh_usize_t maxp_off = 0U;
    lh_usize_t maxp_len = 0U;
    lh_usize_t hhea_off = 0U;
    lh_usize_t hhea_len = 0U;
    lh_usize_t hmtx_off = 0U;
    lh_usize_t hmtx_len = 0U;
    lh_usize_t loca_off = 0U;
    lh_usize_t loca_len = 0U;
    lh_usize_t glyf_off = 0U;
    lh_usize_t glyf_len = 0U;
    lh_usize_t cmap_off = 0U;
    lh_usize_t cmap_len = 0U;

    if (!lh_font_ttf_try_find_table(data, size, LH_FONT_TTF_TAG('h', 'e', 'a', 'd'), &head_off,
                                    &head_len) ||
        !lh_font_ttf_try_find_table(data, size, LH_FONT_TTF_TAG('m', 'a', 'x', 'p'), &maxp_off,
                                    &maxp_len) ||
        !lh_font_ttf_try_find_table(data, size, LH_FONT_TTF_TAG('h', 'h', 'e', 'a'), &hhea_off,
                                    &hhea_len) ||
        !lh_font_ttf_try_find_table(data, size, LH_FONT_TTF_TAG('h', 'm', 't', 'x'), &hmtx_off,
                                    &hmtx_len) ||
        !lh_font_ttf_try_find_table(data, size, LH_FONT_TTF_TAG('l', 'o', 'c', 'a'), &loca_off,
                                    &loca_len) ||
        !lh_font_ttf_try_find_table(data, size, LH_FONT_TTF_TAG('g', 'l', 'y', 'f'), &glyf_off,
                                    &glyf_len) ||
        !lh_font_ttf_try_find_table(data, size, LH_FONT_TTF_TAG('c', 'm', 'a', 'p'), &cmap_off,
                                    &cmap_len))
    {
        return lh_bool_false;
    }

    if (head_len < 54U || maxp_len < 6U || hhea_len < 36U)
    {
        return lh_bool_false;
    }

    const lh_u16_t units_per_em = LH_FONT_TTF_U16(data, head_off + 18U);
    const lh_s16_t loc_fmt = LH_FONT_TTF_S16(data, head_off + 50U);
    const lh_u16_t num_glyphs = LH_FONT_TTF_U16(data, maxp_off + 4U);
    const lh_s16_t ascent = LH_FONT_TTF_S16(data, hhea_off + 4U);
    const lh_s16_t descent = LH_FONT_TTF_S16(data, hhea_off + 6U);
    const lh_s16_t line_gap = LH_FONT_TTF_S16(data, hhea_off + 8U);
    const lh_u16_t num_hmetrics = LH_FONT_TTF_U16(data, hhea_off + 34U);

    if (units_per_em == 0U || num_glyphs == 0U || num_hmetrics == 0U ||
        (loc_fmt != 0 && loc_fmt != 1))
    {
        return lh_bool_false;
    }

    lh_font_ttf_set_data(self, data);
    lh_font_ttf_set_size(self, size);
    lh_font_ttf_set_cmap_offset(self, cmap_off);
    lh_font_ttf_set_cmap_length(self, cmap_len);
    lh_font_ttf_set_hmtx_offset(self, hmtx_off);
    lh_font_ttf_set_hmtx_length(self, hmtx_len);
    lh_font_ttf_set_loca_offset(self, loca_off);
    lh_font_ttf_set_loca_length(self, loca_len);
    lh_font_ttf_set_glyf_offset(self, glyf_off);
    lh_font_ttf_set_glyf_length(self, glyf_len);
    lh_font_ttf_set_units_per_em(self, units_per_em);
    lh_font_ttf_set_ascent(self, ascent);
    lh_font_ttf_set_descent(self, descent);
    lh_font_ttf_set_line_gap(self, line_gap);
    lh_font_ttf_set_num_glyphs(self, num_glyphs);
    lh_font_ttf_set_num_hmetrics(self, num_hmetrics);
    lh_font_ttf_set_index_to_loc_format(self, loc_fmt);
    return lh_bool_true;
}

lh_bool_t
lh_font_ttf_try_find_glyph(const lh_font_ttf_t *self, lh_u32_t code, lh_u16_t *out_glyph_id)
{
    lh_return_if(lh_null_eq(self) || lh_null_eq(out_glyph_id), lh_bool_false);

    const lh_byte_t *data = lh_font_ttf_get_data(self);
    const lh_usize_t cmap_off = lh_font_ttf_get_cmap_offset(self);
    const lh_usize_t cmap_len = lh_font_ttf_get_cmap_length(self);
    lh_return_if(lh_null_eq(data) || cmap_len < 4U, lh_bool_false);

    const lh_u16_t num_sub = LH_FONT_TTF_U16(data, cmap_off + 2U);
    lh_return_if(cmap_len < 4U + lh_cast_static(lh_usize_t, num_sub) * 8U, lh_bool_false);

    lh_usize_t best_sub = 0U;
    lh_u16_t best_fmt = 0U;
    int best_prio = -1;

    for (lh_u16_t i = 0U; i < num_sub; ++i)
    {
        const lh_usize_t rec = cmap_off + 4U + lh_cast_static(lh_usize_t, i) * 8U;
        const lh_u16_t pid = LH_FONT_TTF_U16(data, rec);
        const lh_u16_t eid = LH_FONT_TTF_U16(data, rec + 2U);
        const lh_usize_t rel = LH_FONT_TTF_U32(data, rec + 4U);
        if (rel + 2U > cmap_len)
        {
            continue;
        }
        const lh_usize_t sub = cmap_off + rel;
        const lh_u16_t fmt = LH_FONT_TTF_U16(data, sub);
        int prio = -1;
        if (pid == 3U && eid == 10U && fmt == 12U)
        {
            prio = 4;
        }
        else if (pid == 0U && fmt == 12U)
        {
            prio = 3;
        }
        else if (pid == 3U && eid == 1U && fmt == 4U)
        {
            prio = 2;
        }
        else if (pid == 0U && fmt == 4U)
        {
            prio = 1;
        }
        if (prio > best_prio)
        {
            best_prio = prio;
            best_sub = sub;
            best_fmt = fmt;
        }
    }

    if (best_prio < 0)
    {
        return lh_bool_false;
    }

    const lh_usize_t sub_avail = (cmap_off + cmap_len) - best_sub;
    if (best_fmt == 12U)
    {
        if (sub_avail < 16U)
        {
            return lh_bool_false;
        }
        const lh_u32_t ngroups = LH_FONT_TTF_U32(data, best_sub + 12U);
        if (sub_avail < 16U + lh_cast_static(lh_usize_t, ngroups) * 12U)
        {
            return lh_bool_false;
        }
        for (lh_u32_t g = 0U; g < ngroups; ++g)
        {
            const lh_usize_t rec = best_sub + 16U + lh_cast_static(lh_usize_t, g) * 12U;
            const lh_u32_t start = LH_FONT_TTF_U32(data, rec);
            const lh_u32_t end = LH_FONT_TTF_U32(data, rec + 4U);
            const lh_u32_t start_gid = LH_FONT_TTF_U32(data, rec + 8U);
            if (code >= start && code <= end)
            {
                const lh_u32_t gid = start_gid + (code - start);
                if (gid < lh_font_ttf_get_num_glyphs(self))
                {
                    *out_glyph_id = lh_cast_static(lh_u16_t, gid);
                    return lh_bool_true;
                }
                return lh_bool_false;
            }
        }
        return lh_bool_false;
    }

    if (best_fmt == 4U)
    {
        if (code > 0xFFFFU || sub_avail < 14U)
        {
            return lh_bool_false;
        }
        const lh_u16_t seg_count = LH_FONT_TTF_U16(data, best_sub + 6U) / 2U;
        const lh_usize_t end_off = best_sub + 14U;
        const lh_usize_t start_off = end_off + lh_cast_static(lh_usize_t, seg_count) * 2U + 2U;
        const lh_usize_t delta_off = start_off + lh_cast_static(lh_usize_t, seg_count) * 2U;
        const lh_usize_t range_off = delta_off + lh_cast_static(lh_usize_t, seg_count) * 2U;
        if (range_off + lh_cast_static(lh_usize_t, seg_count) * 2U > cmap_off + cmap_len)
        {
            return lh_bool_false;
        }

        for (lh_u16_t s = 0U; s < seg_count; ++s)
        {
            const lh_usize_t idx = lh_cast_static(lh_usize_t, s) * 2U;
            const lh_u16_t end_c = LH_FONT_TTF_U16(data, end_off + idx);
            const lh_u16_t start_c = LH_FONT_TTF_U16(data, start_off + idx);
            if (code >= start_c && code <= end_c)
            {
                const lh_u16_t roff = LH_FONT_TTF_U16(data, range_off + idx);
                const lh_s16_t delta = LH_FONT_TTF_S16(data, delta_off + idx);
                lh_u16_t gid = 0U;
                if (roff == 0U)
                {
                    gid = lh_cast_static(lh_u16_t, lh_cast_static(lh_s32_t, code) + delta);
                }
                else
                {
                    const lh_usize_t gaddr = range_off + idx + roff + (code - start_c) * 2U;
                    if (gaddr + 2U > cmap_off + cmap_len)
                    {
                        return lh_bool_false;
                    }
                    gid = LH_FONT_TTF_U16(data, gaddr);
                    if (gid != 0U)
                    {
                        gid = lh_cast_static(lh_u16_t, lh_cast_static(lh_s32_t, gid) + delta);
                    }
                }
                if (gid != 0U && gid < lh_font_ttf_get_num_glyphs(self))
                {
                    *out_glyph_id = gid;
                    return lh_bool_true;
                }
                return lh_bool_false;
            }
        }
    }

    return lh_bool_false;
}

lh_bool_t
lh_font_ttf_try_get_hmetrics(const lh_font_ttf_t *self, lh_u16_t glyph_id, lh_s16_t *out_advance,
                             lh_s16_t *out_lsb)
{
    lh_return_if(lh_null_eq(self) || lh_null_eq(out_advance) || lh_null_eq(out_lsb), lh_bool_false);

    const lh_byte_t *data = lh_font_ttf_get_data(self);
    const lh_u16_t num_glyphs = lh_font_ttf_get_num_glyphs(self);
    const lh_u16_t num_hm = lh_font_ttf_get_num_hmetrics(self);
    const lh_usize_t hmtx_off = lh_font_ttf_get_hmtx_offset(self);
    const lh_usize_t hmtx_len = lh_font_ttf_get_hmtx_length(self);

    lh_return_if(lh_null_eq(data) || glyph_id >= num_glyphs, lh_bool_false);

    if (glyph_id < num_hm)
    {
        const lh_usize_t rec = lh_cast_static(lh_usize_t, glyph_id) * 4U;
        if (rec + 4U > hmtx_len)
        {
            return lh_bool_false;
        }
        *out_advance = LH_FONT_TTF_S16(data, hmtx_off + rec);
        *out_lsb = LH_FONT_TTF_S16(data, hmtx_off + rec + 2U);
        return lh_bool_true;
    }

    const lh_usize_t last_rec = lh_cast_static(lh_usize_t, num_hm - 1U) * 4U;
    const lh_usize_t lsb_rec = lh_cast_static(lh_usize_t, num_hm) * 4U +
                               lh_cast_static(lh_usize_t, glyph_id - num_hm) * 2U;
    if (last_rec + 4U > hmtx_len || lsb_rec + 2U > hmtx_len)
    {
        return lh_bool_false;
    }
    *out_advance = LH_FONT_TTF_S16(data, hmtx_off + last_rec);
    *out_lsb = LH_FONT_TTF_S16(data, hmtx_off + lsb_rec);
    return lh_bool_true;
}

lh_bool_t
lh_font_ttf_try_rasterize_glyph(const lh_font_ttf_t *self, lh_u16_t glyph_id, lh_s32_t pixel_height,
                                lh_memory_arena_t *arena, lh_font_glyph_t *out_glyph,
                                lh_draw_mask_t *out_mask)
{
    lh_return_if(lh_null_eq(self) || lh_null_eq(arena) || lh_null_eq(out_glyph) ||
                     lh_null_eq(out_mask),
                 lh_bool_false);
    lh_return_if(pixel_height <= 0 || glyph_id >= lh_font_ttf_get_num_glyphs(self), lh_bool_false);

    lh_s16_t adv_units = 0;
    lh_s16_t lsb_units = 0;
    if (!lh_font_ttf_try_get_hmetrics(self, glyph_id, &adv_units, &lsb_units))
    {
        return lh_bool_false;
    }

    const float scale = lh_cast_static(float, pixel_height) /
                        lh_cast_static(float, lh_font_ttf_get_units_per_em(self));
    const float adv_f = lh_cast_static(float, adv_units) * scale;
    const lh_u16_t adv_px = lh_cast_static(lh_u16_t, (adv_f > 0.0f) ? (adv_f + 0.5f) : 0.0f);

    const lh_byte_t *data = lh_font_ttf_get_data(self);
    const lh_usize_t loca_off = lh_font_ttf_get_loca_offset(self);
    const lh_usize_t loca_len = lh_font_ttf_get_loca_length(self);
    const lh_usize_t glyf_off = lh_font_ttf_get_glyf_offset(self);
    const lh_usize_t glyf_len = lh_font_ttf_get_glyf_length(self);
    const lh_s16_t loc_fmt = lh_font_ttf_get_index_to_loc_format(self);

    lh_font_ttf_edge_t edges[LH_FONT_TTF_MAX_EDGES];
    lh_usize_t edge_count = 0U;

    lh_font_ttf_comp_t comp_stack[LH_FONT_TTF_MAX_COMP];
    lh_usize_t comp_sp = 0U;
    comp_stack[comp_sp].glyph_id = glyph_id;
    comp_stack[comp_sp].m00 = 1.0f;
    comp_stack[comp_sp].m01 = 0.0f;
    comp_stack[comp_sp].m10 = 0.0f;
    comp_stack[comp_sp].m11 = 1.0f;
    comp_stack[comp_sp].tx = 0.0f;
    comp_stack[comp_sp].ty = 0.0f;
    comp_sp = 1U;

    float px_pts[LH_FONT_TTF_MAX_PTS];
    float py_pts[LH_FONT_TTF_MAX_PTS];
    lh_byte_t flags_pts[LH_FONT_TTF_MAX_PTS];
    lh_u16_t end_pts[LH_FONT_TTF_MAX_ENDS];

    while (comp_sp > 0U)
    {
        --comp_sp;
        const lh_font_ttf_comp_t comp = comp_stack[comp_sp];
        if (comp.glyph_id >= lh_font_ttf_get_num_glyphs(self))
        {
            return lh_bool_false;
        }

        lh_usize_t g0 = 0U;
        lh_usize_t g1 = 0U;
        if (loc_fmt == 0)
        {
            const lh_usize_t lidx = lh_cast_static(lh_usize_t, comp.glyph_id) * 2U;
            if (lidx + 4U > loca_len)
            {
                return lh_bool_false;
            }
            g0 = lh_cast_static(lh_usize_t, LH_FONT_TTF_U16(data, loca_off + lidx)) * 2U;
            g1 = lh_cast_static(lh_usize_t, LH_FONT_TTF_U16(data, loca_off + lidx + 2U)) * 2U;
        }
        else
        {
            const lh_usize_t lidx = lh_cast_static(lh_usize_t, comp.glyph_id) * 4U;
            if (lidx + 8U > loca_len)
            {
                return lh_bool_false;
            }
            g0 = LH_FONT_TTF_U32(data, loca_off + lidx);
            g1 = LH_FONT_TTF_U32(data, loca_off + lidx + 4U);
        }

        if (g1 <= g0)
        {
            continue;
        }
        if (g1 > glyf_len || (g1 - g0) < 10U)
        {
            return lh_bool_false;
        }

        const lh_usize_t goff = glyf_off + g0;
        const lh_usize_t gend = glyf_off + g1;
        const lh_s16_t num_contours = LH_FONT_TTF_S16(data, goff);

        if (num_contours < 0)
        {
            lh_usize_t p = goff + 10U;
            lh_u16_t cflags = 0x0020U;
            while ((cflags & 0x0020U) != 0U)
            {
                if (p + 4U > gend || comp_sp >= LH_FONT_TTF_MAX_COMP)
                {
                    return lh_bool_false;
                }
                cflags = LH_FONT_TTF_U16(data, p);
                const lh_u16_t sub_gid = LH_FONT_TTF_U16(data, p + 2U);
                p += 4U;

                float dx = 0.0f;
                float dy = 0.0f;
                if ((cflags & 0x0001U) != 0U)
                {
                    if (p + 4U > gend)
                    {
                        return lh_bool_false;
                    }
                    dx = lh_cast_static(float, LH_FONT_TTF_S16(data, p));
                    dy = lh_cast_static(float, LH_FONT_TTF_S16(data, p + 2U));
                    p += 4U;
                }
                else
                {
                    if (p + 2U > gend)
                    {
                        return lh_bool_false;
                    }
                    dx = lh_cast_static(float, lh_cast_static(lh_s8_t, data[p]));
                    dy = lh_cast_static(float, lh_cast_static(lh_s8_t, data[p + 1U]));
                    p += 2U;
                }

                float a = 1.0f;
                float b = 0.0f;
                float c = 0.0f;
                float d = 1.0f;
                if ((cflags & 0x0008U) != 0U)
                {
                    if (p + 2U > gend)
                    {
                        return lh_bool_false;
                    }
                    a = lh_cast_static(float, LH_FONT_TTF_S16(data, p)) / 16384.0f;
                    d = a;
                    p += 2U;
                }
                else if ((cflags & 0x0040U) != 0U)
                {
                    if (p + 4U > gend)
                    {
                        return lh_bool_false;
                    }
                    a = lh_cast_static(float, LH_FONT_TTF_S16(data, p)) / 16384.0f;
                    d = lh_cast_static(float, LH_FONT_TTF_S16(data, p + 2U)) / 16384.0f;
                    p += 4U;
                }
                else if ((cflags & 0x0080U) != 0U)
                {
                    if (p + 8U > gend)
                    {
                        return lh_bool_false;
                    }
                    a = lh_cast_static(float, LH_FONT_TTF_S16(data, p)) / 16384.0f;
                    b = lh_cast_static(float, LH_FONT_TTF_S16(data, p + 2U)) / 16384.0f;
                    c = lh_cast_static(float, LH_FONT_TTF_S16(data, p + 4U)) / 16384.0f;
                    d = lh_cast_static(float, LH_FONT_TTF_S16(data, p + 6U)) / 16384.0f;
                    p += 8U;
                }

                comp_stack[comp_sp].glyph_id = sub_gid;
                comp_stack[comp_sp].m00 = comp.m00 * a + comp.m01 * c;
                comp_stack[comp_sp].m01 = comp.m00 * b + comp.m01 * d;
                comp_stack[comp_sp].m10 = comp.m10 * a + comp.m11 * c;
                comp_stack[comp_sp].m11 = comp.m10 * b + comp.m11 * d;
                comp_stack[comp_sp].tx = comp.tx + comp.m00 * dx + comp.m01 * dy;
                comp_stack[comp_sp].ty = comp.ty + comp.m10 * dx + comp.m11 * dy;
                ++comp_sp;
            }
            continue;
        }

        if (num_contours == 0 || lh_cast_static(lh_usize_t, num_contours) > LH_FONT_TTF_MAX_ENDS)
        {
            continue;
        }

        const lh_usize_t nc = lh_cast_static(lh_usize_t, num_contours);
        lh_usize_t p = goff + 10U;
        if (p + nc * 2U + 2U > gend)
        {
            return lh_bool_false;
        }

        for (lh_usize_t i = 0U; i < nc; ++i)
        {
            end_pts[i] = LH_FONT_TTF_U16(data, p);
            p += 2U;
        }

        const lh_usize_t num_pts = lh_cast_static(lh_usize_t, end_pts[nc - 1U]) + 1U;
        if (num_pts > LH_FONT_TTF_MAX_PTS)
        {
            return lh_bool_false;
        }

        const lh_u16_t inst_len = LH_FONT_TTF_U16(data, p);
        p += 2U + lh_cast_static(lh_usize_t, inst_len);
        if (p > gend)
        {
            return lh_bool_false;
        }

        for (lh_usize_t i = 0U; i < num_pts;)
        {
            if (p >= gend)
            {
                return lh_bool_false;
            }
            const lh_byte_t f = data[p++];
            flags_pts[i++] = f;
            if ((f & 0x08U) != 0U)
            {
                if (p >= gend)
                {
                    return lh_bool_false;
                }
                const lh_byte_t rep = data[p++];
                if (i + rep > num_pts)
                {
                    return lh_bool_false;
                }
                for (lh_byte_t r = 0U; r < rep; ++r)
                {
                    flags_pts[i++] = f;
                }
            }
        }

        lh_s32_t x_cur = 0;
        for (lh_usize_t i = 0U; i < num_pts; ++i)
        {
            const lh_byte_t f = flags_pts[i];
            if ((f & 0x02U) != 0U)
            {
                if (p >= gend)
                {
                    return lh_bool_false;
                }
                const lh_s32_t dx = lh_cast_static(lh_s32_t, data[p++]);
                x_cur += ((f & 0x10U) != 0U) ? dx : -dx;
            }
            else if ((f & 0x10U) == 0U)
            {
                if (p + 2U > gend)
                {
                    return lh_bool_false;
                }
                x_cur += LH_FONT_TTF_S16(data, p);
                p += 2U;
            }
            px_pts[i] = lh_cast_static(float, x_cur);
        }

        lh_s32_t y_cur = 0;
        for (lh_usize_t i = 0U; i < num_pts; ++i)
        {
            const lh_byte_t f = flags_pts[i];
            if ((f & 0x04U) != 0U)
            {
                if (p >= gend)
                {
                    return lh_bool_false;
                }
                const lh_s32_t dy = lh_cast_static(lh_s32_t, data[p++]);
                y_cur += ((f & 0x20U) != 0U) ? dy : -dy;
            }
            else if ((f & 0x20U) == 0U)
            {
                if (p + 2U > gend)
                {
                    return lh_bool_false;
                }
                y_cur += LH_FONT_TTF_S16(data, p);
                p += 2U;
            }
            const float raw_x = px_pts[i];
            const float raw_y = lh_cast_static(float, y_cur);
            px_pts[i] = (comp.m00 * raw_x + comp.m01 * raw_y + comp.tx) * scale;
            py_pts[i] = -(comp.m10 * raw_x + comp.m11 * raw_y + comp.ty) * scale;
        }

        lh_usize_t c_start = 0U;
        for (lh_usize_t c = 0U; c < nc; ++c)
        {
            const lh_usize_t c_end = lh_cast_static(lh_usize_t, end_pts[c]);
            if (c_end >= num_pts || c_end < c_start)
            {
                return lh_bool_false;
            }
            const lh_usize_t c_len = c_end - c_start + 1U;
            if (c_len < 2U)
            {
                c_start = c_end + 1U;
                continue;
            }

            const lh_usize_t i0 = c_start;
            const lh_usize_t ilast = c_end;
            float sx = 0.0f;
            float sy = 0.0f;
            lh_usize_t idx = 0U;
            lh_bool_t was_off = lh_bool_false;
            float cx = 0.0f;
            float cy = 0.0f;

            if ((flags_pts[i0] & 0x01U) != 0U)
            {
                sx = px_pts[i0];
                sy = py_pts[i0];
                idx = 1U;
            }
            else if ((flags_pts[ilast] & 0x01U) != 0U)
            {
                sx = px_pts[ilast];
                sy = py_pts[ilast];
                idx = 0U;
            }
            else
            {
                sx = 0.5f * (px_pts[ilast] + px_pts[i0]);
                sy = 0.5f * (py_pts[ilast] + py_pts[i0]);
                idx = 0U;
            }

            float cur_x = sx;
            float cur_y = sy;

            for (lh_usize_t step = 0U; step <= c_len; ++step)
            {
                const lh_usize_t pt_idx = c_start + ((idx + step) % c_len);
                const lh_bool_t on = (flags_pts[pt_idx] & 0x01U) != 0U;
                const float nx = px_pts[pt_idx];
                const float ny = py_pts[pt_idx];

                if (step == c_len && !was_off)
                {
                    if (cur_x != sx || cur_y != sy)
                    {
                        if (edge_count >= LH_FONT_TTF_MAX_EDGES)
                        {
                            return lh_bool_false;
                        }
                        edges[edge_count].x0 = cur_x;
                        edges[edge_count].y0 = cur_y;
                        edges[edge_count].x1 = sx;
                        edges[edge_count].y1 = sy;
                        ++edge_count;
                    }
                    break;
                }

                if (on)
                {
                    if (was_off)
                    {
                        const int segs = 6;
                        float px0 = cur_x;
                        float py0 = cur_y;
                        for (int k = 1; k <= segs; ++k)
                        {
                            const float t = lh_cast_static(float, k) / lh_cast_static(float, segs);
                            const float u = 1.0f - t;
                            const float qx = u * u * cur_x + 2.0f * u * t * cx + t * t * nx;
                            const float qy = u * u * cur_y + 2.0f * u * t * cy + t * t * ny;
                            if (edge_count >= LH_FONT_TTF_MAX_EDGES)
                            {
                                return lh_bool_false;
                            }
                            edges[edge_count].x0 = px0;
                            edges[edge_count].y0 = py0;
                            edges[edge_count].x1 = qx;
                            edges[edge_count].y1 = qy;
                            ++edge_count;
                            px0 = qx;
                            py0 = qy;
                        }
                        was_off = lh_bool_false;
                    }
                    else
                    {
                        if (edge_count >= LH_FONT_TTF_MAX_EDGES)
                        {
                            return lh_bool_false;
                        }
                        edges[edge_count].x0 = cur_x;
                        edges[edge_count].y0 = cur_y;
                        edges[edge_count].x1 = nx;
                        edges[edge_count].y1 = ny;
                        ++edge_count;
                    }
                    cur_x = nx;
                    cur_y = ny;
                }
                else
                {
                    if (was_off)
                    {
                        const float mx = 0.5f * (cx + nx);
                        const float my = 0.5f * (cy + ny);
                        const int segs = 6;
                        float px0 = cur_x;
                        float py0 = cur_y;
                        for (int k = 1; k <= segs; ++k)
                        {
                            const float t = lh_cast_static(float, k) / lh_cast_static(float, segs);
                            const float u = 1.0f - t;
                            const float qx = u * u * cur_x + 2.0f * u * t * cx + t * t * mx;
                            const float qy = u * u * cur_y + 2.0f * u * t * cy + t * t * my;
                            if (edge_count >= LH_FONT_TTF_MAX_EDGES)
                            {
                                return lh_bool_false;
                            }
                            edges[edge_count].x0 = px0;
                            edges[edge_count].y0 = py0;
                            edges[edge_count].x1 = qx;
                            edges[edge_count].y1 = qy;
                            ++edge_count;
                            px0 = qx;
                            py0 = qy;
                        }
                        cur_x = mx;
                        cur_y = my;
                    }
                    cx = nx;
                    cy = ny;
                    was_off = lh_bool_true;
                }
            }

            c_start = c_end + 1U;
        }
    }

    if (edge_count == 0U)
    {
        lh_font_glyph_init(out_glyph, 0, 0, adv_px);
        lh_draw_mask_init(out_mask, lh_null, 0U, 0U, 0U);
        return lh_bool_true;
    }

    float min_x = edges[0].x0;
    float max_x = edges[0].x0;
    float min_y = edges[0].y0;
    float max_y = edges[0].y0;
    for (lh_usize_t i = 0U; i < edge_count; ++i)
    {
        min_x = lh_math_min(min_x, lh_math_min(edges[i].x0, edges[i].x1));
        max_x = lh_math_max(max_x, lh_math_max(edges[i].x0, edges[i].x1));
        min_y = lh_math_min(min_y, lh_math_min(edges[i].y0, edges[i].y1));
        max_y = lh_math_max(max_y, lh_math_max(edges[i].y0, edges[i].y1));
    }

    lh_s32_t ix0 = lh_cast_static(lh_s32_t, min_x);
    if (min_x < lh_cast_static(float, ix0))
    {
        --ix0;
    }
    lh_s32_t iy0 = lh_cast_static(lh_s32_t, min_y);
    if (min_y < lh_cast_static(float, iy0))
    {
        --iy0;
    }
    lh_s32_t ix1 = lh_cast_static(lh_s32_t, max_x);
    if (max_x > lh_cast_static(float, ix1))
    {
        ++ix1;
    }
    lh_s32_t iy1 = lh_cast_static(lh_s32_t, max_y);
    if (max_y > lh_cast_static(float, iy1))
    {
        ++iy1;
    }

    if (ix1 <= ix0 || iy1 <= iy0)
    {
        lh_font_glyph_init(out_glyph, 0, 0, adv_px);
        lh_draw_mask_init(out_mask, lh_null, 0U, 0U, 0U);
        return lh_bool_true;
    }

    const lh_u32_t w = lh_cast_static(lh_u32_t, ix1 - ix0);
    const lh_u32_t h = lh_cast_static(lh_u32_t, iy1 - iy0);
    lh_return_if(w > LH_FONT_TTF_SCAN_MAX, lh_bool_false);

    lh_byte_t *pixels = lh_ptr_rcast(
        lh_byte_t, lh_memory_arena_try_alloc(arena, lh_cast_static(lh_usize_t, w) * h));
    lh_return_if(lh_null_eq(pixels), lh_bool_false);

    float scan[LH_FONT_TTF_SCAN_MAX + 1U];
    for (lh_u32_t y = 0U; y < h; ++y)
    {
        const float ry0 = lh_cast_static(float, iy0 + lh_cast_static(lh_s32_t, y));
        const float ry1 = ry0 + 1.0f;
        for (lh_u32_t x = 0U; x <= w; ++x)
        {
            scan[x] = 0.0f;
        }

        for (lh_usize_t i = 0U; i < edge_count; ++i)
        {
            float ex0 = edges[i].x0 - lh_cast_static(float, ix0);
            float ey0 = edges[i].y0;
            float ex1 = edges[i].x1 - lh_cast_static(float, ix0);
            float ey1 = edges[i].y1;
            if (ey0 == ey1)
            {
                continue;
            }
            float dir = 1.0f;
            if (ey0 > ey1)
            {
                float tx = ex0;
                float ty = ey0;
                ex0 = ex1;
                ey0 = ey1;
                ex1 = tx;
                ey1 = ty;
                dir = -1.0f;
            }
            if (ey1 <= ry0 || ey0 >= ry1)
            {
                continue;
            }
            const float inv_dy = 1.0f / (ey1 - ey0);
            const float sy0 = (ey0 < ry0) ? ry0 : ey0;
            const float sy1 = (ey1 > ry1) ? ry1 : ey1;
            const float sx0 = ex0 + (ex1 - ex0) * ((sy0 - ey0) * inv_dy);
            const float sx1 = ex0 + (ex1 - ex0) * ((sy1 - ey0) * inv_dy);
            const float dy = sy1 - sy0;
            const float xm = 0.5f * (sx0 + sx1);
            lh_s32_t col = lh_cast_static(lh_s32_t, xm);
            if (xm < lh_cast_static(float, col))
            {
                --col;
            }
            if (col < 0)
            {
                scan[0] += dir * dy;
            }
            else if (lh_cast_static(lh_u32_t, col) < w)
            {
                const float fx = xm - lh_cast_static(float, col);
                const lh_u32_t ucol = lh_cast_static(lh_u32_t, col);
                scan[ucol] += dir * dy * (1.0f - fx);
                scan[ucol + 1U] += dir * dy * fx;
            }
        }

        float sum = 0.0f;
        lh_byte_t *dst_row = pixels + lh_cast_static(lh_usize_t, y) * w;
        for (lh_u32_t x = 0U; x < w; ++x)
        {
            sum += scan[x];
            float cov = (sum < 0.0f) ? -sum : sum;
            if (cov > 1.0f)
            {
                cov = 1.0f;
            }
            dst_row[x] = lh_cast_static(lh_byte_t, cov * 255.0f + 0.5f);
        }
    }

    lh_font_glyph_init(out_glyph, lh_cast_static(lh_s16_t, ix0), lh_cast_static(lh_s16_t, iy0),
                       adv_px);
    lh_draw_mask_init(out_mask, pixels, w, h, w);
    return lh_bool_true;
}

lh_bool_t
lh_font_ttf_try_build_font(const lh_font_ttf_t *self, lh_s32_t pixel_height,
                           const lh_font_range_t *ranges, lh_usize_t range_count,
                           lh_memory_arena_t *arena, lh_font_t *out_font)
{
    lh_return_if(lh_null_eq(self) || lh_null_eq(ranges) || lh_null_eq(arena) ||
                     lh_null_eq(out_font),
                 lh_bool_false);
    lh_return_if(pixel_height <= 0 || range_count == 0U, lh_bool_false);

    lh_usize_t total_glyphs = 0U;
    for (lh_usize_t i = 0U; i < range_count; ++i)
    {
        const lh_u32_t len = lh_font_range_get_length(ranges + i);
        lh_return_if(len == 0U, lh_bool_false);
        total_glyphs += lh_cast_static(lh_usize_t, len);
    }
    lh_return_if(total_glyphs > 0xFFFFU, lh_bool_false);

    lh_font_range_t *out_ranges = lh_ptr_rcast(
        lh_font_range_t, lh_memory_arena_try_alloc(arena, range_count * sizeof(lh_font_range_t)));
    lh_font_glyph_t *out_glyphs = lh_ptr_rcast(
        lh_font_glyph_t, lh_memory_arena_try_alloc(arena, total_glyphs * sizeof(lh_font_glyph_t)));
    lh_draw_mask_t *out_masks = lh_ptr_rcast(
        lh_draw_mask_t, lh_memory_arena_try_alloc(arena, total_glyphs * sizeof(lh_draw_mask_t)));
    lh_return_if(lh_null_eq(out_ranges) || lh_null_eq(out_glyphs) || lh_null_eq(out_masks),
                 lh_bool_false);

    lh_u32_t base = 0U;
    for (lh_usize_t i = 0U; i < range_count; ++i)
    {
        const lh_u32_t first = lh_font_range_get_first(ranges + i);
        const lh_u32_t len = lh_font_range_get_length(ranges + i);
        lh_font_range_init(out_ranges + i, first, len, base);
        for (lh_u32_t k = 0U; k < len; ++k)
        {
            lh_u16_t gid = 0U;
            (void)lh_font_ttf_try_find_glyph(self, first + k, &gid);
            if (!lh_font_ttf_try_rasterize_glyph(self, gid, pixel_height, arena,
                                                 out_glyphs + base + k, out_masks + base + k))
            {
                return lh_bool_false;
            }
        }
        base += len;
    }

    lh_return_if(!lh_font_ranges_are_valid(out_ranges, range_count), lh_bool_false);

    const float scale = lh_cast_static(float, pixel_height) /
                        lh_cast_static(float, lh_font_ttf_get_units_per_em(self));
    const lh_s32_t ascent = lh_cast_static(
        lh_s32_t, lh_cast_static(float, lh_font_ttf_get_ascent(self)) * scale + 0.5f);
    const lh_s32_t descent = lh_cast_static(
        lh_s32_t, lh_cast_static(float, lh_font_ttf_get_descent(self)) * scale - 0.5f);
    const lh_s32_t gap = lh_cast_static(
        lh_s32_t, lh_cast_static(float, lh_font_ttf_get_line_gap(self)) * scale + 0.5f);
    lh_s32_t line_height = ascent - descent + gap;
    if (line_height < pixel_height)
    {
        line_height = pixel_height;
    }

    lh_s32_t cap_height = (ascent * 7) / 10;
    lh_font_glyph_t cap_g;
    lh_draw_mask_t cap_m;
    lh_u16_t cap_gid = 0U;
    if (lh_font_ttf_try_find_glyph(self, lh_cast_static(lh_u32_t, 'H'), &cap_gid) &&
        lh_font_ttf_try_rasterize_glyph(self, cap_gid, pixel_height, arena, &cap_g, &cap_m))
    {
        const lh_s16_t top = lh_font_glyph_get_top(&cap_g);
        if (top < 0)
        {
            cap_height = -lh_cast_static(lh_s32_t, top);
        }
    }

    lh_font_init(out_font, out_ranges, range_count, out_glyphs, out_masks, total_glyphs, ascent,
                 line_height, cap_height);
    return lh_bool_true;
}
