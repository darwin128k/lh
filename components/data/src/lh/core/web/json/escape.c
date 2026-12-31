#include <lh/core/web/json/escape.h>
#include <lh/core/bit/swar.h>
#include <lh/core/char/map.h>
#include <lh/core/memory/word.h>

lh_bool_t
lh_web_json_escape_is_needed(lh_char_t ch)
{
    return lh_cast_static(lh_bool_t, lh_math_eq(ch, lh_char_map_dquot) ||
                                         lh_math_eq(ch, lh_char_map_backslash) ||
                                         lh_math_lt(lh_cast_static(lh_byte_t, ch),
                                                    lh_cast_static(lh_byte_t, lh_char_map_space)));
}

lh_usize_t
lh_web_json_escape_get_plain_size(lh_str_view_t text)
{
    const lh_usize_t w = sizeof(lh_usize_t);
    const lh_str_cptr chars = lh_str_view_get_data(lh_addr_of(text));
    const lh_usize_t size = lh_str_view_get_size(lh_addr_of(text));
    const lh_usize_t space = lh_bit_swar_broadcast(lh_char_map_space);
    const lh_usize_t dquot = lh_bit_swar_broadcast(lh_char_map_dquot);
    const lh_usize_t backslash = lh_bit_swar_broadcast(lh_char_map_backslash);
    lh_usize_t at = 0U;

    while (size - at >= w)
    {
        const lh_usize_t v = lh_memory_load_usize(chars + at);
        const lh_usize_t marked = lh_bit_or(
            lh_bit_swar_below_mask(v, space),
            lh_bit_or(lh_bit_swar_zero_mask(v ^ dquot), lh_bit_swar_zero_mask(v ^ backslash)));

        if (marked != 0U)
        {
            /* The first marked lane is the first such byte, except on a
               big-endian machine, where a borrow may mark a lane before it;
               the byte loop below then walks on to the byte itself. */
            at += lh_bit_swar_first_lane(marked);
            break;
        }
        at += w;
    }
    while (at < size && !lh_web_json_escape_is_needed(chars[at]))
    {
        ++at;
    }
    return at;
}
