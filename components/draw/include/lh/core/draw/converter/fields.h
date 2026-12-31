/**
 * @file fields.h
 * @brief Member fields of ::lh_draw_converter_t.
 */

#ifndef LH_DRAW_CONVERTER_FIELDS_H
#define LH_DRAW_CONVERTER_FIELDS_H

/**
 * @def lh_draw_converter_fields
 * @brief One link between the machine and a backend:
 *
 * - `convert` — the call that turns a colour, not owned;
 * - `context` — passed first into `convert`;
 * - `next` — the backend the converted primitives go on to, not owned;
 * - `next_context` — passed first into every slot of `next`.
 *
 * @param convert_fn   ::lh_draw_converter_fn.
 * @param context_type ::lh_ptr.
 * @param backend_type ::lh_draw_backend_t.
 */
#define lh_draw_converter_fields(convert_fn, context_type, backend_type)                           \
    convert_fn *convert;                                                                           \
    context_type context;                                                                          \
    const backend_type *next;                                                                      \
    context_type next_context

#endif /* LH_DRAW_CONVERTER_FIELDS_H */
