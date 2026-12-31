/**
 * @file frame.c
 * @brief Zero-allocation UI frame runner.
 */

#include <lh/ui/frame.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/draw/fill/backend.h>
#include <lh/core/draw/machine.h>
#include <lh/core/draw/occlusion.h>

lh_ui_widget_t *
lh_ui_frame_get_root(const lh_ui_frame_t *self)
{
    lh_assert_runtime_ref(self);
    return self->root;
}

lh_void
lh_ui_frame_set_root(lh_ui_frame_t *self, lh_ui_widget_t *root)
{
    lh_assert_runtime_ref(self);
    self->root = root;
}

lh_memory_arena_t *
lh_ui_frame_get_arena(const lh_ui_frame_t *self)
{
    lh_assert_runtime_ref(self);
    return self->arena;
}

lh_void
lh_ui_frame_set_arena(lh_ui_frame_t *self, lh_memory_arena_t *arena)
{
    lh_assert_runtime_ref(self);
    self->arena = arena;
}

lh_memory_allocator_t *
lh_ui_frame_get_allocator_mut(lh_ui_frame_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->allocator);
}

lh_draw_damage_t *
lh_ui_frame_get_damage(const lh_ui_frame_t *self)
{
    lh_assert_runtime_ref(self);
    return self->damage;
}

lh_void
lh_ui_frame_set_damage(lh_ui_frame_t *self, lh_draw_damage_t *damage)
{
    lh_assert_runtime_ref(self);
    self->damage = damage;
}

const lh_draw_backend_t *
lh_ui_frame_get_backend(const lh_ui_frame_t *self)
{
    lh_assert_runtime_ref(self);
    return self->backend;
}

lh_void
lh_ui_frame_set_backend(lh_ui_frame_t *self, const lh_draw_backend_t *backend)
{
    lh_assert_runtime_ref(self);
    self->backend = backend;
}

lh_ptr
lh_ui_frame_get_backend_context(const lh_ui_frame_t *self)
{
    lh_assert_runtime_ref(self);
    return self->backend_context;
}

lh_void
lh_ui_frame_set_backend_context(lh_ui_frame_t *self, lh_ptr backend_context)
{
    lh_assert_runtime_ref(self);
    self->backend_context = backend_context;
}

lh_u32_t
lh_ui_frame_get_clear_color(const lh_ui_frame_t *self)
{
    lh_assert_runtime_ref(self);
    return self->clear_color;
}

lh_void
lh_ui_frame_set_clear_color(lh_ui_frame_t *self, lh_u32_t color)
{
    lh_assert_runtime_ref(self);
    self->clear_color = color;
}

lh_usize_t
lh_ui_frame_get_last_list_bytes(const lh_ui_frame_t *self)
{
    lh_assert_runtime_ref(self);
    return self->last_list_bytes;
}

const lh_draw_mask_t *
lh_ui_frame_get_masks(const lh_ui_frame_t *self)
{
    lh_assert_runtime_ref(self);
    return self->masks;
}

lh_usize_t
lh_ui_frame_get_mask_count(const lh_ui_frame_t *self)
{
    lh_assert_runtime_ref(self);
    return self->mask_count;
}

lh_void
lh_ui_frame_set_masks(lh_ui_frame_t *self, const lh_draw_mask_t *masks, lh_usize_t mask_count)
{
    lh_assert_runtime_ref(self);
    self->masks = masks;
    self->mask_count = mask_count;
}

lh_void
lh_ui_frame_set_last_list_bytes(lh_ui_frame_t *self, lh_usize_t bytes)
{
    lh_assert_runtime_ref(self);
    self->last_list_bytes = bytes;
}

lh_void
lh_ui_frame_init(lh_ui_frame_t *self, lh_ui_widget_t *root, lh_memory_arena_t *arena,
                 lh_draw_damage_t *damage, const lh_draw_backend_t *backend, lh_ptr backend_context)
{
    lh_assert_runtime_ref(arena);
    lh_ui_frame_set_root(self, root);
    lh_ui_frame_set_arena(self, arena);
    lh_memory_arena_init_allocator(arena, lh_ui_frame_get_allocator_mut(self));
    lh_ui_frame_set_damage(self, damage);
    lh_ui_frame_set_backend(self, backend);
    lh_ui_frame_set_backend_context(self, backend_context);
    lh_ui_frame_set_masks(self, lh_null, 0U);
    lh_ui_frame_set_clear_color(self, 0U);
    lh_ui_frame_set_last_list_bytes(self, 0U);
}

lh_void
lh_ui_frame_invalidate_all(lh_ui_frame_t *self)
{
    lh_draw_damage_mark_full(lh_ui_frame_get_damage(self));
}

lh_void
lh_ui_frame_invalidate(lh_ui_frame_t *self, const lh_math_rect_t *rect)
{
    lh_draw_damage_add(lh_ui_frame_get_damage(self), rect);
}

lh_void
lh_ui_frame_arrange(lh_ui_frame_t *self, const lh_math_rect_t *bounds)
{
    lh_draw_damage_t *damage = lh_ui_frame_get_damage(self);
    lh_draw_damage_set_bounds(damage, bounds);
    lh_ui_widget_t *root = lh_ui_frame_get_root(self);
    if (lh_null_ne(root))
    {
        lh_ui_widget_arrange(root, bounds);
    }
    lh_draw_damage_mark_full(damage);
}

lh_bool_t
lh_ui_frame_try_handle(lh_ui_frame_t *self, const lh_input_event_t *event)
{
    lh_ui_widget_t *root = lh_ui_frame_get_root(self);
    if (lh_ptr_is_null(root))
    {
        return lh_bool_false;
    }
    if (!lh_ui_widget_try_handle(root, event))
    {
        return lh_bool_false;
    }
    lh_draw_damage_add(lh_ui_frame_get_damage(self), lh_ui_widget_get_rect(root));
    return lh_bool_true;
}

lh_bool_t
lh_ui_frame_try_render(lh_ui_frame_t *self)
{
    lh_draw_damage_t *damage = lh_ui_frame_get_damage(self);
    if (lh_draw_damage_is_empty(damage))
    {
        return lh_bool_false;
    }

    lh_memory_arena_t *arena = lh_ui_frame_get_arena(self);
    lh_memory_arena_reset(arena);

    lh_array_t list;
    lh_array_init_by(lh_addr_of(list), 1U, lh_ui_frame_get_allocator_mut(self));

    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(lh_addr_of(canvas), lh_addr_of(list));

    lh_bool_t ok = lh_draw_canvas_try_begin_chunk(lh_addr_of(canvas), LH_DRAW_CHUNK_FLAG_NONE);
    if (ok)
    {
        const lh_u32_t clear_color = lh_ui_frame_get_clear_color(self);
        if ((clear_color & 0xFFU) != 0U)
        {
            ok = lh_draw_canvas_try_fill_rect(lh_addr_of(canvas), lh_draw_damage_get_bounds(damage),
                                              clear_color);
        }
    }

    const lh_ui_widget_t *root = lh_ui_frame_get_root(self);
    if (ok && lh_null_ne(root))
    {
        lh_ui_widget_paint(root, lh_addr_of(canvas));
    }
    if (ok)
    {
        ok = lh_draw_canvas_try_end_chunk(lh_addr_of(canvas));
    }

    const lh_usize_t list_bytes = lh_array_get_size(lh_addr_of(list));
    lh_ui_frame_set_last_list_bytes(self, list_bytes);

    if (ok)
    {
        const lh_draw_backend_t *backend = lh_ui_frame_get_backend(self);
        lh_ptr backend_ctx = lh_ui_frame_get_backend_context(self);
        lh_draw_machine_t machine;
        lh_draw_machine_init(lh_addr_of(machine), backend, backend_ctx);
        const lh_byte_t *data =
            lh_cast_static(const lh_byte_t *, lh_array_get_data(lh_addr_of(list)));
        const lh_math_rect_t *rects = lh_draw_damage_get_rects(damage);
        const lh_usize_t count = lh_draw_damage_get_count(damage);
        const lh_draw_mask_t *masks = lh_ui_frame_get_masks(self);
        const lh_usize_t mask_count = lh_ui_frame_get_mask_count(self);

        lh_array_t fills;
        lh_bool_t use_occlusion = lh_bool_false;
        if (lh_null_eq(masks) && lh_memory_arena_get_free_size(arena) >= 2048U)
        {
            lh_array_init_by(lh_addr_of(fills), sizeof(lh_draw_fill_t),
                             lh_ui_frame_get_allocator_mut(self));
            use_occlusion = lh_array_try_reserve(lh_addr_of(fills), 64U);
            if (!use_occlusion)
            {
                lh_array_deinit(lh_addr_of(fills));
            }
        }

        lh_draw_backend_t fill_backend;
        lh_draw_machine_t fill_machine;
        if (use_occlusion)
        {
            lh_draw_fill_backend_init(lh_addr_of(fill_backend));
            lh_draw_machine_init(lh_addr_of(fill_machine), lh_addr_of(fill_backend),
                                 lh_addr_of(fills));
        }

        for (lh_usize_t i = 0U; i < count; ++i)
        {
            lh_bool_t played = lh_bool_false;
            if (lh_null_ne(masks))
            {
                played = lh_draw_machine_try_play_with_masks(lh_addr_of(machine), data, list_bytes,
                                                             rects + i, masks, mask_count);
            }
            else if (use_occlusion &&
                     lh_draw_machine_try_play(lh_addr_of(fill_machine), data, list_bytes,
                                              rects + i))
            {
                lh_math_rect_t parts[64];
                played = lh_draw_occlusion_try_play(
                    backend, backend_ctx,
                    lh_cast_static(const lh_draw_fill_t *, lh_array_get_data(lh_addr_of(fills))),
                    lh_array_get_size(lh_addr_of(fills)), parts, 64U);
            }
            else
            {
                played =
                    lh_draw_machine_try_play(lh_addr_of(machine), data, list_bytes, rects + i);
            }
            if (!played)
            {
                ok = lh_bool_false;
                break;
            }
        }

        if (use_occlusion)
        {
            lh_array_deinit(lh_addr_of(fills));
        }
    }

    lh_array_deinit(lh_addr_of(list));
    if (ok)
    {
        lh_draw_damage_clear(damage);
    }
    return ok;
}
