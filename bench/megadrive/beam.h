/**
 * @file beam.h
 * @brief The beam helpers the Mega Drive bench stands share: waiting for the
 *        end of the vertical blank, waiting for a line of the active display,
 *        the line a play has to start at, and the scanlines between two
 *        readings of the frame counter and the HV counter.
 *
 * Every stand that measures a play has to put the beam somewhere known before
 * it starts, and has to say how long what it measured lasted. Each of them
 * answered those questions in a helper of its own, with the same body and a
 * name of its own; they are one entity here, so a stand says what it waits for
 * and not how the wait is written.
 *
 * The helpers read the VDP and nothing else: the beam's position comes from
 * the HV counter (lh/os/system/megadrive/vdp.h), which no read clears, so a
 * wait does not depend on what has read the status port. Nothing is owned,
 * nothing is kept between calls, and no helper needs an initialiser or a
 * deinit: they are functions of the beam's position at the moment they are
 * called.
 *
 * What a caller has to know:
 *
 * - ::lh_megadrive_bench_beam_wait_vblank_end waits for the blank before it
 *   waits for its end, so it means "the first line of the active display"
 *   wherever the beam was. A poll that only looks for "no blank" returns at
 *   once when the beam is already in the active display, which is not the line
 *   the name promises.
 * - ::lh_megadrive_bench_beam_wait_beam_line is exact only inside the active
 *   display: the V counter repeats six of its values inside the blank.
 * - ::lh_megadrive_bench_beam_play_start_line answers with the first line of
 *   the active display when a play does not fit in what is left of the frame.
 * - ::lh_megadrive_bench_beam_elapsed_scanlines only adds two readings; a
 *   count read in the first lines of a blank is a frame behind the beam, and
 *   that is the caller's timing to choose, not something this function
 *   corrects.
 */

#ifndef LH_BENCH_MEGADRIVE_BEAM_H
#define LH_BENCH_MEGADRIVE_BEAM_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/numeric/fixed/types.h>
#include <lh/core/void.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Wait until the beam leaves the vertical blank: the first line of the
 *        active display.
 *
 * The blank is waited for first (::lh_os_system_megadrive_vdp_wait_vblank_start),
 * then the beam is polled until it is no longer in one
 * (::lh_os_system_megadrive_vdp_is_beam_in_vblank over
 * ::lh_os_system_megadrive_vdp_get_hv_counter), so the wait means the same
 * thing wherever the beam was when it was called.
 *
 * Does not return while the beam is in a vertical blank. The VDP must be set
 * up for display; nothing is drawn, nothing is sent and nothing is kept.
 */
lh_void lh_megadrive_bench_beam_wait_vblank_end(lh_void);

/**
 * @brief Wait for line @p line of the active display.
 *
 * ::lh_megadrive_bench_beam_wait_vblank_end first, then the beam's line
 * (::lh_os_system_megadrive_vdp_get_beam_line) is polled until it is @p line
 * or later. The beam's line is exact from the first line of the active display
 * to its last — the V counter's repeat is inside the blank — so a play can be
 * started at a line a flush can follow.
 *
 * Does not return before the beam has reached @p line. A @p line inside the
 * blank is not a line this wait can be exact about, and a @p line past the
 * last line of the active display waits for the next frame's line.
 *
 * @param line The line of the active display to wait for; `0` is its first
 *             line.
 */
lh_void
lh_megadrive_bench_beam_wait_beam_line(lh_u32_t line);

/**
 * @brief The line of the frame at which a play of @p play_lines must start so
 *        that it ends by line @p phase of the blank that follows.
 *
 * A play writes only RAM, so it may start in the active display: it starts
 * `play_lines` lines before the blank line the flush has to be called at, and
 * the flush then goes at once in that blank. @p phase is that blank line —
 * what ::lh_os_system_megadrive_upload_get_latest_phase answers for the upload
 * the flush goes through, not a number a stand keeps.
 *
 * @param play_lines Lines the play takes.
 * @param phase      Line of the blank, counted from its start, at which the
 *                   flush that follows the play must still go at once.
 * @return `0` — the first line of the active display — when the play does not
 *         fit, so that its flush waits for the blank after it; otherwise
 *         `LH_OS_SYSTEM_MEGADRIVE_VDP_VBLANK_START_LINE + phase - play_lines`.
 */
lh_u32_t
lh_megadrive_bench_beam_play_start_line(lh_u32_t play_lines, lh_u32_t phase);

/**
 * @brief Scanlines between two readings of the frame counter and the HV
 *        counter.
 *
 * Each reading is turned into a line of a frame count that starts at the
 * beginning of a blank: the frame counter times the lines of a frame, plus the
 * line of the blank the HV counter is at
 * (::lh_os_system_megadrive_vdp_get_vblank_phase). The second minus the first
 * is what the two readings are apart.
 *
 * The readings themselves are the caller's: a frame count read in the first
 * lines of a blank is a frame behind the beam, because the level-6 interrupt
 * that keeps the counter is only raised by the start of a blank, and a phase
 * read inside the blank can be up to six lines short, because the V counter
 * repeats six of its values there. This function adds what it is given.
 *
 * @param f0  Frame count of the first reading.
 * @param hv0 HV counter of the first reading.
 * @param f1  Frame count of the second reading.
 * @param hv1 HV counter of the second reading.
 * @return `f1 * LH_OS_SYSTEM_MEGADRIVE_VDP_LINES_PER_FRAME + phase(hv1)` minus
 *         `f0 * LH_OS_SYSTEM_MEGADRIVE_VDP_LINES_PER_FRAME + phase(hv0)`, as a
 *         32-bit count of lines; `0` when both readings are the same line.
 */
lh_u32_t
lh_megadrive_bench_beam_elapsed_scanlines(lh_u32_t f0, lh_u16_t hv0, lh_u32_t f1, lh_u16_t hv1);

LH_COMPILER_EXTERN_C_END

#endif /* LH_BENCH_MEGADRIVE_BEAM_H */
