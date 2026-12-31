/**
 * @file fields.h
 * @brief Member fields of ::lh_draw_backend_t.
 */

#ifndef LH_DRAW_BACKEND_FIELDS_H
#define LH_DRAW_BACKEND_FIELDS_H

/**
 * @def lh_draw_backend_fields(begin_fn, fill_rect_fn, end_fn, blit_fn, blit_mask_fn)
 * @brief The slots of the contract: one pointer per call.
 *
 * Each parameter is a function type; the members are pointers to it. The
 * backend's context is not a field: whoever holds the table holds the context
 * beside it and passes it into every call.
 *
 * @param begin_fn     ::lh_draw_backend_begin_fn.
 * @param fill_rect_fn ::lh_draw_backend_fill_rect_fn.
 * @param end_fn       ::lh_draw_backend_end_fn.
 * @param blit_fn       ::lh_draw_backend_blit_fn.
 * @param blit_mask_fn  ::lh_draw_backend_blit_mask_fn.
 * @param fill_round_fn ::lh_draw_backend_fill_round_fn.
 */
#define lh_draw_backend_fields(begin_fn, fill_rect_fn, end_fn, blit_fn, blit_mask_fn,              \
                               fill_round_fn, border_fn)                                           \
    begin_fn *begin;                                                                               \
    fill_rect_fn *fill_rect;                                                                       \
    end_fn *end;                                                                                   \
    blit_fn *blit;                                                                                 \
    blit_mask_fn *blit_mask;                                                                       \
    fill_round_fn *fill_round;                                                                     \
    border_fn *border

#endif /* LH_DRAW_BACKEND_FIELDS_H */
