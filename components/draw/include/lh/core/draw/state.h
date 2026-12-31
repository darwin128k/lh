/**
 * @file state.h
 * @brief Where drawing goes at one point of a list: ::lh_draw_state_t.
 *
 * Translates and clips are not drawn; they change where the next commands
 * land. Both sides of a display list keep this: the canvas
 * (lh/core/draw/canvas.h), to measure the ink while it records, and the
 * machine (lh/core/draw/machine.h), to place every command while it plays.
 * One brick, so the two cannot disagree.
 *
 * The state belongs to the whole list, not to one chunk. Every coordinate in
 * it fits the format (lh/core/draw/scalar.h): an operation that would leave
 * it is refused and changes nothing.
 *
 * Each operation comes as `can_<op>` (would it succeed), `try_<op>` (do it
 * when it can, else return ::lh_bool_false) and `<op>` (the `try_` call,
 * checked). The canvas asks `can_` first, stores the command, then applies
 * the checked form, so a refused command leaves neither the list nor the
 * state changed.
 *
 * The state owns nothing and needs no deinit.
 */

#ifndef LH_DRAW_STATE_H
#define LH_DRAW_STATE_H

#include <lh/core/draw/command.h>
#include <lh/core/draw/state/fields.h>

/**
 * @struct lh_draw_state
 * @brief The translate and the open clips at one point of a list.
 */
struct lh_draw_state
{
    /** Members: ::lh_draw_state_fields. */
    lh_draw_state_fields(lh_math_point_t, lh_math_rect_t, lh_usize_t);
};

/** @copybrief lh_draw_state */
typedef struct lh_draw_state lh_draw_state_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The sum of the translates so far. */
const lh_math_point_t *
lh_draw_state_get_origin(const lh_draw_state_t *self);

/** @brief The sum of the translates, to change in place. */
lh_math_point_t *
lh_draw_state_get_origin_mut(lh_draw_state_t *self);

/**
 * @brief The open clip at @p index, in list coordinates; `0` is the oldest.
 *
 * @p index is not checked. It must be below ::LH_DRAW_STATE_CLIP_DEPTH.
 */
const lh_math_rect_t *
lh_draw_state_get_clip(const lh_draw_state_t *self, lh_usize_t index);

/**
 * @brief The clip slot at @p index, to change in place.
 *
 * @p index is not checked. It must be below ::LH_DRAW_STATE_CLIP_DEPTH.
 */
lh_math_rect_t *
lh_draw_state_get_clip_mut(lh_draw_state_t *self, lh_usize_t index);

/** @brief How many clips are open. */
lh_usize_t
lh_draw_state_get_clip_depth(const lh_draw_state_t *self);

/** @brief Store how many clips are open. */
lh_void
lh_draw_state_set_clip_depth(lh_draw_state_t *self, lh_usize_t clip_depth);

/** @brief No translate, no clip: the state at the start of a list. */
lh_void
lh_draw_state_init(lh_draw_state_t *self);

/** @brief The latest open clip, or `lh_null` when none is open. */
const lh_math_rect_t *
lh_draw_state_get_clip_top(const lh_draw_state_t *self);

/**
 * @brief True when a translate by `(@p dx, @p dy)` keeps the origin within
 *        the format.
 */
lh_bool_t
lh_draw_state_can_translate(const lh_draw_state_t *self, lh_math_scalar_t dx, lh_math_scalar_t dy);

/** @brief True when a clip is open, so an unclip can close it. */
lh_bool_t
lh_draw_state_can_unclip(const lh_draw_state_t *self);

/**
 * @brief Where @p rect lands in list coordinates: moved by the translate and
 *        cut by the open clip.
 *
 * @param self State whose translate and clip apply.
 * @param rect Rectangle in local coordinates.
 * @param out  Receives the result; empty when the clip cuts it all away.
 * @return ::lh_bool_false when @p rect or the moved @p rect does not fit the
 *         format (@p out is then unchanged); ::lh_bool_true otherwise.
 */
lh_bool_t
lh_draw_state_try_measure(const lh_draw_state_t *self, const lh_math_rect_t *rect,
                          lh_math_rect_t *out);

/**
 * @brief Move the origin by `(@p dx, @p dy)`.
 *
 * @return ::lh_bool_false when ::lh_draw_state_can_translate says no; the
 *         state is then unchanged. ::lh_bool_true otherwise.
 */
lh_bool_t
lh_draw_state_try_translate(lh_draw_state_t *self, lh_math_scalar_t dx, lh_math_scalar_t dy);

/**
 * @brief Close the latest clip.
 *
 * @return ::lh_bool_false when no clip is open; ::lh_bool_true otherwise.
 */
lh_bool_t
lh_draw_state_try_unclip(lh_draw_state_t *self);

/** @brief ::lh_draw_state_try_translate, checked (::lh_runtime_error_code_not_accepted). */
lh_void
lh_draw_state_translate(lh_draw_state_t *self, lh_math_scalar_t dx, lh_math_scalar_t dy);

/**
 * @brief True when a clip to @p rect can be opened: fewer than
 *        ::LH_DRAW_STATE_CLIP_DEPTH are open and @p rect can be measured
 *        (::lh_draw_state_try_measure).
 */
lh_bool_t
lh_draw_state_can_clip(const lh_draw_state_t *self, const lh_math_rect_t *rect);

/** @brief ::lh_draw_state_try_unclip, checked (::lh_runtime_error_code_not_accepted). */
lh_void
lh_draw_state_unclip(lh_draw_state_t *self);

/**
 * @brief Open a clip to @p rect (local coordinates), cut by the open clip.
 *
 * @return ::lh_bool_false when ::lh_draw_state_can_clip says no; the state
 *         is then unchanged. ::lh_bool_true otherwise.
 */
lh_bool_t
lh_draw_state_try_clip(lh_draw_state_t *self, const lh_math_rect_t *rect);

/**
 * @brief True when @p command can be applied: a state command its `can_`
 *        allows, or any command that does not touch the state.
 */
lh_bool_t
lh_draw_state_can_apply(const lh_draw_state_t *self, const lh_draw_command_t *command);

/** @brief ::lh_draw_state_try_clip, checked (::lh_runtime_error_code_not_accepted). */
lh_void
lh_draw_state_clip(lh_draw_state_t *self, const lh_math_rect_t *rect);

/**
 * @brief Apply @p command when it is a translate, a clip or an unclip.
 *
 * The step both the canvas and the machine take for a state command.
 *
 * @return ::lh_bool_false when @p command is a state command that cannot be
 *         applied (the state is then unchanged); ::lh_bool_true otherwise,
 *         also when @p command is not a state command (nothing changes).
 */
lh_bool_t
lh_draw_state_try_apply(lh_draw_state_t *self, const lh_draw_command_t *command);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_STATE_H */
