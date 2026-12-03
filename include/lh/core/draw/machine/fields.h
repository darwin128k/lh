/**
 * @file fields.h
 * @brief Member fields of ::lh_draw_machine_t.
 */

#ifndef LH_DRAW_MACHINE_FIELDS_H
#define LH_DRAW_MACHINE_FIELDS_H

/**
 * @def lh_draw_machine_fields
 * @brief What one machine plays on and where it stands:
 *
 * - `backend` — the table it calls, not owned;
 * - `context` — the backend's context, passed first into every slot;
 * - `state` — the translate and the open clips of the list being played;
 * - `damage` — the region the current frame redraws, in list coordinates.
 *
 * @param backend_type ::lh_draw_backend_t.
 * @param context_type ::lh_ptr.
 * @param state_type   ::lh_draw_state_t.
 * @param rect_type    ::lh_math_rect_t.
 */
#define lh_draw_machine_fields(backend_type, context_type, state_type, rect_type)                  \
    const backend_type *backend;                                                                   \
    context_type context;                                                                          \
    state_type state;                                                                              \
    rect_type damage

#endif /* LH_DRAW_MACHINE_FIELDS_H */
