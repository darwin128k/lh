/**
 * @file fields.h
 * @brief Member fields of ::lh_draw_machine_t.
 */

#ifndef LH_DRAW_MACHINE_FIELDS_H
#define LH_DRAW_MACHINE_FIELDS_H

/**
 * @def lh_draw_machine_fields
 * @brief What one machine plays on and where it stands.
 *
 * @param backend_type ::lh_draw_backend_t.
 * @param context_type ::lh_ptr.
 * @param state_type   ::lh_draw_state_t.
 * @param rect_type    ::lh_math_rect_t.
 * @param image_type   ::lh_draw_image_t.
 * @param mask_type    ::lh_draw_mask_t.
 * @param size_type    ::lh_usize_t.
 */
#define lh_draw_machine_fields(backend_type, context_type, state_type, rect_type, image_type,      \
                               mask_type, size_type)                                               \
    const backend_type *backend;                                                                   \
    context_type context;                                                                          \
    state_type state;                                                                              \
    rect_type damage;                                                                              \
    const image_type *images;                                                                      \
    size_type image_count;                                                                         \
    const mask_type *masks;                                                                        \
    size_type mask_count

#endif /* LH_DRAW_MACHINE_FIELDS_H */
