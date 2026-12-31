/**
 * @file fields.h
 * @brief Members of ::lh_ui_frame_t.
 */

#ifndef LH_UI_FRAME_FIELDS_H
#define LH_UI_FRAME_FIELDS_H

/**
 * @def lh_ui_frame_fields
 * @brief Root widget, display-list arena and allocator, damage journal,
 *        draw backend/context, optional clear colour, and last frame byte count.
 *
 * @param widget_type  ::lh_ui_widget_t.
 * @param arena_type   ::lh_memory_arena_t.
 * @param alloc_type   ::lh_memory_allocator_t.
 * @param damage_type  ::lh_draw_damage_t.
 * @param backend_type ::lh_draw_backend_t.
 * @param ptr_type     ::lh_ptr.
 * @param color_type   ::lh_u32_t.
 * @param size_type    ::lh_usize_t.
 */
#define lh_ui_frame_fields(widget_type, arena_type, alloc_type, damage_type, backend_type,         \
                           mask_type, ptr_type, color_type, size_type)                             \
    widget_type *root;                                                                             \
    arena_type *arena;                                                                             \
    alloc_type allocator;                                                                          \
    damage_type *damage;                                                                           \
    const backend_type *backend;                                                                   \
    ptr_type backend_context;                                                                      \
    const mask_type *masks;                                                                        \
    size_type mask_count;                                                                          \
    color_type clear_color;                                                                        \
    size_type last_list_bytes

#endif /* LH_UI_FRAME_FIELDS_H */
