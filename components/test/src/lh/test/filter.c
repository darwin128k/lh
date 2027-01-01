#include <lh/test/filter.h>

#include <lh/core/char/map.h>
#include <lh/core/util/return.h>

lh_bool_t
lh_test_filter_matches(lh_str_cptr pattern, const lh_test_entry_t *entry)
{
    lh_str_cptr star = lh_null;
    lh_usize_t from = 0u;
    lh_usize_t index = 0u;

    lh_return_if(lh_null_eq(pattern), lh_bool_true);
    for (;;)
    {
        const lh_char_t ch = lh_test_entry_get_char(entry, index);

        if (*pattern == lh_char_map_asterisk)
        {
            /* The star takes nothing at first; a later mismatch gives it one more. */
            star = ++pattern;
            from = index;
        }
        else if (*pattern == ch)
        {
            lh_return_if(ch == lh_char_map_nul, lh_bool_true);
            ++pattern;
            ++index;
        }
        else if (!lh_null_eq(star) && ch != lh_char_map_nul)
        {
            pattern = star;
            index = ++from;
        }
        else
        {
            return lh_bool_false;
        }
    }
}
