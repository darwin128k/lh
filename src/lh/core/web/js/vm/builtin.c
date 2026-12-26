/**
 * @file builtin.c
 * @brief Implementation of `lh/core/web/js/vm/builtin.h`.
 */

#include <lh/core/web/js/vm/builtin.h>

#include <lh/core/util/return.h>

lh_void
lh_web_js_vm_clamp_slice(lh_usize_t len, const lh_web_js_value_t *args, lh_usize_t argc,
                         lh_usize_t *out_start, lh_usize_t *out_end)
{
    lh_s64_t start =
        argc > 0U ? lh_cast_static(lh_s64_t, lh_web_js_value_to_number(lh_addr_of(args[0]))) : 0;
    lh_s64_t end =
        argc > 1U ? lh_cast_static(lh_s64_t, lh_web_js_value_to_number(lh_addr_of(args[1])))
                  : lh_cast_static(lh_s64_t, len);
    if (start < 0)
    {
        start += lh_cast_static(lh_s64_t, len);
    }
    if (end < 0)
    {
        end += lh_cast_static(lh_s64_t, len);
    }
    *out_start =
        start < 0 ? 0U
                  : (lh_cast_static(lh_usize_t, start) > len ? len
                                                             : lh_cast_static(lh_usize_t, start));
    *out_end =
        end < 0 ? 0U
                : (lh_cast_static(lh_usize_t, end) > len ? len : lh_cast_static(lh_usize_t, end));
}

lh_bool_t
lh_web_js_vm_try_builtin_method(lh_web_js_vm_t *self, lh_web_js_value_t *receiver,
                                lh_str_view_t method_name, const lh_web_js_value_t *args,
                                lh_usize_t argc, lh_web_js_value_t *out)
{
    if (lh_web_js_value_has_kind(receiver, lh_web_js_value_kind_object))
    {
        lh_web_js_object_t *obj = lh_web_js_value_get_object(receiver);
        lh_return_if(lh_null_eq(obj) || !lh_web_js_object_is_array(obj), lh_bool_false);

        const lh_str_view_t push_kw = lh_str_view_lit("push");
        const lh_str_view_t pop_kw = lh_str_view_lit("pop");
        const lh_str_view_t join_kw = lh_str_view_lit("join");
        const lh_str_view_t slice_kw = lh_str_view_lit("slice");
        const lh_str_view_t indexof_kw = lh_str_view_lit("indexOf");

        if (lh_str_view_equals(lh_addr_of(method_name), lh_addr_of(push_kw), lh_bool_false))
        {
            const lh_usize_t len = lh_web_js_object_get_length(obj);
            for (lh_usize_t i = 0U; i < argc; ++i)
            {
                lh_web_js_object_set_element(obj, len + i, lh_addr_of(args[i]));
            }
            lh_web_js_value_make_number(out, lh_cast_static(lh_real_t, len + argc));
            return lh_bool_true;
        }
        if (lh_str_view_equals(lh_addr_of(method_name), lh_addr_of(pop_kw), lh_bool_false))
        {
            lh_array_t *elems = lh_web_js_object_get_elements_mut(obj);
            const lh_usize_t len = lh_array_get_size(elems);
            if (len == 0U)
            {
                lh_web_js_value_set_undefined(out);
                return lh_bool_true;
            }
            lh_web_js_object_get_element(obj, len - 1U, out);
            lh_web_js_value_t popped;
            lh_web_js_value_init(lh_addr_of(popped));
            lh_array_pop_back(elems, lh_addr_of(popped));
            lh_web_js_value_deinit(lh_addr_of(popped));
            return lh_bool_true;
        }
        if (lh_str_view_equals(lh_addr_of(method_name), lh_addr_of(join_kw), lh_bool_false))
        {
            lh_str_t sep;
            lh_str_init(lh_addr_of(sep));
            if (argc > 0U)
            {
                lh_web_js_value_try_to_string(lh_addr_of(args[0]), lh_addr_of(sep));
            }
            else
            {
                lh_str_assign_view(lh_addr_of(sep), lh_str_view_lit(","));
            }
            lh_str_view_t sep_view;
            lh_str_as_view(lh_addr_of(sep), lh_addr_of(sep_view));

            lh_str_t joined;
            lh_str_init(lh_addr_of(joined));
            const lh_array_t *elems = lh_web_js_object_get_elements(obj);
            const lh_web_js_value_t *e_data =
                lh_cast_static(const lh_web_js_value_t *, lh_array_get_data(elems));
            const lh_usize_t len = lh_array_get_size(elems);
            for (lh_usize_t i = 0U; i < len; ++i)
            {
                if (i > 0U)
                {
                    lh_str_append_view(lh_addr_of(joined), sep_view);
                }
                if (!lh_web_js_value_has_kind(lh_addr_of(e_data[i]),
                                              lh_web_js_value_kind_undefined) &&
                    !lh_web_js_value_has_kind(lh_addr_of(e_data[i]), lh_web_js_value_kind_null))
                {
                    lh_str_t item;
                    lh_str_init(lh_addr_of(item));
                    lh_web_js_value_try_to_string(lh_addr_of(e_data[i]), lh_addr_of(item));
                    lh_str_view_t item_view;
                    lh_str_as_view(lh_addr_of(item), lh_addr_of(item_view));
                    lh_str_append_view(lh_addr_of(joined), item_view);
                    lh_str_deinit(lh_addr_of(item));
                }
            }
            lh_str_view_t joined_view;
            lh_str_as_view(lh_addr_of(joined), lh_addr_of(joined_view));
            lh_web_js_value_make_string(out, joined_view);
            lh_str_deinit(lh_addr_of(joined));
            lh_str_deinit(lh_addr_of(sep));
            return lh_bool_true;
        }
        if (lh_str_view_equals(lh_addr_of(method_name), lh_addr_of(indexof_kw), lh_bool_false))
        {
            const lh_array_t *elems = lh_web_js_object_get_elements(obj);
            const lh_web_js_value_t *e_data =
                lh_cast_static(const lh_web_js_value_t *, lh_array_get_data(elems));
            const lh_usize_t len = lh_array_get_size(elems);
            lh_usize_t start = 0U;
            if (argc > 1U)
            {
                const lh_s64_t s =
                    lh_cast_static(lh_s64_t, lh_web_js_value_to_number(lh_addr_of(args[1])));
                start = s < 0 ? (lh_cast_static(lh_usize_t, -s) > len
                                     ? 0U
                                     : len - lh_cast_static(lh_usize_t, -s))
                              : lh_cast_static(lh_usize_t, s);
            }
            lh_real_t found = -1.0;
            if (argc > 0U)
            {
                for (lh_usize_t i = start; i < len; ++i)
                {
                    if (lh_web_js_value_strict_equals(lh_addr_of(e_data[i]), lh_addr_of(args[0])))
                    {
                        found = lh_cast_static(lh_real_t, i);
                        break;
                    }
                }
            }
            lh_web_js_value_make_number(out, found);
            return lh_bool_true;
        }
        if (lh_str_view_equals(lh_addr_of(method_name), lh_addr_of(slice_kw), lh_bool_false))
        {
            const lh_usize_t len = lh_web_js_object_get_length(obj);
            lh_usize_t s_idx = 0U;
            lh_usize_t e_idx = 0U;
            lh_web_js_vm_clamp_slice(len, args, argc, lh_addr_of(s_idx), lh_addr_of(e_idx));

            lh_web_js_object_t *res = lh_web_js_vm_new_object(self, lh_bool_true);
            lh_return_if(lh_null_eq(res), lh_bool_false);
            const lh_array_t *elems = lh_web_js_object_get_elements(obj);
            const lh_web_js_value_t *e_data =
                lh_cast_static(const lh_web_js_value_t *, lh_array_get_data(elems));
            for (lh_usize_t i = s_idx; i < e_idx; ++i)
            {
                lh_web_js_object_set_element(res, i - s_idx, lh_addr_of(e_data[i]));
            }
            lh_web_js_value_make_object(out, res);
            return lh_bool_true;
        }
        return lh_bool_false;
    }

    if (lh_web_js_value_has_kind(receiver, lh_web_js_value_kind_string))
    {
        lh_str_view_t sv;
        lh_str_as_view(lh_web_js_value_get_string(receiver), lh_addr_of(sv));
        const lh_usize_t len = lh_str_view_get_size(lh_addr_of(sv));

        const lh_str_view_t charat_kw = lh_str_view_lit("charAt");
        const lh_str_view_t charcode_kw = lh_str_view_lit("charCodeAt");
        const lh_str_view_t slice_kw = lh_str_view_lit("slice");
        const lh_str_view_t indexof_kw = lh_str_view_lit("indexOf");

        if (lh_str_view_equals(lh_addr_of(method_name), lh_addr_of(charat_kw), lh_bool_false))
        {
            const lh_s64_t idx =
                argc > 0U
                    ? lh_cast_static(lh_s64_t, lh_web_js_value_to_number(lh_addr_of(args[0])))
                    : 0;
            if (idx < 0 || lh_cast_static(lh_usize_t, idx) >= len)
            {
                lh_web_js_value_make_string(out, lh_str_view_lit(""));
                return lh_bool_true;
            }
            lh_str_view_t sub;
            lh_str_view_from_offset(lh_addr_of(sv), lh_cast_static(lh_uoffset_t, idx), 1U,
                                    lh_addr_of(sub));
            lh_web_js_value_make_string(out, sub);
            return lh_bool_true;
        }
        if (lh_str_view_equals(lh_addr_of(method_name), lh_addr_of(charcode_kw), lh_bool_false))
        {
            const lh_s64_t idx =
                argc > 0U
                    ? lh_cast_static(lh_s64_t, lh_web_js_value_to_number(lh_addr_of(args[0])))
                    : 0;
            if (idx < 0 || lh_cast_static(lh_usize_t, idx) >= len)
            {
                lh_web_js_value_make_number(out, 0.0 / 0.0);
                return lh_bool_true;
            }
            const lh_u8_t ch =
                lh_cast_static(lh_u8_t, lh_str_view_get_data(lh_addr_of(sv))[idx]);
            lh_web_js_value_make_number(out, lh_cast_static(lh_real_t, ch));
            return lh_bool_true;
        }
        if (lh_str_view_equals(lh_addr_of(method_name), lh_addr_of(slice_kw), lh_bool_false))
        {
            lh_usize_t s_idx = 0U;
            lh_usize_t e_idx = 0U;
            lh_web_js_vm_clamp_slice(len, args, argc, lh_addr_of(s_idx), lh_addr_of(e_idx));
            lh_str_view_t sub;
            lh_str_view_from_offset(lh_addr_of(sv), lh_cast_static(lh_uoffset_t, s_idx),
                                    e_idx > s_idx ? (e_idx - s_idx) : 0U, lh_addr_of(sub));
            lh_web_js_value_make_string(out, sub);
            return lh_bool_true;
        }
        if (lh_str_view_equals(lh_addr_of(method_name), lh_addr_of(indexof_kw), lh_bool_false))
        {
            if (argc == 0U)
            {
                lh_web_js_value_make_number(out, -1.0);
                return lh_bool_true;
            }
            lh_str_t needle;
            lh_str_init(lh_addr_of(needle));
            lh_web_js_value_try_to_string(lh_addr_of(args[0]), lh_addr_of(needle));
            lh_str_view_t needle_view;
            lh_str_as_view(lh_addr_of(needle), lh_addr_of(needle_view));
            const lh_usize_t pos =
                lh_str_view_find(lh_addr_of(sv), lh_addr_of(needle_view), lh_bool_false);
            lh_str_deinit(lh_addr_of(needle));
            lh_web_js_value_make_number(
                out, pos == LH_STR_VIEW_INVALID ? -1.0 : lh_cast_static(lh_real_t, pos));
            return lh_bool_true;
        }
    }
    return lh_bool_false;
}
