#include <lh/core/str/utf8.h>
#include <lh/core/util/return.h>

lh_u32_t
lh_str_utf8_get_encoded_size(lh_u32_t code)
{
    if (code == 0U || code > 0x10FFFFU || (code >= 0xD800U && code <= 0xDFFFU))
    {
        return 0U;
    }
    if (code < 0x80U)
    {
        return 1U;
    }
    if (code < 0x800U)
    {
        return 2U;
    }
    return code < 0x10000U ? 3U : 4U;
}

lh_bool_t
lh_str_utf8_is_continuation(lh_byte_t byte)
{
    return (byte & 0xC0U) == 0x80U ? lh_bool_true : lh_bool_false;
}

lh_u32_t
lh_str_utf8_get_lead_size(lh_byte_t lead)
{
    /* Two functions that look like one, and the difference between them is a bug that
       only shows up outside ASCII. ::lh_str_utf8_get_encoded_size answers for a **code
       point**; this one answers for the **first byte** of an encoded character, which
       is what you actually hold when you walk a buffer somebody else filled in.

       Handing a lead byte to the other function works by coincidence and lies:
       `0xD0` (a two-byte lead) is the code point `0xD0`, which is under `0x800`, so
       the two agree -- and every Cyrillic letter agrees with them, which is why a
       suite written with Cyrillic in it stayed green. `0xE0` is a **three**-byte lead,
       and as a code point it is also under `0x800`, so the wrong answer of two comes
       back: a field deleting a character like this removes two of its three bytes and
       leaves the tail of a code point behind as the next character. Same for `0xF0`.
       Our own encoder and our own decoder agreed with each other and both disagreed
       with UTF-8 -- the one thing a round-trip test cannot see. */
    if (lead < 0x80U)
    {
        return 1U;
    }
    if ((lead & 0xE0U) == 0xC0U)
    {
        return 2U;
    }
    if ((lead & 0xF0U) == 0xE0U)
    {
        return 3U;
    }
    if ((lead & 0xF8U) == 0xF0U)
    {
        return 4U;
    }
    /* A continuation byte, or anything that is not a lead byte at all. One is as far
       as it is safe to go: skipping more would step over a character somebody can see,
       and a walk one byte at a time over these is what a reader does with them. */
    return 1U;
}

lh_u32_t
lh_str_utf8_get_lead_size_v(lh_byte_t lead)
{
    /* 0xC0 and 0xC1 begin only overlong forms of ASCII, 0xF5 and up a code point past
       0x10FFFF; between them the lenient sizes are the right ones. */
    lh_return_if(lead < 0x80U, 1U);
    lh_return_if(lead < 0xC2U || lead > 0xF4U, 0U);
    return lh_str_utf8_get_lead_size(lead);
}

lh_u32_t
lh_str_utf8_get_prev_size(const lh_char_t *text, lh_usize_t end)
{
    lh_u32_t size = 1U;

    /* The lead byte is at most three continuation bytes back, and never before the
       start: a broken string is walked a byte at a time. */
    while (size < 4U && size < end &&
           lh_str_utf8_is_continuation(lh_cast_static(lh_byte_t, text[end - size])))
    {
        ++size;
    }
    return lh_str_utf8_is_continuation(lh_cast_static(lh_byte_t, text[end - size])) ? 1U : size;
}

lh_u32_t
lh_str_utf8_encode(lh_char_t *out, lh_u32_t bytes, lh_u32_t code)
{
    const lh_u32_t size = lh_str_utf8_get_encoded_size(code);

    lh_return_if(lh_null_eq(out), 0U);
    lh_return_if(size == 0U || bytes < size, 0U);

    switch (size)
    {
    case 1U:
        out[0] = lh_cast_static(lh_char_t, code);
        break;
    case 2U:
        out[0] = lh_cast_static(lh_char_t, 0xC0U | (code >> 6));
        out[1] = lh_cast_static(lh_char_t, 0x80U | (code & 0x3FU));
        break;
    case 3U:
        out[0] = lh_cast_static(lh_char_t, 0xE0U | (code >> 12));
        out[1] = lh_cast_static(lh_char_t, 0x80U | ((code >> 6) & 0x3FU));
        out[2] = lh_cast_static(lh_char_t, 0x80U | (code & 0x3FU));
        break;
    default:
        out[0] = lh_cast_static(lh_char_t, 0xF0U | (code >> 18));
        out[1] = lh_cast_static(lh_char_t, 0x80U | ((code >> 12) & 0x3FU));
        out[2] = lh_cast_static(lh_char_t, 0x80U | ((code >> 6) & 0x3FU));
        out[3] = lh_cast_static(lh_char_t, 0x80U | (code & 0x3FU));
        break;
    }
    return size;
}

lh_u32_t
lh_str_utf8_read_after_lead(const lh_char_t **cursor, lh_byte_t lead)
{
    const lh_u32_t size = lh_str_utf8_get_lead_size(lead);

    /* A byte that is not a lead byte at all: a broken string, and one byte is as far
       as it is safe to go. */
    lh_return_if(size == 1U, lh_cast_static(lh_u32_t, lead));
    lh_u32_t code = lh_cast_static(lh_u32_t, lead & (0x7FU >> size));

    for (lh_u32_t at = 1U; at < size; ++at)
    {
        const lh_byte_t next = lh_cast_static(lh_byte_t, lh_ptr_deref(lh_ptr_deref(cursor)));

        /* Cut short by the end of the string: what was read is what there is. */
        lh_return_if((next & 0xC0U) != 0x80U, code);
        code = (code << 6) | lh_cast_static(lh_u32_t, next & 0x3FU);
        ++lh_ptr_deref(cursor);
    }
    return code;
}

lh_bool_t
lh_str_utf8_try_decode(const lh_char_t *text, lh_usize_t length, lh_usize_t offset, lh_u32_t *code,
                       lh_u32_t *size)
{
    lh_return_if(lh_null_eq(text) || lh_null_eq(code) || lh_null_eq(size) || offset >= length,
                 lh_bool_false);
    const lh_byte_t lead = lh_cast_static(lh_byte_t, text[offset]);
    const lh_u32_t bytes = lh_str_utf8_get_lead_size_v(lead);

    lh_return_if(bytes == 0U || bytes > length - offset, lh_bool_false);
    lh_u32_t value = bytes == 1U ? lh_cast_static(lh_u32_t, lead)
                                 : lh_cast_static(lh_u32_t, lead & (0x7FU >> bytes));

    for (lh_u32_t at = 1U; at < bytes; ++at)
    {
        const lh_byte_t next = lh_cast_static(lh_byte_t, text[offset + at]);

        lh_return_if(!lh_str_utf8_is_continuation(next), lh_bool_false);
        value = (value << 6) | lh_cast_static(lh_u32_t, next & 0x3FU);
    }
    /* The one size UTF-8 allows for this code point: a longer one is overlong, and a
       surrogate half or a code point past 0x10FFFF has none. */
    lh_return_if(bytes > 1U && lh_str_utf8_get_encoded_size(value) != bytes, lh_bool_false);
    lh_ptr_deref(code) = value;
    lh_ptr_deref(size) = bytes;
    return lh_bool_true;
}

lh_bool_t
lh_str_utf8_is_valid(const lh_char_t *text, lh_usize_t length)
{
    lh_return_if(lh_null_eq(text), length == 0U ? lh_bool_true : lh_bool_false);
    lh_usize_t offset = 0U;

    while (offset < length)
    {
        lh_u32_t code;
        lh_u32_t size;

        lh_return_if(
            !lh_str_utf8_try_decode(text, length, offset, lh_addr_of(code), lh_addr_of(size)),
            lh_bool_false);
        offset += size;
    }
    return lh_bool_true;
}

lh_bool_t
lh_str_utf8_is_boundary(const lh_char_t *text, lh_usize_t length, lh_usize_t offset)
{
    lh_return_if(offset > length, lh_bool_false);
    lh_return_if(offset == 0U || offset == length || lh_null_eq(text), lh_bool_true);
    return lh_str_utf8_is_continuation(lh_cast_static(lh_byte_t, text[offset])) ? lh_bool_false
                                                                                : lh_bool_true;
}

lh_usize_t
lh_str_utf8_get_prev_boundary(const lh_char_t *text, lh_usize_t offset)
{
    lh_return_if(lh_null_eq(text) || offset == 0U, 0U);
    return offset - lh_str_utf8_get_prev_size(text, offset);
}

lh_usize_t
lh_str_utf8_get_next_boundary(const lh_char_t *text, lh_usize_t length, lh_usize_t offset)
{
    lh_return_if(lh_null_eq(text) || offset >= length, length);
    /* The character holding the byte at offset starts where the one ending just after
       that byte does. */
    const lh_usize_t start = offset + 1U - lh_str_utf8_get_prev_size(text, offset + 1U);
    const lh_u32_t size = lh_str_utf8_get_lead_size_v(lh_cast_static(lh_byte_t, text[start]));

    lh_return_if(size == 0U || size > length - start, length);
    return start + size;
}

lh_u32_t
lh_str_utf8_get_unfinished_size(const lh_char_t *text, lh_usize_t length)
{
    for (lh_u32_t size = 1U; size <= 3U && size <= length; ++size)
    {
        const lh_byte_t byte = lh_cast_static(lh_byte_t, text[length - size]);

        if (!lh_str_utf8_is_continuation(byte))
        {
            return lh_str_utf8_get_lead_size_v(byte) > size ? size : 0U;
        }
    }
    return 0U;
}
