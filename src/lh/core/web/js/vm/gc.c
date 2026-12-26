/**
 * @file gc.c
 * @brief Implementation of `lh/core/web/js/vm/gc.h`.
 */

#include <lh/core/web/js/vm/gc.h>

#include <lh/core/util/return.h>

lh_void
lh_web_js_vm_gc_mark_value(lh_web_js_vm_t *self, const lh_web_js_value_t *value,
                           lh_array_t *closure_marks)
{
    lh_return_if(lh_null_eq(value));
    if (lh_web_js_value_has_kind(value, lh_web_js_value_kind_object))
    {
        lh_web_js_object_t *obj = lh_web_js_value_get_object(value);
        if (lh_null_eq(obj) || lh_web_js_object_is_marked(obj))
        {
            return;
        }
        lh_web_js_object_set_marked(obj, lh_bool_true);

        const lh_array_t *props = lh_web_js_object_get_props(obj);
        const lh_web_js_object_prop_t *p_data =
            lh_cast_static(const lh_web_js_object_prop_t *, lh_array_get_data(props));
        const lh_usize_t p_count = lh_array_get_size(props);
        for (lh_usize_t i = 0U; i < p_count; ++i)
        {
            lh_web_js_vm_gc_mark_value(self, lh_web_js_object_prop_get_value(lh_addr_of(p_data[i])),
                                       closure_marks);
        }

        const lh_array_t *elems = lh_web_js_object_get_elements(obj);
        const lh_web_js_value_t *e_data =
            lh_cast_static(const lh_web_js_value_t *, lh_array_get_data(elems));
        const lh_usize_t e_count = lh_array_get_size(elems);
        for (lh_usize_t i = 0U; i < e_count; ++i)
        {
            lh_web_js_vm_gc_mark_value(self, lh_addr_of(e_data[i]), closure_marks);
        }
    }
    else if (lh_web_js_value_has_kind(value, lh_web_js_value_kind_function))
    {
        const lh_usize_t cidx = lh_web_js_value_get_function(value);
        if (cidx >= lh_array_get_size(closure_marks))
        {
            return;
        }
        lh_u8_t *marks = lh_cast_static(lh_u8_t *, lh_array_get_data(closure_marks));
        if (marks[cidx] != 0U)
        {
            return;
        }
        marks[cidx] = 1U;

        const lh_web_js_vm_closure_t *closure = lh_cast_static(
            const lh_web_js_vm_closure_t *, lh_array_get_ptr(lh_web_js_vm_get_closures(self), cidx));
        const lh_usize_t *u_data =
            lh_cast_static(const lh_usize_t *, lh_array_get_data(lh_addr_of(closure->upvals)));
        const lh_usize_t u_count = lh_array_get_size(lh_addr_of(closure->upvals));
        const lh_array_t *upvalues = lh_web_js_vm_get_upvalues(self);
        const lh_web_js_value_t *uv_data =
            lh_cast_static(const lh_web_js_value_t *, lh_array_get_data(upvalues));
        const lh_usize_t uv_total = lh_array_get_size(upvalues);
        for (lh_usize_t i = 0U; i < u_count; ++i)
        {
            if (u_data[i] < uv_total)
            {
                lh_web_js_vm_gc_mark_value(self, lh_addr_of(uv_data[u_data[i]]), closure_marks);
            }
        }
    }
}

lh_usize_t
lh_web_js_vm_gc(lh_web_js_vm_t *self)
{
    lh_return_if(lh_null_eq(self), 0U);
    lh_array_t *objects = lh_web_js_vm_get_objects_mut(self);
    if (lh_array_is_empty(objects))
    {
        return 0U;
    }

    lh_array_t closure_marks;
    lh_array_init(lh_addr_of(closure_marks), sizeof(lh_u8_t));
    const lh_usize_t c_count = lh_array_get_size(lh_web_js_vm_get_closures(self));
    for (lh_usize_t i = 0U; i < c_count; ++i)
    {
        const lh_u8_t zero = 0U;
        lh_array_push_back(lh_addr_of(closure_marks), lh_addr_of(zero));
    }

    const lh_array_t *roots[3] = {
        lh_web_js_vm_get_stack(self),
        lh_web_js_vm_get_vars(self),
        lh_web_js_vm_get_locals(self),
    };
    for (lh_usize_t r = 0U; r < 3U; ++r)
    {
        const lh_web_js_value_t *r_data =
            lh_cast_static(const lh_web_js_value_t *, lh_array_get_data(roots[r]));
        const lh_usize_t r_count = lh_array_get_size(roots[r]);
        for (lh_usize_t i = 0U; i < r_count; ++i)
        {
            lh_web_js_vm_gc_mark_value(self, lh_addr_of(r_data[i]), lh_addr_of(closure_marks));
        }
    }

    const lh_array_t *frames = lh_web_js_vm_get_frames(self);
    const lh_web_js_vm_frame_t *f_data =
        lh_cast_static(const lh_web_js_vm_frame_t *, lh_array_get_data(frames));
    const lh_usize_t f_count = lh_array_get_size(frames);
    for (lh_usize_t i = 0U; i < f_count; ++i)
    {
        lh_web_js_vm_gc_mark_value(self, lh_web_js_vm_frame_get_this(lh_addr_of(f_data[i])),
                                   lh_addr_of(closure_marks));
        lh_web_js_value_t fn_ref;
        lh_web_js_value_init(lh_addr_of(fn_ref));
        lh_web_js_value_make_function(lh_addr_of(fn_ref),
                                      lh_web_js_vm_frame_get_closure_idx(lh_addr_of(f_data[i])));
        lh_web_js_vm_gc_mark_value(self, lh_addr_of(fn_ref), lh_addr_of(closure_marks));
        lh_web_js_value_deinit(lh_addr_of(fn_ref));
    }

    lh_web_js_vm_gc_mark_value(self, lh_web_js_vm_get_result(self), lh_addr_of(closure_marks));
    lh_array_deinit(lh_addr_of(closure_marks));

    lh_web_js_object_t **o_data =
        lh_cast_static(lh_web_js_object_t **, lh_array_get_data(objects));
    const lh_usize_t o_count = lh_array_get_size(objects);
    lh_usize_t live = 0U;
    lh_usize_t freed = 0U;
    for (lh_usize_t i = 0U; i < o_count; ++i)
    {
        lh_web_js_object_t *obj = o_data[i];
        if (lh_null_ne(obj) && lh_web_js_object_is_marked(obj))
        {
            lh_web_js_object_set_marked(obj, lh_bool_false);
            o_data[live] = obj;
            ++live;
        }
        else
        {
            if (lh_null_ne(obj))
            {
                lh_web_js_object_destroy(obj);
            }
            ++freed;
        }
    }
    lh_array_resize(objects, live);
    lh_web_js_vm_set_gc_threshold(self, live * 2U > 256U ? live * 2U : 256U);
    return freed;
}
