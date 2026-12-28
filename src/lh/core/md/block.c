/**
 * @file block.c
 * @brief Implementation of `lh/core/md/block.h`.
 */

#include <lh/core/md/block.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/char/digit.h>
#include <lh/core/char/map.h>
#include <lh/core/util/addr.h>
#include <lh/core/util/return.h>

lh_md_block_kind_t
lh_md_block_get_kind(const lh_md_block_t *self)
{
    lh_assert_runtime_ref(self);
    return self->kind;
}

lh_usize_t
lh_md_block_get_start(const lh_md_block_t *self)
{
    lh_assert_runtime_ref(self);
    return self->start;
}

lh_usize_t
lh_md_block_get_end(const lh_md_block_t *self)
{
    lh_assert_runtime_ref(self);
    return self->end;
}

lh_str_view_t
lh_md_block_get_content(const lh_md_block_t *self)
{
    lh_assert_runtime_ref(self);
    return self->content;
}

lh_str_view_t
lh_md_block_get_info(const lh_md_block_t *self)
{
    lh_assert_runtime_ref(self);
    return self->info;
}

lh_u8_t
lh_md_block_get_level(const lh_md_block_t *self)
{
    lh_assert_runtime_ref(self);
    return self->level;
}

lh_bool_t
lh_md_block_is_ordered(const lh_md_block_t *self)
{
    lh_assert_runtime_ref(self);
    return self->ordered;
}

lh_void
lh_md_block_line_bounds(const lh_str_cptr data, lh_usize_t size, lh_usize_t offset,
                        lh_usize_t *out_line_end, lh_usize_t *out_next_offset)
{
    lh_usize_t pos = offset;

    while (pos < size && data[pos] != lh_char_map_lf && data[pos] != lh_char_map_cr)
    {
        ++pos;
    }
    *out_line_end = pos;
    if (pos < size && data[pos] == lh_char_map_cr)
    {
        ++pos;
    }
    if (pos < size && data[pos] == lh_char_map_lf)
    {
        ++pos;
    }
    *out_next_offset = pos;
}

lh_bool_t
lh_md_block_is_blank_line(const lh_str_cptr data, lh_usize_t start, lh_usize_t end)
{
    for (lh_usize_t i = start; i < end; ++i)
    {
        if (data[i] != lh_char_map_space && data[i] != lh_char_map_ht)
        {
            return lh_bool_false;
        }
    }
    return lh_bool_true;
}

lh_bool_t
lh_md_block_is_thematic_break(const lh_str_cptr data, lh_usize_t start, lh_usize_t end)
{
    lh_usize_t i = start;

    while (i < end && (data[i] == lh_char_map_space || data[i] == lh_char_map_ht))
    {
        ++i;
    }
    lh_return_if(i >= end, lh_bool_false);

    const lh_char_t marker = data[i];

    if (marker != lh_char_map_minus && marker != lh_char_map_asterisk &&
        marker != lh_char_map_underscore)
    {
        return lh_bool_false;
    }

    lh_usize_t count = 0U;

    for (; i < end; ++i)
    {
        if (data[i] == marker)
        {
            ++count;
        }
        else if (data[i] != lh_char_map_space && data[i] != lh_char_map_ht)
        {
            return lh_bool_false;
        }
    }
    return count >= 3U ? lh_bool_true : lh_bool_false;
}

lh_bool_t
lh_md_block_is_heading(const lh_str_cptr data, lh_usize_t start, lh_usize_t end,
                       lh_u8_t *out_level, lh_usize_t *out_content_start,
                       lh_usize_t *out_content_end)
{
    lh_usize_t i = start;

    while (i < end && data[i] == lh_char_map_space && (i - start) < 3U)
    {
        ++i;
    }

    lh_u8_t level = 0U;

    while (i < end && data[i] == lh_char_map_hash && level < 7U)
    {
        ++level;
        ++i;
    }
    if (level == 0U || level > 6U)
    {
        return lh_bool_false;
    }
    if (i < end && data[i] != lh_char_map_space && data[i] != lh_char_map_ht)
    {
        return lh_bool_false;
    }
    while (i < end && (data[i] == lh_char_map_space || data[i] == lh_char_map_ht))
    {
        ++i;
    }

    lh_usize_t cend = end;

    while (cend > i && (data[cend - 1U] == lh_char_map_space || data[cend - 1U] == lh_char_map_ht))
    {
        --cend;
    }
    *out_level = level;
    *out_content_start = i;
    *out_content_end = cend;
    return lh_bool_true;
}

lh_bool_t
lh_md_block_is_fence(const lh_str_cptr data, lh_usize_t start, lh_usize_t end,
                     lh_char_t *out_char, lh_usize_t *out_len, lh_usize_t *out_info_start,
                     lh_usize_t *out_info_end)
{
    lh_usize_t i = start;

    while (i < end && data[i] == lh_char_map_space && (i - start) < 3U)
    {
        ++i;
    }
    lh_return_if(i >= end, lh_bool_false);

    const lh_char_t ch = data[i];

    if (ch != lh_char_map_grave && ch != lh_char_map_tilde)
    {
        return lh_bool_false;
    }

    lh_usize_t flen = 0U;

    while (i < end && data[i] == ch)
    {
        ++flen;
        ++i;
    }
    lh_return_if(flen < 3U, lh_bool_false);

    while (i < end && (data[i] == lh_char_map_space || data[i] == lh_char_map_ht))
    {
        ++i;
    }

    lh_usize_t iend = end;

    while (iend > i && (data[iend - 1U] == lh_char_map_space || data[iend - 1U] == lh_char_map_ht))
    {
        --iend;
    }
    *out_char = ch;
    *out_len = flen;
    *out_info_start = i;
    *out_info_end = iend;
    return lh_bool_true;
}

lh_bool_t
lh_md_block_is_list_item(const lh_str_cptr data, lh_usize_t start, lh_usize_t end,
                         lh_bool_t *out_ordered, lh_usize_t *out_content_start)
{
    lh_usize_t i = start;

    while (i < end && data[i] == lh_char_map_space && (i - start) < 3U)
    {
        ++i;
    }
    lh_return_if(i >= end, lh_bool_false);

    if (data[i] == lh_char_map_minus || data[i] == lh_char_map_asterisk ||
        data[i] == lh_char_map_plus)
    {
        ++i;
        if (i < end && (data[i] == lh_char_map_space || data[i] == lh_char_map_ht))
        {
            while (i < end && (data[i] == lh_char_map_space || data[i] == lh_char_map_ht))
            {
                ++i;
            }
            *out_ordered = lh_bool_false;
            *out_content_start = i;
            return lh_bool_true;
        }
        return lh_bool_false;
    }

    lh_usize_t digits = 0U;

    while (i < end && lh_char_is_digit(data[i]) && digits < 9U)
    {
        ++digits;
        ++i;
    }
    if (digits > 0U && i + 1U < end &&
        (data[i] == lh_char_map_period || data[i] == lh_char_map_rparen) &&
        (data[i + 1U] == lh_char_map_space || data[i + 1U] == lh_char_map_ht))
    {
        i += 2U;
        while (i < end && (data[i] == lh_char_map_space || data[i] == lh_char_map_ht))
        {
            ++i;
        }
        *out_ordered = lh_bool_true;
        *out_content_start = i;
        return lh_bool_true;
    }
    return lh_bool_false;
}

lh_bool_t
lh_md_block_is_blockquote(const lh_str_cptr data, lh_usize_t start, lh_usize_t end,
                          lh_usize_t *out_content_start)
{
    lh_usize_t i = start;

    while (i < end && data[i] == lh_char_map_space && (i - start) < 3U)
    {
        ++i;
    }
    if (i < end && data[i] == lh_char_map_greater)
    {
        ++i;
        if (i < end && (data[i] == lh_char_map_space || data[i] == lh_char_map_ht))
        {
            ++i;
        }
        *out_content_start = i;
        return lh_bool_true;
    }
    return lh_bool_false;
}

lh_bool_t
lh_md_block_starts_new(const lh_str_cptr data, lh_usize_t start, lh_usize_t end)
{
    lh_u8_t level = 0U;
    lh_usize_t cstart = 0U;
    lh_usize_t cend = 0U;
    lh_char_t fch = lh_char_map_nul;
    lh_usize_t flen = 0U;
    lh_bool_t ordered = lh_bool_false;

    if (lh_md_block_is_heading(data, start, end, lh_addr_of(level), lh_addr_of(cstart),
                               lh_addr_of(cend)))
    {
        return lh_bool_true;
    }
    if (lh_md_block_is_thematic_break(data, start, end))
    {
        return lh_bool_true;
    }
    if (lh_md_block_is_fence(data, start, end, lh_addr_of(fch), lh_addr_of(flen),
                             lh_addr_of(cstart), lh_addr_of(cend)))
    {
        return lh_bool_true;
    }
    if (lh_md_block_is_blockquote(data, start, end, lh_addr_of(cstart)))
    {
        return lh_bool_true;
    }
    if (lh_md_block_is_list_item(data, start, end, lh_addr_of(ordered), lh_addr_of(cstart)))
    {
        return lh_bool_true;
    }
    return lh_bool_false;
}

lh_bool_t
lh_md_block_next(lh_str_view_t source, lh_usize_t *offset, lh_md_block_t *out_block)
{
    lh_assert_runtime_ref(offset);
    lh_assert_runtime_ref(out_block);

    const lh_str_cptr data = lh_str_view_get_data(lh_addr_of(source));
    const lh_usize_t size = lh_str_view_get_size(lh_addr_of(source));
    lh_usize_t pos = *offset;
    lh_usize_t line_end = 0U;
    lh_usize_t next = 0U;

    while (pos < size)
    {
        lh_md_block_line_bounds(data, size, pos, lh_addr_of(line_end), lh_addr_of(next));
        if (!lh_md_block_is_blank_line(data, pos, line_end))
        {
            break;
        }
        pos = next;
    }

    if (pos >= size || lh_null_eq(data))
    {
        *offset = size;
        out_block->kind = lh_md_block_kind_none;
        out_block->start = size;
        out_block->end = size;
        lh_str_view_init_empty(lh_addr_of(out_block->content));
        lh_str_view_init_empty(lh_addr_of(out_block->info));
        out_block->level = 0U;
        out_block->ordered = lh_bool_false;
        return lh_bool_false;
    }

    out_block->start = pos;
    lh_str_view_init_empty(lh_addr_of(out_block->info));
    out_block->level = 0U;
    out_block->ordered = lh_bool_false;

    lh_u8_t level = 0U;
    lh_usize_t cstart = 0U;
    lh_usize_t cend = 0U;

    if (lh_md_block_is_heading(data, pos, line_end, lh_addr_of(level), lh_addr_of(cstart),
                               lh_addr_of(cend)))
    {
        out_block->kind = lh_md_block_kind_heading;
        out_block->end = line_end;
        out_block->level = level;
        lh_str_view_init_by_size(lh_addr_of(out_block->content), data + cstart, cend - cstart);
        *offset = next;
        return lh_bool_true;
    }

    lh_char_t fence_ch = lh_char_map_nul;
    lh_usize_t fence_len = 0U;
    lh_usize_t info_start = 0U;
    lh_usize_t info_end = 0U;

    if (lh_md_block_is_fence(data, pos, line_end, lh_addr_of(fence_ch), lh_addr_of(fence_len),
                             lh_addr_of(info_start), lh_addr_of(info_end)))
    {
        const lh_usize_t body_start = next;
        lh_usize_t body_end = next;
        lh_usize_t scan = next;
        lh_usize_t block_end = line_end;

        while (scan < size)
        {
            lh_usize_t le = 0U;
            lh_usize_t nx = 0U;
            lh_char_t c2 = lh_char_map_nul;
            lh_usize_t l2 = 0U;
            lh_usize_t i2s = 0U;
            lh_usize_t i2e = 0U;

            lh_md_block_line_bounds(data, size, scan, lh_addr_of(le), lh_addr_of(nx));
            if (lh_md_block_is_fence(data, scan, le, lh_addr_of(c2), lh_addr_of(l2),
                                     lh_addr_of(i2s), lh_addr_of(i2e)) &&
                c2 == fence_ch && l2 >= fence_len && i2s == i2e)
            {
                body_end = scan;
                block_end = le;
                scan = nx;
                break;
            }
            body_end = le;
            block_end = le;
            scan = nx;
        }
        out_block->kind = lh_md_block_kind_code_fence;
        out_block->end = block_end;
        lh_str_view_init_by_size(lh_addr_of(out_block->info), data + info_start,
                                 info_end - info_start);
        if (body_end > body_start)
        {
            lh_str_view_init_by_size(lh_addr_of(out_block->content), data + body_start,
                                     body_end - body_start);
        }
        else
        {
            lh_str_view_init_empty(lh_addr_of(out_block->content));
        }
        *offset = scan;
        return lh_bool_true;
    }

    if (lh_md_block_is_thematic_break(data, pos, line_end))
    {
        out_block->kind = lh_md_block_kind_thematic_break;
        out_block->end = line_end;
        lh_str_view_init_empty(lh_addr_of(out_block->content));
        *offset = next;
        return lh_bool_true;
    }

    if (lh_md_block_is_blockquote(data, pos, line_end, lh_addr_of(cstart)))
    {
        lh_usize_t end = line_end;
        lh_usize_t scan = next;

        while (scan < size)
        {
            lh_usize_t le = 0U;
            lh_usize_t nx = 0U;
            lh_usize_t dummy = 0U;

            lh_md_block_line_bounds(data, size, scan, lh_addr_of(le), lh_addr_of(nx));
            if (!lh_md_block_is_blockquote(data, scan, le, lh_addr_of(dummy)))
            {
                break;
            }
            end = le;
            scan = nx;
        }
        out_block->kind = lh_md_block_kind_blockquote;
        out_block->end = end;
        if (end > cstart)
        {
            lh_str_view_init_by_size(lh_addr_of(out_block->content), data + cstart, end - cstart);
        }
        else
        {
            lh_str_view_init_empty(lh_addr_of(out_block->content));
        }
        *offset = scan;
        return lh_bool_true;
    }

    lh_bool_t ordered = lh_bool_false;

    if (lh_md_block_is_list_item(data, pos, line_end, lh_addr_of(ordered), lh_addr_of(cstart)))
    {
        out_block->kind = lh_md_block_kind_list_item;
        out_block->end = line_end;
        out_block->ordered = ordered;
        lh_str_view_init_by_size(lh_addr_of(out_block->content), data + cstart, line_end - cstart);
        *offset = next;
        return lh_bool_true;
    }

    lh_usize_t end = line_end;
    lh_usize_t scan = next;

    while (scan < size)
    {
        lh_usize_t le = 0U;
        lh_usize_t nx = 0U;

        lh_md_block_line_bounds(data, size, scan, lh_addr_of(le), lh_addr_of(nx));
        if (lh_md_block_is_blank_line(data, scan, le) || lh_md_block_starts_new(data, scan, le))
        {
            break;
        }
        end = le;
        scan = nx;
    }
    out_block->kind = lh_md_block_kind_paragraph;
    out_block->end = end;
    lh_str_view_init_by_size(lh_addr_of(out_block->content), data + pos, end - pos);
    *offset = scan;
    return lh_bool_true;
}
