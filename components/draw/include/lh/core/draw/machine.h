/**
 * @file machine.h
 * @brief Play a display list on a backend: ::lh_draw_machine_t.
 *
 * The machine supplies drawing instructions to the platform-independent
 * ::lh_vm_run. It reads the bytes a canvas recorded (lh/core/draw/reader.h)
 * and calls the backend
 * (lh/core/draw/backend.h) once per primitive. It keeps the translate and
 * the clips (lh/core/draw/state.h) and places every primitive itself, so a
 * backend only covers the rectangles it is given.
 *
 * A frame redraws a damaged region. A chunk whose ink misses it is skipped:
 * by its size, without reading a command, or, when it carries
 * ::LH_DRAW_CHUNK_FLAG_STATE, by reading only its translates and clips, so the
 * chunks after it still land in the right place. Nothing is drawn outside the
 * damage.
 *
 * A broken list (bytes the reader refuses, a translate or a clip the state
 * cannot take) stops the frame: what was drawn stays, `end` is still called,
 * and the play reports failure. A clip left open at the end of the list is
 * not an error; the next frame starts with none.
 *
 * The machine owns nothing: the backend table, its context and the list are
 * the caller's. It needs no deinit and can play any number of frames.
 */

#ifndef LH_DRAW_MACHINE_H
#define LH_DRAW_MACHINE_H

#include <lh/core/draw/backend.h>
#include <lh/core/draw/machine/fields.h>
#include <lh/core/draw/reader.h>
#include <lh/core/draw/state.h>

/**
 * @struct lh_draw_machine
 * @brief A player of display lists bound to one backend.
 */
struct lh_draw_machine
{
    /** Members: ::lh_draw_machine_fields. */
    lh_draw_machine_fields(lh_draw_backend_t, lh_ptr, lh_draw_state_t, lh_math_rect_t,
                           lh_draw_image_t, lh_draw_mask_t, lh_usize_t);
};

/** @copybrief lh_draw_machine */
typedef struct lh_draw_machine lh_draw_machine_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The backend table the machine calls. */
const lh_draw_backend_t *
lh_draw_machine_get_backend(const lh_draw_machine_t *self);

/** @brief Store the backend table; it is not owned. */
lh_void
lh_draw_machine_set_backend(lh_draw_machine_t *self, const lh_draw_backend_t *backend);

/** @brief The backend's context, passed first into every slot. */
lh_ptr
lh_draw_machine_get_context(const lh_draw_machine_t *self);

/** @brief Store the backend's context; it is not owned. */
lh_void
lh_draw_machine_set_context(lh_draw_machine_t *self, lh_ptr context);

/** @brief The translate and the open clips of the list being played. */
const lh_draw_state_t *
lh_draw_machine_get_state(const lh_draw_machine_t *self);

/** @brief The translate and the open clips, to change in place. */
lh_draw_state_t *
lh_draw_machine_get_state_mut(lh_draw_machine_t *self);

/** @brief The region the current frame redraws, in list coordinates. */
const lh_math_rect_t *
lh_draw_machine_get_damage(const lh_draw_machine_t *self);

/** @brief The damage, to change in place. */
lh_math_rect_t *
lh_draw_machine_get_damage_mut(lh_draw_machine_t *self);

/** @brief Store the region the current frame redraws. */
lh_void
lh_draw_machine_set_damage(lh_draw_machine_t *self, const lh_math_rect_t *damage);

/** @brief The non-owned image table used by the current play. */
const lh_draw_image_t *
lh_draw_machine_get_images(const lh_draw_machine_t *self);

/** @brief Store the non-owned image table used by the current play. */
lh_void
lh_draw_machine_set_images(lh_draw_machine_t *self, const lh_draw_image_t *images);

/** @brief The number of entries in the current image table. */
lh_usize_t
lh_draw_machine_get_image_count(const lh_draw_machine_t *self);

/** @brief Store the number of entries in the current image table. */
lh_void
lh_draw_machine_set_image_count(lh_draw_machine_t *self, lh_usize_t image_count);

/** @brief The non-owned coverage mask table used by the current play. */
const lh_draw_mask_t *
lh_draw_machine_get_masks(const lh_draw_machine_t *self);

/** @brief Store the non-owned coverage mask table used by the current play. */
lh_void
lh_draw_machine_set_masks(lh_draw_machine_t *self, const lh_draw_mask_t *masks);

/** @brief The number of entries in the current coverage mask table. */
lh_usize_t
lh_draw_machine_get_mask_count(const lh_draw_machine_t *self);

/** @brief Store the number of entries in the current coverage mask table. */
lh_void
lh_draw_machine_set_mask_count(lh_draw_machine_t *self, lh_usize_t mask_count);

/**
 * @brief Bind @p self to @p backend and its @p context.
 *
 * @param self    Machine to set up.
 * @param backend Table to call; not owned, must outlive every play.
 * @param context The backend's context, passed first into every slot; may be
 *                ::lh_null when the backend needs none.
 */
lh_void
lh_draw_machine_init(lh_draw_machine_t *self, const lh_draw_backend_t *backend, lh_ptr context);

/**
 * @brief Run one command: apply a translate or a clip, or draw a primitive.
 *
 * A `fill_rect` is placed (::lh_draw_state_try_measure), cut by the damage,
 * and handed to the `fill_rect` slot unless nothing is left of it.
 *
 * @return ::lh_bool_false when the command cannot be run: a state command the
 *         state refuses, a rectangle that leaves the format, or a kind that is
 *         not a command. ::lh_bool_true otherwise.
 */
lh_bool_t
lh_draw_machine_try_run_command(lh_draw_machine_t *self, const lh_draw_command_t *command);

/**
 * @brief Decode and execute one drawing instruction, advancing @p next_pc
 * by its encoded size; state-only mode ignores drawing effects.
 * Returns ::lh_vm_result_continue on success, ::lh_vm_result_fault on failure.
 */
lh_vm_result_t
lh_draw_machine_step(lh_draw_machine_t *self, const lh_byte_t *instruction, lh_usize_t remaining,
                     lh_usize_t *next_pc, lh_bool_t draws);

/** @brief VM instruction-set callback for full drawing. */
lh_vm_result_t
lh_draw_machine_step_draw(lh_ptr context, const lh_byte_t *instruction, lh_usize_t remaining,
                          lh_usize_t *next_pc);

/** @brief VM instruction-set callback for state-only drawing chunks. */
lh_vm_result_t
lh_draw_machine_step_state(lh_ptr context, const lh_byte_t *instruction, lh_usize_t remaining,
                           lh_usize_t *next_pc);

/**
 * @brief Run the commands of the chunk @p reader has just read the header of.
 *
 * When the ink in @p header meets the damage, every command runs
 * (::lh_draw_machine_try_run_command). Otherwise only a chunk with
 * ::LH_DRAW_CHUNK_FLAG_STATE is read, and only its state commands applied; a
 * chunk without it is left for the next header read to skip.
 *
 * @return ::lh_bool_false when a command is refused or the commands do not
 *         end exactly at the end of the chunk; ::lh_bool_true otherwise.
 */
lh_bool_t
lh_draw_machine_try_run_chunk(lh_draw_machine_t *self, lh_draw_reader_t *reader,
                              const lh_draw_chunk_header_t *header);

/**
 * @brief Play @p size bytes of a display list at @p data as one frame over
 *        @p damage.
 *
 * Starts from no translate and no clip, calls `begin` (when set), runs every
 * chunk (::lh_draw_machine_try_run_chunk), and calls `end` (when set) also
 * after a broken list.
 *
 * @param self   Machine to play on.
 * @param data   The list; not null unless @p size is `0`. Not owned.
 * @param size   Bytes of the list.
 * @param damage Region to redraw, in list coordinates; for a full frame, the
 *               whole target.
 * @return ::lh_bool_false when the backend is not complete
 *         (::lh_draw_backend_is_complete; nothing is called then) or the list
 *         is broken; ::lh_bool_true otherwise.
 */
lh_bool_t
lh_draw_machine_try_play(lh_draw_machine_t *self, const lh_byte_t *data, lh_usize_t size,
                         const lh_math_rect_t *damage);

/**
 * @brief Play a display list with the caller-owned image table.
 * @return ::lh_bool_false when a blit index is outside the table or the list is broken.
 */
lh_bool_t
lh_draw_machine_try_play_with_images(lh_draw_machine_t *self, const lh_byte_t *data,
                                     lh_usize_t size, const lh_math_rect_t *damage,
                                     const lh_draw_image_t *images, lh_usize_t image_count);

/**
 * @brief Play a display list with the caller-owned coverage mask table.
 * @return ::lh_bool_false when a blit_mask index is outside the table or the list is broken.
 */
lh_bool_t
lh_draw_machine_try_play_with_masks(lh_draw_machine_t *self, const lh_byte_t *data, lh_usize_t size,
                                    const lh_math_rect_t *damage, const lh_draw_mask_t *masks,
                                    lh_usize_t mask_count);

/**
 * @brief Play a display list with caller-owned image and coverage mask tables.
 * @return ::lh_bool_false when an index is outside its table or the list is broken.
 */
lh_bool_t
lh_draw_machine_try_play_with_resources(lh_draw_machine_t *self, const lh_byte_t *data,
                                        lh_usize_t size, const lh_math_rect_t *damage,
                                        const lh_draw_image_t *images, lh_usize_t image_count,
                                        const lh_draw_mask_t *masks, lh_usize_t mask_count);

/** @brief ::lh_draw_machine_try_play, checked (::lh_runtime_error_code_not_accepted). */
lh_void
lh_draw_machine_play(lh_draw_machine_t *self, const lh_byte_t *data, lh_usize_t size,
                     const lh_math_rect_t *damage);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_MACHINE_H */
