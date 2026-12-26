/**
 * @file vm.c
 * @brief Implementation of `lh/core/web/js/vm.h`.
 */

#include <lh/core/web/js/vm.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>
#include <lh/core/web/js/vm/native/entry.h>
#include <lh/core/web/js/vm/try.h>

const lh_vm_t *
lh_web_js_vm_get_vm(const lh_web_js_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->vm);
}

lh_vm_t *
lh_web_js_vm_get_vm_mut(lh_web_js_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->vm);
}

const lh_web_js_vm_program_t *
lh_web_js_vm_get_program(const lh_web_js_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return self->program;
}

lh_void
lh_web_js_vm_set_program(lh_web_js_vm_t *self, const lh_web_js_vm_program_t *program)
{
    lh_assert_runtime_ref(self);
    self->program = program;
}

const lh_array_t *
lh_web_js_vm_get_stack(const lh_web_js_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->stack);
}

lh_array_t *
lh_web_js_vm_get_stack_mut(lh_web_js_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->stack);
}

const lh_array_t *
lh_web_js_vm_get_vars(const lh_web_js_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->vars);
}

lh_array_t *
lh_web_js_vm_get_vars_mut(lh_web_js_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->vars);
}

const lh_array_t *
lh_web_js_vm_get_locals(const lh_web_js_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->locals);
}

lh_array_t *
lh_web_js_vm_get_locals_mut(lh_web_js_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->locals);
}

const lh_array_t *
lh_web_js_vm_get_frames(const lh_web_js_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->frames);
}

lh_array_t *
lh_web_js_vm_get_frames_mut(lh_web_js_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->frames);
}

const lh_array_t *
lh_web_js_vm_get_objects(const lh_web_js_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->objects);
}

lh_array_t *
lh_web_js_vm_get_objects_mut(lh_web_js_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->objects);
}

const lh_array_t *
lh_web_js_vm_get_natives(const lh_web_js_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->natives);
}

lh_array_t *
lh_web_js_vm_get_natives_mut(lh_web_js_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->natives);
}

const lh_array_t *
lh_web_js_vm_get_local_upvals(const lh_web_js_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->local_upvals);
}

lh_array_t *
lh_web_js_vm_get_local_upvals_mut(lh_web_js_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->local_upvals);
}

const lh_array_t *
lh_web_js_vm_get_upvalues(const lh_web_js_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->upvalues);
}

lh_array_t *
lh_web_js_vm_get_upvalues_mut(lh_web_js_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->upvalues);
}

const lh_array_t *
lh_web_js_vm_get_closures(const lh_web_js_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->closures);
}

lh_array_t *
lh_web_js_vm_get_closures_mut(lh_web_js_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->closures);
}

const lh_array_t *
lh_web_js_vm_get_trys(const lh_web_js_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->trys);
}

lh_array_t *
lh_web_js_vm_get_trys_mut(lh_web_js_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->trys);
}

const lh_web_js_value_t *
lh_web_js_vm_get_result(const lh_web_js_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->result);
}

lh_web_js_value_t *
lh_web_js_vm_get_result_mut(lh_web_js_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->result);
}

lh_bool_t
lh_web_js_vm_has_error(const lh_web_js_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return self->has_error;
}

lh_void
lh_web_js_vm_set_has_error(lh_web_js_vm_t *self, lh_bool_t has_error)
{
    lh_assert_runtime_ref(self);
    self->has_error = has_error;
}

lh_usize_t
lh_web_js_vm_get_gc_threshold(const lh_web_js_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return self->gc_threshold;
}

lh_void
lh_web_js_vm_set_gc_threshold(lh_web_js_vm_t *self, lh_usize_t gc_threshold)
{
    lh_assert_runtime_ref(self);
    self->gc_threshold = gc_threshold;
}

lh_void
lh_web_js_vm_init(lh_web_js_vm_t *self, const lh_web_js_vm_program_t *program)
{
    lh_web_js_vm_set_program(self, program);
    lh_web_js_vm_set_has_error(self, lh_bool_false);
    lh_web_js_vm_set_gc_threshold(self, 256U);
    lh_web_js_value_init(lh_web_js_vm_get_result_mut(self));

    lh_array_init(lh_web_js_vm_get_stack_mut(self), sizeof(lh_web_js_value_t));
    lh_array_init(lh_web_js_vm_get_locals_mut(self), sizeof(lh_web_js_value_t));
    lh_array_init(lh_web_js_vm_get_local_upvals_mut(self), sizeof(lh_usize_t));
    lh_array_init(lh_web_js_vm_get_frames_mut(self), sizeof(lh_web_js_vm_frame_t));
    lh_array_init(lh_web_js_vm_get_trys_mut(self), sizeof(lh_web_js_vm_try_t));
    lh_array_init(lh_web_js_vm_get_upvalues_mut(self), sizeof(lh_web_js_value_t));
    lh_array_init(lh_web_js_vm_get_closures_mut(self), sizeof(lh_web_js_vm_closure_t));
    lh_array_init(lh_web_js_vm_get_objects_mut(self), sizeof(lh_web_js_object_t *));
    lh_array_init(lh_web_js_vm_get_natives_mut(self), sizeof(lh_web_js_vm_native_entry_t));
    lh_array_t *vars = lh_web_js_vm_get_vars_mut(self);
    lh_array_init(vars, sizeof(lh_web_js_value_t));

    if (lh_null_ne(program))
    {
        lh_vm_init(lh_web_js_vm_get_vm_mut(self), lh_web_js_vm_program_get_code_data(program),
                   lh_web_js_vm_program_get_code_size(program));
        const lh_usize_t nvars = lh_web_js_vm_program_get_var_count(program);
        for (lh_usize_t i = 0U; i < nvars; ++i)
        {
            lh_web_js_value_t undef;
            lh_web_js_value_init(lh_addr_of(undef));
            lh_array_push_back(vars, lh_addr_of(undef));
        }
    }
    else
    {
        lh_vm_init(lh_web_js_vm_get_vm_mut(self), lh_null, 0U);
    }
}

lh_void
lh_web_js_vm_deinit(lh_web_js_vm_t *self)
{
    lh_array_t *stack = lh_web_js_vm_get_stack_mut(self);
    lh_web_js_value_t *s_data = lh_cast_static(lh_web_js_value_t *, lh_array_get_data(stack));
    const lh_usize_t s_count = lh_array_get_size(stack);
    for (lh_usize_t i = 0U; i < s_count; ++i)
    {
        lh_web_js_value_deinit(lh_addr_of(s_data[i]));
    }
    lh_array_deinit(stack);

    lh_array_t *vars = lh_web_js_vm_get_vars_mut(self);
    lh_web_js_value_t *v_data = lh_cast_static(lh_web_js_value_t *, lh_array_get_data(vars));
    const lh_usize_t v_count = lh_array_get_size(vars);
    for (lh_usize_t i = 0U; i < v_count; ++i)
    {
        lh_web_js_value_deinit(lh_addr_of(v_data[i]));
    }
    lh_array_deinit(vars);

    lh_array_t *locals = lh_web_js_vm_get_locals_mut(self);
    lh_web_js_value_t *l_data = lh_cast_static(lh_web_js_value_t *, lh_array_get_data(locals));
    const lh_usize_t l_count = lh_array_get_size(locals);
    for (lh_usize_t i = 0U; i < l_count; ++i)
    {
        lh_web_js_value_deinit(lh_addr_of(l_data[i]));
    }
    lh_array_deinit(locals);

    lh_array_t *frames = lh_web_js_vm_get_frames_mut(self);
    lh_web_js_vm_frame_t *f_data =
        lh_cast_static(lh_web_js_vm_frame_t *, lh_array_get_data(frames));
    const lh_usize_t f_count = lh_array_get_size(frames);
    for (lh_usize_t i = 0U; i < f_count; ++i)
    {
        lh_web_js_value_deinit(lh_web_js_vm_frame_get_this_mut(lh_addr_of(f_data[i])));
    }
    lh_array_deinit(frames);
    lh_array_deinit(lh_web_js_vm_get_trys_mut(self));
    lh_array_deinit(lh_web_js_vm_get_local_upvals_mut(self));

    lh_array_t *upvalues = lh_web_js_vm_get_upvalues_mut(self);
    lh_web_js_value_t *u_data = lh_cast_static(lh_web_js_value_t *, lh_array_get_data(upvalues));
    const lh_usize_t u_count = lh_array_get_size(upvalues);
    for (lh_usize_t i = 0U; i < u_count; ++i)
    {
        lh_web_js_value_deinit(lh_addr_of(u_data[i]));
    }
    lh_array_deinit(upvalues);

    lh_array_t *closures = lh_web_js_vm_get_closures_mut(self);
    lh_web_js_vm_closure_t *c_data =
        lh_cast_static(lh_web_js_vm_closure_t *, lh_array_get_data(closures));
    const lh_usize_t c_count = lh_array_get_size(closures);
    for (lh_usize_t i = 0U; i < c_count; ++i)
    {
        lh_web_js_vm_closure_deinit(lh_addr_of(c_data[i]));
    }
    lh_array_deinit(closures);

    lh_array_t *objects = lh_web_js_vm_get_objects_mut(self);
    lh_web_js_object_t **o_data =
        lh_cast_static(lh_web_js_object_t **, lh_array_get_data(objects));
    const lh_usize_t o_count = lh_array_get_size(objects);
    for (lh_usize_t i = 0U; i < o_count; ++i)
    {
        lh_web_js_object_destroy(o_data[i]);
    }
    lh_array_deinit(objects);
    lh_array_deinit(lh_web_js_vm_get_natives_mut(self));

    lh_web_js_value_deinit(lh_web_js_vm_get_result_mut(self));
}

lh_void
lh_web_js_vm_pop_frame_locals(lh_web_js_vm_t *self, lh_web_js_vm_frame_t *frame)
{
    lh_web_js_value_deinit(lh_web_js_vm_frame_get_this_mut(frame));
    lh_array_t *locals = lh_web_js_vm_get_locals_mut(self);
    lh_array_t *local_upvals = lh_web_js_vm_get_local_upvals_mut(self);
    const lh_usize_t lcount = lh_web_js_vm_frame_get_local_count(frame);
    for (lh_usize_t i = 0U; i < lcount; ++i)
    {
        lh_web_js_value_t tmp;
        lh_web_js_value_init(lh_addr_of(tmp));
        if (lh_array_get_size(locals) > 0U)
        {
            lh_web_js_value_deinit(lh_addr_of(tmp));
            lh_array_pop_back(locals, lh_addr_of(tmp));
        }
        lh_web_js_value_deinit(lh_addr_of(tmp));
        if (lh_array_get_size(local_upvals) > 0U)
        {
            lh_usize_t u_tmp = 0U;
            lh_array_pop_back(local_upvals, lh_addr_of(u_tmp));
        }
    }
}

lh_void
lh_web_js_vm_push(lh_web_js_vm_t *self, const lh_web_js_value_t *value)
{
    lh_web_js_value_t copy;
    lh_web_js_value_init(lh_addr_of(copy));
    lh_web_js_value_assign(lh_addr_of(copy), value);
    lh_array_push_back(lh_web_js_vm_get_stack_mut(self), lh_addr_of(copy));
}

lh_bool_t
lh_web_js_vm_try_pop(lh_web_js_vm_t *self, lh_web_js_value_t *out)
{
    lh_array_t *stack = lh_web_js_vm_get_stack_mut(self);
    lh_return_if(lh_array_is_empty(stack), lh_bool_false);
    lh_web_js_value_deinit(out);
    lh_array_pop_back(stack, out);
    return lh_bool_true;
}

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

lh_web_js_object_t *
lh_web_js_vm_new_object(lh_web_js_vm_t *self, lh_bool_t is_array)
{
    lh_array_t *objects = lh_web_js_vm_get_objects_mut(self);
    if (lh_array_get_size(objects) >= lh_web_js_vm_get_gc_threshold(self))
    {
        lh_web_js_vm_gc(self);
    }
    lh_web_js_object_t *obj = lh_web_js_object_create(is_array);
    lh_array_push_back(objects, lh_addr_of(obj));
    return obj;
}

lh_bool_t
lh_web_js_vm_try_bind_native(lh_web_js_vm_t *self, lh_str_view_t name, lh_web_js_vm_native_cb fn,
                             lh_ptr context)
{
    lh_return_if(lh_null_eq(self) || lh_null_eq(fn), lh_bool_false);
    const lh_web_js_vm_program_t *program = lh_web_js_vm_get_program(self);
    lh_return_if(lh_null_eq(program), lh_bool_false);

    const lh_array_t *names = lh_web_js_vm_program_get_names(program);
    const lh_str_t *n_data = lh_cast_static(const lh_str_t *, lh_array_get_data(names));
    const lh_usize_t n_count = lh_array_get_size(names);
    lh_usize_t slot = n_count;
    for (lh_usize_t i = 0U; i < n_count; ++i)
    {
        lh_str_view_t existing;
        lh_str_as_view(lh_addr_of(n_data[i]), lh_addr_of(existing));
        if (lh_str_view_equals(lh_addr_of(existing), lh_addr_of(name), lh_bool_false))
        {
            slot = i;
            break;
        }
    }
    lh_return_if(slot == n_count, lh_bool_false);

    lh_array_t *natives = lh_web_js_vm_get_natives_mut(self);
    const lh_usize_t nat_idx = lh_array_get_size(natives);
    lh_web_js_vm_native_entry_t entry;
    entry.fn = fn;
    entry.context = context;
    lh_array_push_back(natives, lh_addr_of(entry));

    lh_web_js_value_t *var_slot =
        lh_cast_static(lh_web_js_value_t *, lh_array_get_data(lh_web_js_vm_get_vars_mut(self))) +
        slot;
    lh_web_js_value_set_kind(var_slot, lh_web_js_value_kind_native);
    lh_web_js_value_set_function(var_slot, nat_idx);
    return lh_bool_true;
}

lh_bool_t
lh_web_js_vm_try_eval_unary(lh_web_js_op_t op, const lh_web_js_value_t *operand,
                            lh_web_js_value_t *out)
{
    switch (op)
    {
    case lh_web_js_op_not:
        lh_web_js_value_make_bool(out, !lh_web_js_value_to_bool(operand));
        return lh_bool_true;
    case lh_web_js_op_bit_not: {
        const lh_s32_t i = lh_cast_static(lh_s32_t, lh_web_js_value_to_number(operand));
        lh_web_js_value_make_number(out, lh_cast_static(lh_real_t, ~i));
        return lh_bool_true;
    }
    case lh_web_js_op_plus:
        lh_web_js_value_make_number(out, lh_web_js_value_to_number(operand));
        return lh_bool_true;
    case lh_web_js_op_minus:
        lh_web_js_value_make_number(out, -lh_web_js_value_to_number(operand));
        return lh_bool_true;
    case lh_web_js_op_void:
        lh_web_js_value_set_undefined(out);
        return lh_bool_true;
    case lh_web_js_op_typeof:
        switch (lh_web_js_value_get_kind(operand))
        {
        case lh_web_js_value_kind_undefined:
            lh_web_js_value_make_string(out, lh_str_view_lit("undefined"));
            return lh_bool_true;
        case lh_web_js_value_kind_bool:
            lh_web_js_value_make_string(out, lh_str_view_lit("boolean"));
            return lh_bool_true;
        case lh_web_js_value_kind_number:
            lh_web_js_value_make_string(out, lh_str_view_lit("number"));
            return lh_bool_true;
        case lh_web_js_value_kind_string:
            lh_web_js_value_make_string(out, lh_str_view_lit("string"));
            return lh_bool_true;
        case lh_web_js_value_kind_null:
        case lh_web_js_value_kind_object:
            lh_web_js_value_make_string(out, lh_str_view_lit("object"));
            return lh_bool_true;
        case lh_web_js_value_kind_function:
            lh_web_js_value_make_string(out, lh_str_view_lit("function"));
            return lh_bool_true;
        default:
            return lh_bool_false;
        }
    default:
        return lh_bool_false;
    }
}

lh_bool_t
lh_web_js_vm_try_eval_binary(lh_web_js_op_t op, const lh_web_js_value_t *left,
                             const lh_web_js_value_t *right, lh_web_js_value_t *out)
{
    if (op == lh_web_js_op_add && (lh_web_js_value_has_kind(left, lh_web_js_value_kind_string) ||
                                   lh_web_js_value_has_kind(right, lh_web_js_value_kind_string)))
    {
        lh_str_t ls;
        lh_str_t rs;
        lh_str_init(lh_addr_of(ls));
        lh_str_init(lh_addr_of(rs));
        const lh_bool_t ok = lh_web_js_value_try_to_string(left, lh_addr_of(ls)) &&
                             lh_web_js_value_try_to_string(right, lh_addr_of(rs));
        if (ok)
        {
            lh_str_append_str(lh_addr_of(ls), lh_addr_of(rs));
            lh_str_view_t joined;
            lh_str_as_view(lh_addr_of(ls), lh_addr_of(joined));
            lh_web_js_value_make_string(out, joined);
        }
        lh_str_deinit(lh_addr_of(ls));
        lh_str_deinit(lh_addr_of(rs));
        return ok;
    }

    switch (op)
    {
    case lh_web_js_op_add:
        lh_web_js_value_make_number(out, lh_web_js_value_to_number(left) +
                                             lh_web_js_value_to_number(right));
        return lh_bool_true;
    case lh_web_js_op_sub:
        lh_web_js_value_make_number(out, lh_web_js_value_to_number(left) -
                                             lh_web_js_value_to_number(right));
        return lh_bool_true;
    case lh_web_js_op_mul:
        lh_web_js_value_make_number(out, lh_web_js_value_to_number(left) *
                                             lh_web_js_value_to_number(right));
        return lh_bool_true;
    case lh_web_js_op_div:
        lh_web_js_value_make_number(out, lh_web_js_value_to_number(left) /
                                             lh_web_js_value_to_number(right));
        return lh_bool_true;
    case lh_web_js_op_mod: {
        const lh_s64_t a = lh_cast_static(lh_s64_t, lh_web_js_value_to_number(left));
        const lh_s64_t b = lh_cast_static(lh_s64_t, lh_web_js_value_to_number(right));
        lh_web_js_value_make_number(out, b == 0 ? lh_web_js_value_nan()
                                                : lh_cast_static(lh_real_t, a % b));
        return lh_bool_true;
    }
    case lh_web_js_op_shl: {
        const lh_s32_t a = lh_cast_static(lh_s32_t, lh_web_js_value_to_number(left));
        const lh_u32_t b = lh_cast_static(lh_u32_t, lh_web_js_value_to_number(right)) & 0x1FU;
        lh_web_js_value_make_number(out, lh_cast_static(lh_real_t, a << b));
        return lh_bool_true;
    }
    case lh_web_js_op_shr: {
        const lh_s32_t a = lh_cast_static(lh_s32_t, lh_web_js_value_to_number(left));
        const lh_u32_t b = lh_cast_static(lh_u32_t, lh_web_js_value_to_number(right)) & 0x1FU;
        lh_web_js_value_make_number(out, lh_cast_static(lh_real_t, a >> b));
        return lh_bool_true;
    }
    case lh_web_js_op_ushr: {
        const lh_u32_t a = lh_cast_static(lh_u32_t, lh_web_js_value_to_number(left));
        const lh_u32_t b = lh_cast_static(lh_u32_t, lh_web_js_value_to_number(right)) & 0x1FU;
        lh_web_js_value_make_number(out, lh_cast_static(lh_real_t, a >> b));
        return lh_bool_true;
    }
    case lh_web_js_op_bit_and: {
        const lh_s32_t a = lh_cast_static(lh_s32_t, lh_web_js_value_to_number(left));
        const lh_s32_t b = lh_cast_static(lh_s32_t, lh_web_js_value_to_number(right));
        lh_web_js_value_make_number(out, lh_cast_static(lh_real_t, a & b));
        return lh_bool_true;
    }
    case lh_web_js_op_bit_xor: {
        const lh_s32_t a = lh_cast_static(lh_s32_t, lh_web_js_value_to_number(left));
        const lh_s32_t b = lh_cast_static(lh_s32_t, lh_web_js_value_to_number(right));
        lh_web_js_value_make_number(out, lh_cast_static(lh_real_t, a ^ b));
        return lh_bool_true;
    }
    case lh_web_js_op_bit_or: {
        const lh_s32_t a = lh_cast_static(lh_s32_t, lh_web_js_value_to_number(left));
        const lh_s32_t b = lh_cast_static(lh_s32_t, lh_web_js_value_to_number(right));
        lh_web_js_value_make_number(out, lh_cast_static(lh_real_t, a | b));
        return lh_bool_true;
    }
    case lh_web_js_op_lt:
        lh_web_js_value_make_bool(out, lh_web_js_value_to_number(left) <
                                           lh_web_js_value_to_number(right));
        return lh_bool_true;
    case lh_web_js_op_gt:
        lh_web_js_value_make_bool(out, lh_web_js_value_to_number(left) >
                                           lh_web_js_value_to_number(right));
        return lh_bool_true;
    case lh_web_js_op_le:
        lh_web_js_value_make_bool(out, lh_web_js_value_to_number(left) <=
                                           lh_web_js_value_to_number(right));
        return lh_bool_true;
    case lh_web_js_op_ge:
        lh_web_js_value_make_bool(out, lh_web_js_value_to_number(left) >=
                                           lh_web_js_value_to_number(right));
        return lh_bool_true;
    case lh_web_js_op_eq:
        lh_web_js_value_make_bool(out, lh_web_js_value_equals(left, right));
        return lh_bool_true;
    case lh_web_js_op_ne:
        lh_web_js_value_make_bool(out, !lh_web_js_value_equals(left, right));
        return lh_bool_true;
    case lh_web_js_op_strict_eq:
        lh_web_js_value_make_bool(out, lh_web_js_value_strict_equals(left, right));
        return lh_bool_true;
    case lh_web_js_op_strict_ne:
        lh_web_js_value_make_bool(out, !lh_web_js_value_strict_equals(left, right));
        return lh_bool_true;
    default:
        return lh_bool_false;
    }
}

lh_vm_result_t
lh_web_js_vm_invoke(lh_web_js_vm_t *self, const lh_web_js_value_t *callee,
                    const lh_web_js_value_t *this_val, const lh_web_js_value_t *args,
                    lh_usize_t argc, lh_usize_t pop_count, lh_u32_t return_pc, lh_usize_t *next_pc)
{
    if (lh_web_js_value_has_kind(callee, lh_web_js_value_kind_native))
    {
        const lh_usize_t nat_idx = lh_web_js_value_get_function(callee);
        const lh_array_t *natives = lh_web_js_vm_get_natives(self);
        lh_return_if(nat_idx >= lh_array_get_size(natives), lh_vm_result_fault);
        const lh_web_js_vm_native_entry_t *entry = lh_cast_static(
            const lh_web_js_vm_native_entry_t *, lh_array_get_ptr(natives, nat_idx));

        lh_web_js_value_t ret;
        lh_web_js_value_init(lh_addr_of(ret));
        const lh_bool_t ok = entry->fn(entry->context, args, argc, lh_addr_of(ret));

        for (lh_usize_t i = 0U; i < pop_count; ++i)
        {
            lh_web_js_value_t tmp;
            lh_web_js_value_init(lh_addr_of(tmp));
            lh_web_js_vm_try_pop(self, lh_addr_of(tmp));
            lh_web_js_value_deinit(lh_addr_of(tmp));
        }
        if (ok)
        {
            lh_web_js_vm_push(self, lh_addr_of(ret));
        }
        lh_web_js_value_deinit(lh_addr_of(ret));
        lh_return_ifn(ok, lh_vm_result_fault);
        *next_pc = return_pc;
        return lh_vm_result_continue;
    }

    lh_return_ifn(lh_web_js_value_has_kind(callee, lh_web_js_value_kind_function),
                  lh_vm_result_fault);
    const lh_usize_t closure_idx = lh_web_js_value_get_function(callee);
    const lh_array_t *closures = lh_web_js_vm_get_closures(self);
    lh_return_if(closure_idx >= lh_array_get_size(closures), lh_vm_result_fault);
    const lh_web_js_vm_closure_t *closure =
        lh_cast_static(const lh_web_js_vm_closure_t *, lh_array_get_ptr(closures, closure_idx));
    const lh_web_js_vm_fn_t *fn =
        lh_web_js_vm_program_get_fn(lh_web_js_vm_get_program(self), closure->fn_idx);
    lh_return_if(lh_null_eq(fn), lh_vm_result_fault);

    lh_array_t *locals = lh_web_js_vm_get_locals_mut(self);
    lh_array_t *local_upvals = lh_web_js_vm_get_local_upvals_mut(self);
    const lh_usize_t local_base = lh_array_get_size(locals);
    const lh_usize_t local_count = lh_web_js_vm_fn_get_local_count(fn);
    const lh_usize_t arity = lh_web_js_vm_fn_get_arity(fn);

    lh_web_js_vm_frame_t frame;
    lh_web_js_vm_frame_set_return_pc(lh_addr_of(frame), return_pc);
    lh_web_js_vm_frame_set_local_base(lh_addr_of(frame), local_base);
    lh_web_js_vm_frame_set_local_count(lh_addr_of(frame), local_count);
    lh_web_js_vm_frame_set_closure_idx(lh_addr_of(frame), closure_idx);
    lh_web_js_value_init(lh_web_js_vm_frame_get_this_mut(lh_addr_of(frame)));
    if (lh_null_ne(this_val))
    {
        lh_web_js_value_assign(lh_web_js_vm_frame_get_this_mut(lh_addr_of(frame)), this_val);
    }
    lh_array_push_back(lh_web_js_vm_get_frames_mut(self), lh_addr_of(frame));

    for (lh_usize_t i = 0U; i < local_count; ++i)
    {
        lh_web_js_value_t slot_val;
        lh_web_js_value_init(lh_addr_of(slot_val));
        if (i < arity && i < argc)
        {
            lh_web_js_value_assign(lh_addr_of(slot_val), lh_addr_of(args[i]));
        }
        lh_array_push_back(locals, lh_addr_of(slot_val));
        const lh_usize_t none = LH_USIZE_T_MAX;
        lh_array_push_back(local_upvals, lh_addr_of(none));
    }

    for (lh_usize_t i = 0U; i < pop_count; ++i)
    {
        lh_web_js_value_t tmp;
        lh_web_js_value_init(lh_addr_of(tmp));
        lh_web_js_vm_try_pop(self, lh_addr_of(tmp));
        lh_web_js_value_deinit(lh_addr_of(tmp));
    }

    *next_pc = lh_web_js_vm_fn_get_entry(fn);
    return lh_vm_result_continue;
}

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

lh_vm_result_t
lh_web_js_vm_step(lh_ptr context, const lh_byte_t *instruction, lh_usize_t remaining,
                  lh_usize_t *next_pc)
{
    lh_web_js_vm_t *self = lh_cast_static(lh_web_js_vm_t *, context);
    lh_return_if(lh_null_eq(self) || remaining == 0U, lh_vm_result_fault);

    const lh_web_js_vm_opcode_t op = lh_cast_static(lh_web_js_vm_opcode_t, instruction[0]);
    switch (op)
    {
    case lh_web_js_vm_opcode_halt:
        *next_pc += 1U;
        return lh_vm_result_halt;

    case lh_web_js_vm_opcode_push_const: {
        lh_return_if(remaining < 3U, lh_vm_result_fault);
        const lh_u16_t idx =
            lh_cast_static(lh_u16_t, instruction[1]) |
            lh_cast_static(lh_u16_t, lh_cast_static(lh_u16_t, instruction[2]) << 8U);
        const lh_web_js_value_t *c =
            lh_web_js_vm_program_get_const(lh_web_js_vm_get_program(self), idx);
        lh_return_if(lh_null_eq(c), lh_vm_result_fault);
        lh_web_js_vm_push(self, c);
        *next_pc += 3U;
        return lh_vm_result_continue;
    }

    case lh_web_js_vm_opcode_push_undefined:
    case lh_web_js_vm_opcode_push_null:
    case lh_web_js_vm_opcode_push_true:
    case lh_web_js_vm_opcode_push_false: {
        lh_web_js_value_t v;
        lh_web_js_value_init(lh_addr_of(v));
        if (op == lh_web_js_vm_opcode_push_null)
        {
            lh_web_js_value_set_null(lh_addr_of(v));
        }
        else if (op == lh_web_js_vm_opcode_push_true)
        {
            lh_web_js_value_make_bool(lh_addr_of(v), lh_bool_true);
        }
        else if (op == lh_web_js_vm_opcode_push_false)
        {
            lh_web_js_value_make_bool(lh_addr_of(v), lh_bool_false);
        }
        lh_web_js_vm_push(self, lh_addr_of(v));
        lh_web_js_value_deinit(lh_addr_of(v));
        *next_pc += 1U;
        return lh_vm_result_continue;
    }

    case lh_web_js_vm_opcode_pop: {
        lh_web_js_value_t v;
        lh_web_js_value_init(lh_addr_of(v));
        const lh_bool_t ok = lh_web_js_vm_try_pop(self, lh_addr_of(v));
        lh_web_js_value_deinit(lh_addr_of(v));
        lh_return_ifn(ok, lh_vm_result_fault);
        *next_pc += 1U;
        return lh_vm_result_continue;
    }

    case lh_web_js_vm_opcode_dup: {
        const lh_array_t *stack = lh_web_js_vm_get_stack(self);
        const lh_usize_t size = lh_array_get_size(stack);
        lh_return_if(size == 0U, lh_vm_result_fault);
        const lh_web_js_value_t *top =
            lh_cast_static(const lh_web_js_value_t *, lh_array_get_ptr(stack, size - 1U));
        lh_web_js_vm_push(self, top);
        *next_pc += 1U;
        return lh_vm_result_continue;
    }

    case lh_web_js_vm_opcode_load_var: {
        lh_return_if(remaining < 3U, lh_vm_result_fault);
        const lh_u16_t slot =
            lh_cast_static(lh_u16_t, instruction[1]) |
            lh_cast_static(lh_u16_t, lh_cast_static(lh_u16_t, instruction[2]) << 8U);
        const lh_array_t *vars = lh_web_js_vm_get_vars(self);
        lh_return_if(slot >= lh_array_get_size(vars), lh_vm_result_fault);
        const lh_web_js_value_t *v =
            lh_cast_static(const lh_web_js_value_t *, lh_array_get_ptr(vars, slot));
        lh_web_js_vm_push(self, v);
        *next_pc += 3U;
        return lh_vm_result_continue;
    }

    case lh_web_js_vm_opcode_store_var: {
        lh_return_if(remaining < 3U, lh_vm_result_fault);
        const lh_u16_t slot =
            lh_cast_static(lh_u16_t, instruction[1]) |
            lh_cast_static(lh_u16_t, lh_cast_static(lh_u16_t, instruction[2]) << 8U);
        lh_array_t *vars = lh_web_js_vm_get_vars_mut(self);
        const lh_array_t *stack = lh_web_js_vm_get_stack(self);
        const lh_usize_t ssize = lh_array_get_size(stack);
        lh_return_if(slot >= lh_array_get_size(vars) || ssize == 0U, lh_vm_result_fault);
        const lh_web_js_value_t *top =
            lh_cast_static(const lh_web_js_value_t *, lh_array_get_ptr(stack, ssize - 1U));
        lh_web_js_value_t *dst =
            lh_cast_static(lh_web_js_value_t *, lh_array_get_data(vars)) + slot;
        lh_web_js_value_assign(dst, top);
        *next_pc += 3U;
        return lh_vm_result_continue;
    }

    case lh_web_js_vm_opcode_unary: {
        lh_return_if(remaining < 2U, lh_vm_result_fault);
        lh_web_js_value_t a;
        lh_web_js_value_t out;
        lh_web_js_value_init(lh_addr_of(a));
        lh_web_js_value_init(lh_addr_of(out));
        lh_bool_t ok = lh_web_js_vm_try_pop(self, lh_addr_of(a));
        if (ok)
        {
            ok = lh_web_js_vm_try_eval_unary(lh_cast_static(lh_web_js_op_t, instruction[1]),
                                             lh_addr_of(a), lh_addr_of(out));
        }
        if (ok)
        {
            lh_web_js_vm_push(self, lh_addr_of(out));
        }
        lh_web_js_value_deinit(lh_addr_of(a));
        lh_web_js_value_deinit(lh_addr_of(out));
        lh_return_ifn(ok, lh_vm_result_fault);
        *next_pc += 2U;
        return lh_vm_result_continue;
    }

    case lh_web_js_vm_opcode_binary: {
        lh_return_if(remaining < 2U, lh_vm_result_fault);
        lh_web_js_value_t b;
        lh_web_js_value_t a;
        lh_web_js_value_t out;
        lh_web_js_value_init(lh_addr_of(b));
        lh_web_js_value_init(lh_addr_of(a));
        lh_web_js_value_init(lh_addr_of(out));
        lh_bool_t ok = lh_web_js_vm_try_pop(self, lh_addr_of(b)) &&
                       lh_web_js_vm_try_pop(self, lh_addr_of(a));
        if (ok)
        {
            ok = lh_web_js_vm_try_eval_binary(lh_cast_static(lh_web_js_op_t, instruction[1]),
                                              lh_addr_of(a), lh_addr_of(b), lh_addr_of(out));
        }
        if (ok)
        {
            lh_web_js_vm_push(self, lh_addr_of(out));
        }
        lh_web_js_value_deinit(lh_addr_of(b));
        lh_web_js_value_deinit(lh_addr_of(a));
        lh_web_js_value_deinit(lh_addr_of(out));
        lh_return_ifn(ok, lh_vm_result_fault);
        *next_pc += 2U;
        return lh_vm_result_continue;
    }

    case lh_web_js_vm_opcode_jump: {
        lh_return_if(remaining < 5U, lh_vm_result_fault);
        const lh_u32_t target =
            lh_cast_static(lh_u32_t, instruction[1]) |
            (lh_cast_static(lh_u32_t, instruction[2]) << 8U) |
            (lh_cast_static(lh_u32_t, instruction[3]) << 16U) |
            (lh_cast_static(lh_u32_t, instruction[4]) << 24U);
        *next_pc = target;
        return lh_vm_result_continue;
    }

    case lh_web_js_vm_opcode_jump_if_false:
    case lh_web_js_vm_opcode_jump_if_true: {
        lh_return_if(remaining < 5U, lh_vm_result_fault);
        lh_web_js_value_t cond;
        lh_web_js_value_init(lh_addr_of(cond));
        const lh_bool_t ok = lh_web_js_vm_try_pop(self, lh_addr_of(cond));
        const lh_bool_t truthy = ok ? lh_web_js_value_to_bool(lh_addr_of(cond)) : lh_bool_false;
        lh_web_js_value_deinit(lh_addr_of(cond));
        lh_return_ifn(ok, lh_vm_result_fault);

        const lh_bool_t take =
            op == lh_web_js_vm_opcode_jump_if_true ? truthy : !truthy;
        if (take)
        {
            *next_pc = lh_cast_static(lh_u32_t, instruction[1]) |
                       (lh_cast_static(lh_u32_t, instruction[2]) << 8U) |
                       (lh_cast_static(lh_u32_t, instruction[3]) << 16U) |
                       (lh_cast_static(lh_u32_t, instruction[4]) << 24U);
        }
        else
        {
            *next_pc += 5U;
        }
        return lh_vm_result_continue;
    }

    case lh_web_js_vm_opcode_return: {
        lh_web_js_value_t rv;
        lh_web_js_value_init(lh_addr_of(rv));
        if (!lh_web_js_vm_try_pop(self, lh_addr_of(rv)))
        {
            lh_web_js_value_set_undefined(lh_addr_of(rv));
        }

        lh_array_t *frames = lh_web_js_vm_get_frames_mut(self);
        if (lh_array_is_empty(frames))
        {
            lh_web_js_value_assign(lh_web_js_vm_get_result_mut(self), lh_addr_of(rv));
            lh_web_js_value_deinit(lh_addr_of(rv));
            *next_pc += 1U;
            return lh_vm_result_halt;
        }

        lh_web_js_vm_frame_t frame;
        lh_array_pop_back(frames, lh_addr_of(frame));
        lh_array_t *trys = lh_web_js_vm_get_trys_mut(self);
        const lh_usize_t new_depth = lh_array_get_size(frames);
        while (!lh_array_is_empty(trys))
        {
            const lh_usize_t tsize = lh_array_get_size(trys);
            const lh_web_js_vm_try_t *top_try =
                lh_cast_static(const lh_web_js_vm_try_t *, lh_array_get_ptr(trys, tsize - 1U));
            if (top_try->frame_depth <= new_depth)
            {
                break;
            }
            lh_web_js_vm_try_t popped_try;
            lh_array_pop_back(trys, lh_addr_of(popped_try));
        }
        lh_web_js_vm_pop_frame_locals(self, lh_addr_of(frame));

        lh_web_js_vm_push(self, lh_addr_of(rv));
        lh_web_js_value_deinit(lh_addr_of(rv));
        *next_pc = lh_web_js_vm_frame_get_return_pc(lh_addr_of(frame));
        return lh_vm_result_continue;
    }

    case lh_web_js_vm_opcode_make_fn: {
        lh_return_if(remaining < 3U, lh_vm_result_fault);
        const lh_u16_t fn_idx =
            lh_cast_static(lh_u16_t, instruction[1]) |
            lh_cast_static(lh_u16_t, lh_cast_static(lh_u16_t, instruction[2]) << 8U);
        const lh_web_js_vm_program_t *program = lh_web_js_vm_get_program(self);
        const lh_web_js_vm_fn_t *fn = lh_web_js_vm_program_get_fn(program, fn_idx);
        lh_return_if(lh_null_eq(fn), lh_vm_result_fault);

        lh_web_js_vm_closure_t closure;
        lh_web_js_vm_closure_init(lh_addr_of(closure), fn_idx);

        const lh_u16_t u_begin = lh_web_js_vm_fn_get_upval_begin(fn);
        const lh_u16_t u_count = lh_web_js_vm_fn_get_upval_count(fn);
        if (u_count > 0U)
        {
            const lh_array_t *frames = lh_web_js_vm_get_frames(self);
            const lh_usize_t fsize = lh_array_get_size(frames);
            if (fsize == 0U)
            {
                lh_web_js_vm_closure_deinit(lh_addr_of(closure));
                return lh_vm_result_fault;
            }
            const lh_web_js_vm_frame_t *cur_frame =
                lh_cast_static(const lh_web_js_vm_frame_t *, lh_array_get_ptr(frames, fsize - 1U));
            const lh_web_js_vm_upvalue_desc_t *descs = lh_cast_static(
                const lh_web_js_vm_upvalue_desc_t *,
                lh_array_get_data(lh_web_js_vm_program_get_upvals(program)));
            lh_array_t *locals = lh_web_js_vm_get_locals_mut(self);
            lh_array_t *local_upvals = lh_web_js_vm_get_local_upvals_mut(self);
            lh_array_t *upvalues = lh_web_js_vm_get_upvalues_mut(self);

            for (lh_u16_t i = 0U; i < u_count; ++i)
            {
                const lh_web_js_vm_upvalue_desc_t *desc = lh_addr_of(descs[u_begin + i]);
                lh_usize_t cell_idx = LH_USIZE_T_MAX;
                if (desc->is_local)
                {
                    const lh_usize_t abs_slot =
                        lh_web_js_vm_frame_get_local_base(cur_frame) + desc->index;
                    lh_usize_t *lu =
                        lh_cast_static(lh_usize_t *, lh_array_get_data(local_upvals)) + abs_slot;
                    if (*lu == LH_USIZE_T_MAX)
                    {
                        lh_web_js_value_t boxed;
                        lh_web_js_value_init(lh_addr_of(boxed));
                        const lh_web_js_value_t *src = lh_cast_static(
                            const lh_web_js_value_t *, lh_array_get_ptr(locals, abs_slot));
                        lh_web_js_value_assign(lh_addr_of(boxed), src);
                        *lu = lh_array_get_size(upvalues);
                        lh_array_push_back(upvalues, lh_addr_of(boxed));
                    }
                    cell_idx = *lu;
                }
                else
                {
                    const lh_usize_t cur_cidx = lh_web_js_vm_frame_get_closure_idx(cur_frame);
                    const lh_web_js_vm_closure_t *cur_closure =
                        lh_cast_static(const lh_web_js_vm_closure_t *,
                                       lh_array_get_ptr(lh_web_js_vm_get_closures(self), cur_cidx));
                    cell_idx = *lh_cast_static(
                        const lh_usize_t *,
                        lh_array_get_ptr(lh_addr_of(cur_closure->upvals), desc->index));
                }
                lh_array_push_back(lh_addr_of(closure.upvals), lh_addr_of(cell_idx));
            }
        }

        lh_array_t *closures = lh_web_js_vm_get_closures_mut(self);
        const lh_usize_t closure_idx = lh_array_get_size(closures);
        lh_array_push_back(closures, lh_addr_of(closure));

        lh_web_js_value_t v;
        lh_web_js_value_init(lh_addr_of(v));
        lh_web_js_value_make_function(lh_addr_of(v), closure_idx);
        lh_web_js_vm_push(self, lh_addr_of(v));
        lh_web_js_value_deinit(lh_addr_of(v));
        *next_pc += 3U;
        return lh_vm_result_continue;
    }

    case lh_web_js_vm_opcode_call: {
        lh_return_if(remaining < 2U, lh_vm_result_fault);
        const lh_usize_t argc = instruction[1];
        const lh_array_t *stack = lh_web_js_vm_get_stack(self);
        const lh_usize_t ssize = lh_array_get_size(stack);
        lh_return_if(ssize < argc + 1U, lh_vm_result_fault);

        const lh_usize_t callee_idx = ssize - argc - 1U;
        const lh_web_js_value_t *s_data =
            lh_cast_static(const lh_web_js_value_t *, lh_array_get_data(stack));
        const lh_web_js_value_t *callee = lh_addr_of(s_data[callee_idx]);
        const lh_web_js_value_t *args = argc > 0U ? lh_addr_of(s_data[callee_idx + 1U]) : lh_null;
        return lh_web_js_vm_invoke(self, callee, lh_null, args, argc, argc + 1U,
                                   lh_cast_static(lh_u32_t, *next_pc + 2U), next_pc);
    }

    case lh_web_js_vm_opcode_push_this: {
        const lh_array_t *frames = lh_web_js_vm_get_frames(self);
        const lh_usize_t fsize = lh_array_get_size(frames);
        if (fsize == 0U)
        {
            lh_web_js_value_t undef;
            lh_web_js_value_init(lh_addr_of(undef));
            lh_web_js_vm_push(self, lh_addr_of(undef));
            lh_web_js_value_deinit(lh_addr_of(undef));
        }
        else
        {
            const lh_web_js_vm_frame_t *frame =
                lh_cast_static(const lh_web_js_vm_frame_t *, lh_array_get_ptr(frames, fsize - 1U));
            lh_web_js_vm_push(self, lh_web_js_vm_frame_get_this(frame));
        }
        *next_pc += 1U;
        return lh_vm_result_continue;
    }

    case lh_web_js_vm_opcode_call_method: {
        lh_return_if(remaining < 2U, lh_vm_result_fault);
        const lh_usize_t argc = instruction[1];
        const lh_array_t *stack = lh_web_js_vm_get_stack(self);
        const lh_usize_t ssize = lh_array_get_size(stack);
        lh_return_if(ssize < argc + 2U, lh_vm_result_fault);

        const lh_usize_t recv_idx = ssize - argc - 2U;
        const lh_web_js_value_t *s_data =
            lh_cast_static(const lh_web_js_value_t *, lh_array_get_data(stack));
        const lh_web_js_value_t *receiver = lh_addr_of(s_data[recv_idx]);
        const lh_web_js_value_t *callee = lh_addr_of(s_data[recv_idx + 1U]);
        const lh_web_js_value_t *args = argc > 0U ? lh_addr_of(s_data[recv_idx + 2U]) : lh_null;
        return lh_web_js_vm_invoke(self, callee, receiver, args, argc, argc + 2U,
                                   lh_cast_static(lh_u32_t, *next_pc + 2U), next_pc);
    }

    case lh_web_js_vm_opcode_call_prop: {
        lh_return_if(remaining < 4U, lh_vm_result_fault);
        const lh_u16_t name_idx =
            lh_cast_static(lh_u16_t, instruction[1]) |
            lh_cast_static(lh_u16_t, lh_cast_static(lh_u16_t, instruction[2]) << 8U);
        const lh_usize_t argc = instruction[3];

        const lh_web_js_value_t *key =
            lh_web_js_vm_program_get_const(lh_web_js_vm_get_program(self), name_idx);
        lh_return_if(lh_null_eq(key) || !lh_web_js_value_has_kind(key, lh_web_js_value_kind_string),
                     lh_vm_result_fault);
        lh_str_view_t prop_name;
        lh_str_as_view(lh_web_js_value_get_string(key), lh_addr_of(prop_name));

        lh_array_t *stack = lh_web_js_vm_get_stack_mut(self);
        const lh_usize_t ssize = lh_array_get_size(stack);
        lh_return_if(ssize < argc + 1U, lh_vm_result_fault);

        const lh_usize_t recv_idx = ssize - argc - 1U;
        lh_web_js_value_t *s_data =
            lh_cast_static(lh_web_js_value_t *, lh_array_get_data(stack));
        lh_web_js_value_t *receiver = lh_addr_of(s_data[recv_idx]);
        const lh_web_js_value_t *args = argc > 0U ? lh_addr_of(s_data[recv_idx + 1U]) : lh_null;

        if (lh_web_js_value_has_kind(receiver, lh_web_js_value_kind_object))
        {
            const lh_web_js_object_t *obj = lh_web_js_value_get_object(receiver);
            lh_web_js_value_t prop_val;
            lh_web_js_value_init(lh_addr_of(prop_val));
            if (lh_null_ne(obj) &&
                lh_web_js_object_try_get_prop(obj, prop_name, lh_addr_of(prop_val)))
            {
                const lh_vm_result_t res = lh_web_js_vm_invoke(
                    self, lh_addr_of(prop_val), receiver, args, argc, argc + 1U,
                    lh_cast_static(lh_u32_t, *next_pc + 4U), next_pc);
                lh_web_js_value_deinit(lh_addr_of(prop_val));
                return res;
            }
            lh_web_js_value_deinit(lh_addr_of(prop_val));
        }

        lh_web_js_value_t ret;
        lh_web_js_value_init(lh_addr_of(ret));
        const lh_bool_t handled =
            lh_web_js_vm_try_builtin_method(self, receiver, prop_name, args, argc, lh_addr_of(ret));
        for (lh_usize_t i = 0U; i < argc + 1U; ++i)
        {
            lh_web_js_value_t tmp;
            lh_web_js_value_init(lh_addr_of(tmp));
            lh_web_js_vm_try_pop(self, lh_addr_of(tmp));
            lh_web_js_value_deinit(lh_addr_of(tmp));
        }
        if (handled)
        {
            lh_web_js_vm_push(self, lh_addr_of(ret));
            lh_web_js_value_deinit(lh_addr_of(ret));
            *next_pc += 4U;
            return lh_vm_result_continue;
        }
        lh_web_js_value_deinit(lh_addr_of(ret));
        return lh_vm_result_fault;
    }

    case lh_web_js_vm_opcode_load_local: {
        lh_return_if(remaining < 3U, lh_vm_result_fault);
        const lh_array_t *frames = lh_web_js_vm_get_frames(self);
        const lh_usize_t fsize = lh_array_get_size(frames);
        lh_return_if(fsize == 0U, lh_vm_result_fault);
        const lh_web_js_vm_frame_t *frame =
            lh_cast_static(const lh_web_js_vm_frame_t *, lh_array_get_ptr(frames, fsize - 1U));
        const lh_u16_t slot =
            lh_cast_static(lh_u16_t, instruction[1]) |
            lh_cast_static(lh_u16_t, lh_cast_static(lh_u16_t, instruction[2]) << 8U);
        lh_return_if(slot >= lh_web_js_vm_frame_get_local_count(frame), lh_vm_result_fault);
        const lh_usize_t abs_idx = lh_web_js_vm_frame_get_local_base(frame) + slot;
        const lh_usize_t u_idx = *lh_cast_static(
            const lh_usize_t *, lh_array_get_ptr(lh_web_js_vm_get_local_upvals(self), abs_idx));
        const lh_web_js_value_t *v =
            u_idx != LH_USIZE_T_MAX
                ? lh_cast_static(const lh_web_js_value_t *,
                                 lh_array_get_ptr(lh_web_js_vm_get_upvalues(self), u_idx))
                : lh_cast_static(const lh_web_js_value_t *,
                                 lh_array_get_ptr(lh_web_js_vm_get_locals(self), abs_idx));
        lh_web_js_vm_push(self, v);
        *next_pc += 3U;
        return lh_vm_result_continue;
    }

    case lh_web_js_vm_opcode_store_local: {
        lh_return_if(remaining < 3U, lh_vm_result_fault);
        const lh_array_t *frames = lh_web_js_vm_get_frames(self);
        const lh_usize_t fsize = lh_array_get_size(frames);
        lh_return_if(fsize == 0U, lh_vm_result_fault);
        const lh_web_js_vm_frame_t *frame =
            lh_cast_static(const lh_web_js_vm_frame_t *, lh_array_get_ptr(frames, fsize - 1U));
        const lh_u16_t slot =
            lh_cast_static(lh_u16_t, instruction[1]) |
            lh_cast_static(lh_u16_t, lh_cast_static(lh_u16_t, instruction[2]) << 8U);
        lh_array_t *locals = lh_web_js_vm_get_locals_mut(self);
        const lh_array_t *stack = lh_web_js_vm_get_stack(self);
        const lh_usize_t ssize = lh_array_get_size(stack);
        lh_return_if(slot >= lh_web_js_vm_frame_get_local_count(frame) || ssize == 0U,
                     lh_vm_result_fault);
        const lh_web_js_value_t *top =
            lh_cast_static(const lh_web_js_value_t *, lh_array_get_ptr(stack, ssize - 1U));
        const lh_usize_t abs_idx = lh_web_js_vm_frame_get_local_base(frame) + slot;
        const lh_usize_t u_idx = *lh_cast_static(
            const lh_usize_t *, lh_array_get_ptr(lh_web_js_vm_get_local_upvals(self), abs_idx));
        lh_web_js_value_t *dst =
            u_idx != LH_USIZE_T_MAX
                ? lh_cast_static(lh_web_js_value_t *,
                                 lh_array_get_data(lh_web_js_vm_get_upvalues_mut(self))) +
                      u_idx
                : lh_cast_static(lh_web_js_value_t *, lh_array_get_data(locals)) + abs_idx;
        lh_web_js_value_assign(dst, top);
        *next_pc += 3U;
        return lh_vm_result_continue;
    }

    case lh_web_js_vm_opcode_load_upvalue: {
        lh_return_if(remaining < 3U, lh_vm_result_fault);
        const lh_array_t *frames = lh_web_js_vm_get_frames(self);
        const lh_usize_t fsize = lh_array_get_size(frames);
        lh_return_if(fsize == 0U, lh_vm_result_fault);
        const lh_web_js_vm_frame_t *frame =
            lh_cast_static(const lh_web_js_vm_frame_t *, lh_array_get_ptr(frames, fsize - 1U));
        const lh_usize_t cidx = lh_web_js_vm_frame_get_closure_idx(frame);
        const lh_web_js_vm_closure_t *closure = lh_cast_static(
            const lh_web_js_vm_closure_t *, lh_array_get_ptr(lh_web_js_vm_get_closures(self), cidx));
        const lh_u16_t slot =
            lh_cast_static(lh_u16_t, instruction[1]) |
            lh_cast_static(lh_u16_t, lh_cast_static(lh_u16_t, instruction[2]) << 8U);
        lh_return_if(slot >= lh_array_get_size(lh_addr_of(closure->upvals)), lh_vm_result_fault);
        const lh_usize_t u_idx = *lh_cast_static(
            const lh_usize_t *, lh_array_get_ptr(lh_addr_of(closure->upvals), slot));
        const lh_web_js_value_t *v = lh_cast_static(
            const lh_web_js_value_t *, lh_array_get_ptr(lh_web_js_vm_get_upvalues(self), u_idx));
        lh_web_js_vm_push(self, v);
        *next_pc += 3U;
        return lh_vm_result_continue;
    }

    case lh_web_js_vm_opcode_store_upvalue: {
        lh_return_if(remaining < 3U, lh_vm_result_fault);
        const lh_array_t *frames = lh_web_js_vm_get_frames(self);
        const lh_usize_t fsize = lh_array_get_size(frames);
        lh_return_if(fsize == 0U, lh_vm_result_fault);
        const lh_web_js_vm_frame_t *frame =
            lh_cast_static(const lh_web_js_vm_frame_t *, lh_array_get_ptr(frames, fsize - 1U));
        const lh_usize_t cidx = lh_web_js_vm_frame_get_closure_idx(frame);
        const lh_web_js_vm_closure_t *closure = lh_cast_static(
            const lh_web_js_vm_closure_t *, lh_array_get_ptr(lh_web_js_vm_get_closures(self), cidx));
        const lh_u16_t slot =
            lh_cast_static(lh_u16_t, instruction[1]) |
            lh_cast_static(lh_u16_t, lh_cast_static(lh_u16_t, instruction[2]) << 8U);
        const lh_array_t *stack = lh_web_js_vm_get_stack(self);
        const lh_usize_t ssize = lh_array_get_size(stack);
        lh_return_if(slot >= lh_array_get_size(lh_addr_of(closure->upvals)) || ssize == 0U,
                     lh_vm_result_fault);
        const lh_usize_t u_idx = *lh_cast_static(
            const lh_usize_t *, lh_array_get_ptr(lh_addr_of(closure->upvals), slot));
        const lh_web_js_value_t *top =
            lh_cast_static(const lh_web_js_value_t *, lh_array_get_ptr(stack, ssize - 1U));
        lh_web_js_value_t *dst =
            lh_cast_static(lh_web_js_value_t *,
                           lh_array_get_data(lh_web_js_vm_get_upvalues_mut(self))) +
            u_idx;
        lh_web_js_value_assign(dst, top);
        *next_pc += 3U;
        return lh_vm_result_continue;
    }

    case lh_web_js_vm_opcode_push_try: {
        lh_return_if(remaining < 5U, lh_vm_result_fault);
        lh_web_js_vm_try_t entry;
        entry.catch_pc = lh_cast_static(lh_u32_t, instruction[1]) |
                         (lh_cast_static(lh_u32_t, instruction[2]) << 8U) |
                         (lh_cast_static(lh_u32_t, instruction[3]) << 16U) |
                         (lh_cast_static(lh_u32_t, instruction[4]) << 24U);
        entry.stack_len = lh_array_get_size(lh_web_js_vm_get_stack(self));
        entry.frame_depth = lh_array_get_size(lh_web_js_vm_get_frames(self));
        lh_array_push_back(lh_web_js_vm_get_trys_mut(self), lh_addr_of(entry));
        *next_pc += 5U;
        return lh_vm_result_continue;
    }

    case lh_web_js_vm_opcode_pop_try: {
        lh_array_t *trys = lh_web_js_vm_get_trys_mut(self);
        if (!lh_array_is_empty(trys))
        {
            lh_web_js_vm_try_t popped;
            lh_array_pop_back(trys, lh_addr_of(popped));
        }
        *next_pc += 1U;
        return lh_vm_result_continue;
    }

    case lh_web_js_vm_opcode_throw: {
        lh_web_js_value_t thrown;
        lh_web_js_value_init(lh_addr_of(thrown));
        if (!lh_web_js_vm_try_pop(self, lh_addr_of(thrown)))
        {
            lh_web_js_value_set_undefined(lh_addr_of(thrown));
        }

        lh_array_t *trys = lh_web_js_vm_get_trys_mut(self);
        if (lh_array_is_empty(trys))
        {
            lh_web_js_value_assign(lh_web_js_vm_get_result_mut(self), lh_addr_of(thrown));
            lh_web_js_value_deinit(lh_addr_of(thrown));
            lh_web_js_vm_set_has_error(self, lh_bool_true);
            return lh_vm_result_fault;
        }

        lh_web_js_vm_try_t handler;
        lh_array_pop_back(trys, lh_addr_of(handler));

        lh_array_t *frames = lh_web_js_vm_get_frames_mut(self);
        while (lh_array_get_size(frames) > handler.frame_depth)
        {
            lh_web_js_vm_frame_t frame;
            lh_array_pop_back(frames, lh_addr_of(frame));
            lh_web_js_vm_pop_frame_locals(self, lh_addr_of(frame));
        }

        lh_array_t *stack = lh_web_js_vm_get_stack_mut(self);
        while (lh_array_get_size(stack) > handler.stack_len)
        {
            lh_web_js_value_t tmp;
            lh_web_js_value_init(lh_addr_of(tmp));
            lh_web_js_vm_try_pop(self, lh_addr_of(tmp));
            lh_web_js_value_deinit(lh_addr_of(tmp));
        }

        lh_web_js_vm_push(self, lh_addr_of(thrown));
        lh_web_js_value_deinit(lh_addr_of(thrown));
        *next_pc = handler.catch_pc;
        return lh_vm_result_continue;
    }

    case lh_web_js_vm_opcode_new_array: {
        lh_return_if(remaining < 3U, lh_vm_result_fault);
        const lh_usize_t count =
            lh_cast_static(lh_u16_t, instruction[1]) |
            lh_cast_static(lh_u16_t, lh_cast_static(lh_u16_t, instruction[2]) << 8U);
        const lh_array_t *stack = lh_web_js_vm_get_stack(self);
        const lh_usize_t ssize = lh_array_get_size(stack);
        lh_return_if(ssize < count, lh_vm_result_fault);

        lh_web_js_object_t *arr = lh_web_js_vm_new_object(self, lh_bool_true);
        const lh_web_js_value_t *s_data =
            lh_cast_static(const lh_web_js_value_t *, lh_array_get_data(stack));
        const lh_usize_t base = ssize - count;
        for (lh_usize_t i = 0U; i < count; ++i)
        {
            lh_web_js_object_set_element(arr, i, lh_addr_of(s_data[base + i]));
        }
        for (lh_usize_t i = 0U; i < count; ++i)
        {
            lh_web_js_value_t tmp;
            lh_web_js_value_init(lh_addr_of(tmp));
            lh_web_js_vm_try_pop(self, lh_addr_of(tmp));
            lh_web_js_value_deinit(lh_addr_of(tmp));
        }

        lh_web_js_value_t v;
        lh_web_js_value_init(lh_addr_of(v));
        lh_web_js_value_make_object(lh_addr_of(v), arr);
        lh_web_js_vm_push(self, lh_addr_of(v));
        lh_web_js_value_deinit(lh_addr_of(v));
        *next_pc += 3U;
        return lh_vm_result_continue;
    }

    case lh_web_js_vm_opcode_new_object: {
        lh_return_if(remaining < 3U, lh_vm_result_fault);
        const lh_usize_t count =
            lh_cast_static(lh_u16_t, instruction[1]) |
            lh_cast_static(lh_u16_t, lh_cast_static(lh_u16_t, instruction[2]) << 8U);
        const lh_array_t *stack = lh_web_js_vm_get_stack(self);
        const lh_usize_t ssize = lh_array_get_size(stack);
        lh_return_if(ssize < count * 2U, lh_vm_result_fault);

        lh_web_js_object_t *obj = lh_web_js_vm_new_object(self, lh_bool_false);
        const lh_web_js_value_t *s_data =
            lh_cast_static(const lh_web_js_value_t *, lh_array_get_data(stack));
        const lh_usize_t base = ssize - count * 2U;
        for (lh_usize_t i = 0U; i < count; ++i)
        {
            const lh_web_js_value_t *key_val = lh_addr_of(s_data[base + i * 2U]);
            const lh_web_js_value_t *val = lh_addr_of(s_data[base + i * 2U + 1U]);
            lh_str_view_t key;
            lh_str_as_view(lh_web_js_value_get_string(key_val), lh_addr_of(key));
            lh_web_js_object_set_prop(obj, key, val);
        }
        for (lh_usize_t i = 0U; i < count * 2U; ++i)
        {
            lh_web_js_value_t tmp;
            lh_web_js_value_init(lh_addr_of(tmp));
            lh_web_js_vm_try_pop(self, lh_addr_of(tmp));
            lh_web_js_value_deinit(lh_addr_of(tmp));
        }

        lh_web_js_value_t v;
        lh_web_js_value_init(lh_addr_of(v));
        lh_web_js_value_make_object(lh_addr_of(v), obj);
        lh_web_js_vm_push(self, lh_addr_of(v));
        lh_web_js_value_deinit(lh_addr_of(v));
        *next_pc += 3U;
        return lh_vm_result_continue;
    }

    case lh_web_js_vm_opcode_get_prop: {
        lh_return_if(remaining < 3U, lh_vm_result_fault);
        const lh_u16_t name_idx =
            lh_cast_static(lh_u16_t, instruction[1]) |
            lh_cast_static(lh_u16_t, lh_cast_static(lh_u16_t, instruction[2]) << 8U);
        const lh_web_js_value_t *key_c =
            lh_web_js_vm_program_get_const(lh_web_js_vm_get_program(self), name_idx);
        lh_return_if(lh_null_eq(key_c) ||
                         !lh_web_js_value_has_kind(key_c, lh_web_js_value_kind_string),
                     lh_vm_result_fault);

        lh_web_js_value_t obj_val;
        lh_web_js_value_init(lh_addr_of(obj_val));
        const lh_bool_t popped = lh_web_js_vm_try_pop(self, lh_addr_of(obj_val));
        if (!popped)
        {
            lh_web_js_value_deinit(lh_addr_of(obj_val));
            return lh_vm_result_fault;
        }

        lh_str_view_t key;
        lh_str_as_view(lh_web_js_value_get_string(key_c), lh_addr_of(key));
        lh_web_js_value_t out;
        lh_web_js_value_init(lh_addr_of(out));

        if (lh_web_js_value_has_kind(lh_addr_of(obj_val), lh_web_js_value_kind_object))
        {
            const lh_web_js_object_t *obj = lh_cast_static(
                const lh_web_js_object_t *, lh_web_js_value_get_object(lh_addr_of(obj_val)));
            lh_web_js_object_try_get_prop(obj, key, lh_addr_of(out));
        }
        else if (lh_web_js_value_has_kind(lh_addr_of(obj_val), lh_web_js_value_kind_string))
        {
            const lh_str_view_t len_key = lh_str_view_lit("length");
            if (lh_str_view_equals(lh_addr_of(key), lh_addr_of(len_key), lh_bool_false))
            {
                lh_str_view_t sv;
                lh_str_as_view(lh_web_js_value_get_string(lh_addr_of(obj_val)), lh_addr_of(sv));
                lh_web_js_value_make_number(
                    lh_addr_of(out),
                    lh_cast_static(lh_real_t, lh_str_view_get_size(lh_addr_of(sv))));
            }
        }

        lh_web_js_vm_push(self, lh_addr_of(out));
        lh_web_js_value_deinit(lh_addr_of(out));
        lh_web_js_value_deinit(lh_addr_of(obj_val));
        *next_pc += 3U;
        return lh_vm_result_continue;
    }

    case lh_web_js_vm_opcode_set_prop: {
        lh_return_if(remaining < 3U, lh_vm_result_fault);
        const lh_u16_t name_idx =
            lh_cast_static(lh_u16_t, instruction[1]) |
            lh_cast_static(lh_u16_t, lh_cast_static(lh_u16_t, instruction[2]) << 8U);
        const lh_web_js_value_t *key_c =
            lh_web_js_vm_program_get_const(lh_web_js_vm_get_program(self), name_idx);
        lh_return_if(lh_null_eq(key_c) ||
                         !lh_web_js_value_has_kind(key_c, lh_web_js_value_kind_string),
                     lh_vm_result_fault);

        lh_web_js_value_t val;
        lh_web_js_value_t obj_val;
        lh_web_js_value_init(lh_addr_of(val));
        lh_web_js_value_init(lh_addr_of(obj_val));
        const lh_bool_t ok = lh_web_js_vm_try_pop(self, lh_addr_of(val)) &&
                           lh_web_js_vm_try_pop(self, lh_addr_of(obj_val)) &&
                           lh_web_js_value_has_kind(lh_addr_of(obj_val),
                                                    lh_web_js_value_kind_object);
        if (ok)
        {
            lh_web_js_object_t *obj = lh_cast_static(
                lh_web_js_object_t *, lh_web_js_value_get_object(lh_addr_of(obj_val)));
            lh_str_view_t key;
            lh_str_as_view(lh_web_js_value_get_string(key_c), lh_addr_of(key));
            lh_web_js_object_set_prop(obj, key, lh_addr_of(val));
            lh_web_js_vm_push(self, lh_addr_of(val));
        }
        lh_web_js_value_deinit(lh_addr_of(val));
        lh_web_js_value_deinit(lh_addr_of(obj_val));
        lh_return_ifn(ok, lh_vm_result_fault);
        *next_pc += 3U;
        return lh_vm_result_continue;
    }

    case lh_web_js_vm_opcode_get_index: {
        lh_web_js_value_t idx_val;
        lh_web_js_value_t obj_val;
        lh_web_js_value_init(lh_addr_of(idx_val));
        lh_web_js_value_init(lh_addr_of(obj_val));
        const lh_bool_t ok = lh_web_js_vm_try_pop(self, lh_addr_of(idx_val)) &&
                           lh_web_js_vm_try_pop(self, lh_addr_of(obj_val));
        if (!ok)
        {
            lh_web_js_value_deinit(lh_addr_of(idx_val));
            lh_web_js_value_deinit(lh_addr_of(obj_val));
            return lh_vm_result_fault;
        }

        lh_web_js_value_t out;
        lh_web_js_value_init(lh_addr_of(out));
        if (lh_web_js_value_has_kind(lh_addr_of(obj_val), lh_web_js_value_kind_object))
        {
            const lh_web_js_object_t *obj = lh_cast_static(
                const lh_web_js_object_t *, lh_web_js_value_get_object(lh_addr_of(obj_val)));
            if (lh_web_js_object_is_array(obj) &&
                lh_web_js_value_has_kind(lh_addr_of(idx_val), lh_web_js_value_kind_number))
            {
                const lh_real_t r = lh_web_js_value_get_number(lh_addr_of(idx_val));
                if (r >= 0.0)
                {
                    lh_web_js_object_get_element(obj, lh_cast_static(lh_usize_t, r),
                                                 lh_addr_of(out));
                }
            }
            else
            {
                lh_str_t ks;
                lh_str_init(lh_addr_of(ks));
                if (lh_web_js_value_try_to_string(lh_addr_of(idx_val), lh_addr_of(ks)))
                {
                    lh_str_view_t kv;
                    lh_str_as_view(lh_addr_of(ks), lh_addr_of(kv));
                    lh_web_js_object_try_get_prop(obj, kv, lh_addr_of(out));
                }
                lh_str_deinit(lh_addr_of(ks));
            }
        }
        lh_web_js_vm_push(self, lh_addr_of(out));
        lh_web_js_value_deinit(lh_addr_of(out));
        lh_web_js_value_deinit(lh_addr_of(idx_val));
        lh_web_js_value_deinit(lh_addr_of(obj_val));
        *next_pc += 1U;
        return lh_vm_result_continue;
    }

    case lh_web_js_vm_opcode_set_index: {
        lh_web_js_value_t val;
        lh_web_js_value_t idx_val;
        lh_web_js_value_t obj_val;
        lh_web_js_value_init(lh_addr_of(val));
        lh_web_js_value_init(lh_addr_of(idx_val));
        lh_web_js_value_init(lh_addr_of(obj_val));
        const lh_bool_t ok = lh_web_js_vm_try_pop(self, lh_addr_of(val)) &&
                           lh_web_js_vm_try_pop(self, lh_addr_of(idx_val)) &&
                           lh_web_js_vm_try_pop(self, lh_addr_of(obj_val)) &&
                           lh_web_js_value_has_kind(lh_addr_of(obj_val),
                                                    lh_web_js_value_kind_object);
        if (ok)
        {
            lh_web_js_object_t *obj = lh_cast_static(
                lh_web_js_object_t *, lh_web_js_value_get_object(lh_addr_of(obj_val)));
            if (lh_web_js_object_is_array(obj) &&
                lh_web_js_value_has_kind(lh_addr_of(idx_val), lh_web_js_value_kind_number) &&
                lh_web_js_value_get_number(lh_addr_of(idx_val)) >= 0.0)
            {
                lh_web_js_object_set_element(
                    obj, lh_cast_static(lh_usize_t, lh_web_js_value_get_number(lh_addr_of(idx_val))),
                    lh_addr_of(val));
            }
            else
            {
                lh_str_t ks;
                lh_str_init(lh_addr_of(ks));
                if (lh_web_js_value_try_to_string(lh_addr_of(idx_val), lh_addr_of(ks)))
                {
                    lh_str_view_t kv;
                    lh_str_as_view(lh_addr_of(ks), lh_addr_of(kv));
                    lh_web_js_object_set_prop(obj, kv, lh_addr_of(val));
                }
                lh_str_deinit(lh_addr_of(ks));
            }
            lh_web_js_vm_push(self, lh_addr_of(val));
        }
        lh_web_js_value_deinit(lh_addr_of(val));
        lh_web_js_value_deinit(lh_addr_of(idx_val));
        lh_web_js_value_deinit(lh_addr_of(obj_val));
        lh_return_ifn(ok, lh_vm_result_fault);
        *next_pc += 1U;
        return lh_vm_result_continue;
    }

    default:
        return lh_vm_result_fault;
    }
}

lh_vm_result_t
lh_web_js_vm_run(lh_web_js_vm_t *self, lh_usize_t budget)
{
    lh_return_if(lh_null_eq(self) || lh_null_eq(lh_web_js_vm_get_program(self)),
                 lh_vm_result_fault);
    lh_vm_t *vm = lh_web_js_vm_get_vm_mut(self);
    const lh_vm_result_t res =
        lh_vm_run(vm, lh_vm_get_size(vm), lh_web_js_vm_step, self, budget);
    if (res == lh_vm_result_fault)
    {
        lh_web_js_vm_set_has_error(self, lh_bool_true);
    }
    else if (res == lh_vm_result_end)
    {
        lh_web_js_value_t *result = lh_web_js_vm_get_result_mut(self);
        if (!lh_web_js_vm_try_pop(self, result))
        {
            lh_web_js_value_set_undefined(result);
        }
    }
    return res;
}
