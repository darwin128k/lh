/**
 * @file inline.c
 * @brief Implementation of `lh/core/md/inline.h`.
 */

#include <lh/core/md/inline.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/char/map.h>
#include <lh/core/memory.h>
#include <lh/core/util/addr.h>
#include <lh/core/util/return.h>

lh_md_inline_kind_t
lh_md_inline_get_kind(const lh_md_inline_t *self)
{
    lh_assert_runtime_ref(self);
    return self->kind;
}

lh_usize_t
lh_md_inline_get_start(const lh_md_inline_t *self)
{
    lh_assert_runtime_ref(self);
    return self->start;
}

lh_usize_t
lh_md_inline_get_end(const lh_md_inline_t *self)
{
    lh_assert_runtime_ref(self);
    return self->end;
}

lh_str_view_t
lh_md_inline_get_content(const lh_md_inline_t *self)
{
    lh_assert_runtime_ref(self);
    return self->content;
}

lh_str_view_t
lh_md_inline_get_target(const lh_md_inline_t *self)
{
    lh_assert_runtime_ref(self);
    return self->target;
}

lh_bool_t
lh_md_inline_find_delim(const lh_str_cptr data, lh_usize_t size, lh_usize_t start, lh_char_t ch,
                        lh_usize_t count, lh_usize_t *out_pos)
{
    if (start > size || count > size - start)
    {
        return lh_bool_false;
    }
    if (!count)
    {
        *out_pos = start;
        return lh_bool_true;
    }
    const lh_ptr match = lh_memory_find_repeat(data + start, size - start, (lh_byte_t)ch, count);
    if (lh_ptr_is_null(match))
    {
        return lh_bool_false;
    }
    *out_pos = lh_ptr_udiff(match, data);
    return lh_bool_true;
}

lh_bool_t
lh_md_inline_try_link_or_image(const lh_str_cptr data, lh_usize_t size, lh_usize_t pos,
                               lh_bool_t is_image, lh_md_inline_t *out_inline, lh_usize_t *out_next)
{
    const lh_usize_t bracket_pos = is_image ? pos + 1U : pos;

    lh_return_if(bracket_pos >= size || data[bracket_pos] != lh_char_map_lbracket, lh_bool_false);

    const lh_char_t bracket = lh_char_map_rbracket;
    const lh_ptr bracket_end =
        lh_memory_std_find(data + bracket_pos + 1U, size - bracket_pos - 1U, &bracket, 1);
    lh_return_if(lh_ptr_is_null(bracket_end), lh_bool_false);
    lh_usize_t close_bracket = lh_ptr_udiff(bracket_end, data);
    lh_return_if(close_bracket + 1U >= size || data[close_bracket] != lh_char_map_rbracket ||
                     data[close_bracket + 1U] != lh_char_map_lparen,
                 lh_bool_false);

    const lh_char_t paren = lh_char_map_rparen;
    const lh_ptr paren_end =
        lh_memory_std_find(data + close_bracket + 2U, size - close_bracket - 2U, &paren, 1);
    lh_return_if(lh_ptr_is_null(paren_end), lh_bool_false);
    lh_usize_t close_paren = lh_ptr_udiff(paren_end, data);
    lh_return_if(close_paren >= size || data[close_paren] != lh_char_map_rparen, lh_bool_false);

    out_inline->kind = is_image ? lh_md_inline_kind_image : lh_md_inline_kind_link;
    out_inline->start = pos;
    out_inline->end = close_paren + 1U;
    lh_str_view_init_by_size(lh_addr_of(out_inline->content), data + bracket_pos + 1U,
                             close_bracket - (bracket_pos + 1U));
    lh_str_view_init_by_size(lh_addr_of(out_inline->target), data + close_bracket + 2U,
                             close_paren - (close_bracket + 2U));
    *out_next = close_paren + 1U;
    return lh_bool_true;
}

lh_bool_t
lh_md_inline_try_delim(const lh_str_cptr data, lh_usize_t size, lh_usize_t pos,
                       lh_md_inline_t *out_inline, lh_usize_t *out_next)
{
    const lh_char_t ch = data[pos];

    if (ch == lh_char_map_grave)
    {
        lh_usize_t close = 0U;

        if (lh_md_inline_find_delim(data, size, pos + 1U, ch, 1U, lh_addr_of(close)))
        {
            out_inline->kind = lh_md_inline_kind_code;
            out_inline->start = pos;
            out_inline->end = close + 1U;
            lh_str_view_init_by_size(lh_addr_of(out_inline->content), data + pos + 1U,
                                     close - (pos + 1U));
            lh_str_view_init_empty(lh_addr_of(out_inline->target));
            *out_next = close + 1U;
            return lh_bool_true;
        }
        return lh_bool_false;
    }

    if (ch == lh_char_map_tilde && pos + 1U < size && data[pos + 1U] == lh_char_map_tilde)
    {
        lh_usize_t close = 0U;

        if (lh_md_inline_find_delim(data, size, pos + 2U, ch, 2U, lh_addr_of(close)) &&
            close > pos + 2U)
        {
            out_inline->kind = lh_md_inline_kind_strikethrough;
            out_inline->start = pos;
            out_inline->end = close + 2U;
            lh_str_view_init_by_size(lh_addr_of(out_inline->content), data + pos + 2U,
                                     close - (pos + 2U));
            lh_str_view_init_empty(lh_addr_of(out_inline->target));
            *out_next = close + 2U;
            return lh_bool_true;
        }
        return lh_bool_false;
    }

    if (ch == lh_char_map_asterisk || ch == lh_char_map_underscore)
    {
        lh_usize_t run = 0U;

        while (pos + run < size && data[pos + run] == ch && run < 3U)
        {
            ++run;
        }

        lh_usize_t close = 0U;

        if (lh_md_inline_find_delim(data, size, pos + run, ch, run, lh_addr_of(close)) &&
            close > pos + run)
        {
            out_inline->kind =
                run == 3U ? lh_md_inline_kind_bold_italic
                          : (run == 2U ? lh_md_inline_kind_bold : lh_md_inline_kind_italic);
            out_inline->start = pos;
            out_inline->end = close + run;
            lh_str_view_init_by_size(lh_addr_of(out_inline->content), data + pos + run,
                                     close - (pos + run));
            lh_str_view_init_empty(lh_addr_of(out_inline->target));
            *out_next = close + run;
            return lh_bool_true;
        }
        return lh_bool_false;
    }

    if (ch == lh_char_map_exclamation)
    {
        return lh_md_inline_try_link_or_image(data, size, pos, lh_bool_true, out_inline, out_next);
    }

    if (ch == lh_char_map_lbracket)
    {
        return lh_md_inline_try_link_or_image(data, size, pos, lh_bool_false, out_inline, out_next);
    }

    return lh_bool_false;
}

lh_bool_t
lh_md_inline_next(lh_str_view_t source, lh_usize_t *offset, lh_md_inline_t *out_inline)
{
    lh_assert_runtime_ref(offset);
    lh_assert_runtime_ref(out_inline);

    const lh_str_cptr data = lh_str_view_get_data(lh_addr_of(source));
    const lh_usize_t size = lh_str_view_get_size(lh_addr_of(source));
    const lh_usize_t pos = *offset;

    if (pos >= size || lh_null_eq(data))
    {
        *offset = size;
        out_inline->kind = lh_md_inline_kind_none;
        out_inline->start = size;
        out_inline->end = size;
        lh_str_view_init_empty(lh_addr_of(out_inline->content));
        lh_str_view_init_empty(lh_addr_of(out_inline->target));
        return lh_bool_false;
    }

    lh_usize_t next = pos;

    if (lh_md_inline_try_delim(data, size, pos, out_inline, lh_addr_of(next)))
    {
        *offset = next;
        return lh_bool_true;
    }

    lh_usize_t scan = pos + 1U;

    while (scan < size)
    {
        const lh_char_t c = data[scan];

        if (c == lh_char_map_grave || c == lh_char_map_asterisk || c == lh_char_map_underscore ||
            c == lh_char_map_tilde || c == lh_char_map_lbracket || c == lh_char_map_exclamation)
        {
            lh_md_inline_t probe;
            lh_usize_t probe_next = scan;

            if (lh_md_inline_try_delim(data, size, scan, lh_addr_of(probe), lh_addr_of(probe_next)))
            {
                break;
            }
        }
        ++scan;
    }

    out_inline->kind = lh_md_inline_kind_text;
    out_inline->start = pos;
    out_inline->end = scan;
    lh_str_view_init_by_size(lh_addr_of(out_inline->content), data + pos, scan - pos);
    lh_str_view_init_empty(lh_addr_of(out_inline->target));
    *offset = scan;
    return lh_bool_true;
}
