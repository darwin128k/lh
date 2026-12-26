/**
 * @file canvas.h
 * @brief What a producer draws with: ::lh_draw_canvas_t.
 *
 * A canvas draws nothing. It records: every call appends one command
 * (lh/core/draw/command.h) to a byte array, and the bytes are a display list
 * that a machine plays later on any backend. An entity's paint callback gets
 * the canvas and calls it; it never sees the bytes.
 *
 * Commands live in chunks. ::lh_draw_canvas_begin_chunk reserves a header
 * (lh/core/draw/chunk/header.h); the calls after it are the chunk's
 * commands; ::lh_draw_canvas_end_chunk writes the header with the size and
 * the ink. The canvas measures the ink itself: every fill moved by the
 * translates recorded so far and cut by the open clip. The producer does
 * not report where it drew.
 *
 * The translate and the clips belong to the whole list, not to one chunk
 * (lh/core/draw/state.h): a parent records a translate and a clip, ends its
 * chunk, and the chunks of its children are drawn moved and clipped; a later
 * chunk records the unclip and the translate back. Coordinates of the
 * commands are local (the machine applies the translate); the ink and the
 * clips are in list coordinates. A chunk that records a translate, a clip or
 * an unclip gets ::LH_DRAW_CHUNK_FLAG_STATE by itself, so a player that skips
 * the chunk still applies them.
 *
 * Every coordinate must fit the format (lh/core/draw/scalar.h), and so must
 * a coordinate moved by the translate. Every recording call comes in two
 * forms: `try_` stores nothing and returns ::lh_bool_false when the command
 * cannot be recorded; the plain form is the `try_` call followed by a check
 * that fails with ::lh_runtime_error_code_not_accepted.
 *
 * The canvas owns nothing: the target array is the caller's, set up with its
 * own allocator (`lh_array_init_by`, element size 1), and outlives the
 * canvas. A canvas needs no deinit.
 */

#ifndef LH_DRAW_CANVAS_H
#define LH_DRAW_CANVAS_H

#include <lh/core/array.h>
#include <lh/core/draw/canvas/fields.h>
#include <lh/core/draw/chunk/header.h>
#include <lh/core/draw/state.h>

/**
 * @struct lh_draw_canvas
 * @brief The recording state of one display list.
 */
struct lh_draw_canvas
{
    /** Members: ::lh_draw_canvas_fields. */
    lh_draw_canvas_fields(lh_array_t, lh_usize_t, lh_bool_t, lh_draw_chunk_flags_t, lh_math_rect_t,
                          lh_draw_state_t);
};

/** @copybrief lh_draw_canvas */
typedef struct lh_draw_canvas lh_draw_canvas_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The byte array the list is written to. */
const lh_array_t *
lh_draw_canvas_get_target(const lh_draw_canvas_t *self);

/** @brief The byte array the list is written to, to append to. */
lh_array_t *
lh_draw_canvas_get_target_mut(lh_draw_canvas_t *self);

/** @brief Store the byte array the list is written to; it is not owned. */
lh_void
lh_draw_canvas_set_target(lh_draw_canvas_t *self, lh_array_t *target);

/** @brief Where the header of the open chunk starts in the target, in bytes. */
lh_usize_t
lh_draw_canvas_get_chunk_begin(const lh_draw_canvas_t *self);

/** @brief Store where the header of the open chunk starts. */
lh_void
lh_draw_canvas_set_chunk_begin(lh_draw_canvas_t *self, lh_usize_t chunk_begin);

/** @brief True while a chunk is open. */
lh_bool_t
lh_draw_canvas_is_open(const lh_draw_canvas_t *self);

/** @brief Store whether a chunk is open. */
lh_void
lh_draw_canvas_set_open(lh_draw_canvas_t *self, lh_bool_t open);

/** @brief The flags the open chunk will be stored with. */
lh_draw_chunk_flags_t
lh_draw_canvas_get_flags(const lh_draw_canvas_t *self);

/** @brief Store the flags of the open chunk. */
lh_void
lh_draw_canvas_set_flags(lh_draw_canvas_t *self, lh_draw_chunk_flags_t flags);

/** @brief What the open chunk has touched so far, in list coordinates. */
const lh_math_rect_t *
lh_draw_canvas_get_ink(const lh_draw_canvas_t *self);

/** @brief The ink of the open chunk, to change in place. */
lh_math_rect_t *
lh_draw_canvas_get_ink_mut(lh_draw_canvas_t *self);

/** @brief The translate and the open clips recorded so far. */
const lh_draw_state_t *
lh_draw_canvas_get_state(const lh_draw_canvas_t *self);

/** @brief The translate and the open clips, to change in place. */
lh_draw_state_t *
lh_draw_canvas_get_state_mut(lh_draw_canvas_t *self);

/**
 * @brief Start recording into @p target: no chunk open, no translate, no clip.
 *
 * What @p target already holds stays; new chunks are appended after it.
 *
 * @param self   Canvas to set up.
 * @param target Byte array (element size 1) the list is written to; not
 *               owned, must outlive the recording.
 */
lh_void
lh_draw_canvas_init(lh_draw_canvas_t *self, lh_array_t *target);

/**
 * @brief Bytes of commands recorded into the open chunk so far.
 *
 * Meaningful only while a chunk is open (::lh_draw_canvas_is_open).
 */
lh_usize_t
lh_draw_canvas_get_chunk_size(const lh_draw_canvas_t *self);

/**
 * @brief Open a chunk with @p flags: reserve its header in the target.
 *
 * @return ::lh_bool_false when a chunk is already open or the target could
 *         not grow; ::lh_bool_true otherwise.
 */
lh_bool_t
lh_draw_canvas_try_begin_chunk(lh_draw_canvas_t *self, lh_draw_chunk_flags_t flags);

/**
 * @brief Append @p command to the open chunk as it is.
 *
 * The step every recording call ends with; it does not touch the ink, the
 * translate or the clips.
 *
 * @return ::lh_bool_false when no chunk is open, @p command cannot be stored
 *         (::lh_draw_command_is_packable), the chunk would pass
 *         ::LH_DRAW_CHUNK_HEADER_MAX_SIZE bytes, or the target could not
 *         grow; nothing is written then. ::lh_bool_true otherwise.
 */
lh_bool_t
lh_draw_canvas_try_write_command(lh_draw_canvas_t *self, const lh_draw_command_t *command);

/** @brief ::lh_draw_canvas_try_begin_chunk, checked. */
lh_void
lh_draw_canvas_begin_chunk(lh_draw_canvas_t *self, lh_draw_chunk_flags_t flags);

/**
 * @brief Close the open chunk: write its header with the size and the ink.
 *
 * @return ::lh_bool_false when no chunk is open; ::lh_bool_true otherwise.
 */
lh_bool_t
lh_draw_canvas_try_end_chunk(lh_draw_canvas_t *self);

/**
 * @brief Record a translate, a clip or an unclip: store @p command, apply it
 *        to the state, and mark the chunk with ::LH_DRAW_CHUNK_FLAG_STATE.
 *
 * @return ::lh_bool_false when @p command is not a state command
 *         (::lh_draw_command_is_state), the state cannot take it
 *         (::lh_draw_state_can_apply), or it cannot be written
 *         (::lh_draw_canvas_try_write_command); nothing changes then.
 *         ::lh_bool_true otherwise.
 */
lh_bool_t
lh_draw_canvas_try_write_state(lh_draw_canvas_t *self, const lh_draw_command_t *command);

/** @brief ::lh_draw_canvas_try_end_chunk, checked. */
lh_void
lh_draw_canvas_end_chunk(lh_draw_canvas_t *self);

/**
 * @brief Record a fill of @p rect (local coordinates) with @p color
 *        (`0xRRGGBBAA`), and add where it lands to the ink.
 *
 * @return ::lh_bool_false when the command cannot be written
 *         (::lh_draw_canvas_try_write_command), the moved @p rect or the
 *         grown ink does not fit the format; ::lh_bool_true otherwise.
 */
lh_bool_t
lh_draw_canvas_try_fill_rect(lh_draw_canvas_t *self, const lh_math_rect_t *rect, lh_u32_t color);

/**
 * @brief Record a blit of @p rect from caller image table entry @p image_index.
 *
 * @return ::lh_bool_false when the moved @p rect or grown ink does not fit the
 *         format, or the command cannot be written; ::lh_bool_true otherwise.
 */
lh_bool_t
lh_draw_canvas_try_blit(lh_draw_canvas_t *self, const lh_math_rect_t *rect, lh_u16_t image_index);

/**
 * @brief Record a `blit_mask` of @p rect tinted by @p color (`0xRRGGBBAA`) from
 *        caller mask table entry @p mask_index.
 *
 * @return ::lh_bool_false when the moved @p rect or grown ink does not fit the
 *         format, or the command cannot be written; ::lh_bool_true otherwise.
 */
lh_bool_t
lh_draw_canvas_try_blit_mask(lh_draw_canvas_t *self, const lh_math_rect_t *rect, lh_u32_t color,
                             lh_u16_t mask_index);

/**
 * @brief Record a `fill_round` of @p rect with corner @p radius and @p color
 *        (`0xRRGGBBAA`), and add where it lands to the ink.
 */
lh_bool_t
lh_draw_canvas_try_fill_round(lh_draw_canvas_t *self, const lh_math_rect_t *rect, lh_u16_t radius,
                              lh_u32_t color);

/**
 * @brief Record a `border` of @p rect with @p thickness and @p color
 *        (`0xRRGGBBAA`), and add where it lands to the ink.
 */
lh_bool_t
lh_draw_canvas_try_border(lh_draw_canvas_t *self, const lh_math_rect_t *rect, lh_u16_t thickness,
                          lh_u32_t color);

/**
 * @brief Record a move of the origin by `(@p dx, @p dy)` for everything after it.
 *
 * @return ::lh_bool_false when the command cannot be written or the new
 *         origin does not fit the format; ::lh_bool_true otherwise.
 */
lh_bool_t
lh_draw_canvas_try_translate(lh_draw_canvas_t *self, lh_math_scalar_t dx, lh_math_scalar_t dy);

/**
 * @brief Record a clip to @p rect (local coordinates): until the matching
 *        unclip, nothing is drawn outside it nor outside the clips before it.
 *
 * @return ::lh_bool_false when ::LH_DRAW_STATE_CLIP_DEPTH clips are open,
 *         the moved @p rect does not fit the format, or the command cannot
 *         be written; ::lh_bool_true otherwise.
 */
lh_bool_t
lh_draw_canvas_try_clip(lh_draw_canvas_t *self, const lh_math_rect_t *rect);

/**
 * @brief Record the end of the latest clip.
 *
 * @return ::lh_bool_false when no clip is open or the command cannot be
 *         written; ::lh_bool_true otherwise.
 */
lh_bool_t
lh_draw_canvas_try_unclip(lh_draw_canvas_t *self);

/** @brief ::lh_draw_canvas_try_fill_rect, checked. */
lh_void
lh_draw_canvas_fill_rect(lh_draw_canvas_t *self, const lh_math_rect_t *rect, lh_u32_t color);

/** @brief ::lh_draw_canvas_try_blit, checked. */
lh_void
lh_draw_canvas_blit(lh_draw_canvas_t *self, const lh_math_rect_t *rect, lh_u16_t image_index);

/** @brief ::lh_draw_canvas_try_blit_mask, checked. */
lh_void
lh_draw_canvas_blit_mask(lh_draw_canvas_t *self, const lh_math_rect_t *rect, lh_u32_t color,
                         lh_u16_t mask_index);

/** @brief ::lh_draw_canvas_try_fill_round, checked. */
lh_void
lh_draw_canvas_fill_round(lh_draw_canvas_t *self, const lh_math_rect_t *rect, lh_u16_t radius,
                          lh_u32_t color);

/** @brief ::lh_draw_canvas_try_border, checked. */
lh_void
lh_draw_canvas_border(lh_draw_canvas_t *self, const lh_math_rect_t *rect, lh_u16_t thickness,
                      lh_u32_t color);

/** @brief ::lh_draw_canvas_try_translate, checked. */
lh_void
lh_draw_canvas_translate(lh_draw_canvas_t *self, lh_math_scalar_t dx, lh_math_scalar_t dy);

/** @brief ::lh_draw_canvas_try_clip, checked. */
lh_void
lh_draw_canvas_clip(lh_draw_canvas_t *self, const lh_math_rect_t *rect);

/** @brief ::lh_draw_canvas_try_unclip, checked. */
lh_void
lh_draw_canvas_unclip(lh_draw_canvas_t *self);

/**
 * @brief True when local @p rect intersects every open clip on @p self.
 *
 * Translates @p rect by the canvas's current origin and tests intersection
 * against each open clip in ::lh_draw_state_t. Always returns ::lh_bool_true
 * when no clip is open. Containers use this to skip painting off-screen children.
 */
lh_bool_t
lh_draw_canvas_is_rect_visible(const lh_draw_canvas_t *self, const lh_math_rect_t *rect);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_CANVAS_H */
