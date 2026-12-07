/**
 * @file upload.h
 * @brief An upload to the Mega Drive's video RAM by DMA in vertical blank:
 *        the budget of a blank, the bytes used in it, and which blank they
 *        belong to. ::lh_os_system_megadrive_upload_t.
 *
 * The VDP's DMA is fast only while the display is off or in vertical blank
 * (lh/os/system/megadrive/vdp.h): the 68000 is halted until the copy ends,
 * and a copy that does not end before the beam leaves the blank tears the
 * picture.
 *
 * A blank takes a limited number of bytes — 7168 in H40, NTSC (measured,
 * bench/megadrive/dma.c) — so an upload keeps that budget and the bytes used
 * in the current blank: a run that fits in what is left of the blank goes at
 * once, a run that does not waits for the next blank, which starts a new
 * budget. Waiting for a blank is the only thing that costs a frame.
 *
 * "What is left of the blank" is two things at once, and the upload asks
 * both: the budget the blank has left
 * (::lh_os_system_megadrive_upload_has_room) and the lines the blank has left
 * (::lh_os_system_megadrive_upload_has_room_in_lines). A blank is 38 lines
 * and takes a budget of bytes, so a run of @p bytes takes
 * `bytes * 38 / budget` lines; the rule is `bytes * 38 <= lines_left *
 * budget`, which for the 4096 bytes of a whole plane's map is 22 lines.
 *
 * The bytes used belong to one blank, and which blank that is comes from the
 * frame counter (lh/os/system/megadrive/frame.h): a blank the upload has not
 * counted yet starts at zero used. The counter is kept by the level-6
 * interrupt, which the start of a blank only raises, so it is read once the
 * blank has run ::LH_OS_SYSTEM_MEGADRIVE_FRAME_SETTLED_PHASE lines — earlier
 * it is one frame behind the beam, and a blank would be taken for the one
 * before it. The vertical blank interrupt must therefore be on
 * (::lh_os_system_megadrive_frame_enable); without it no blank is ever told
 * from the one before and the budget is spent afresh in every one of them.
 *
 * Every upload to VRAM goes through this brick: the solid tiles of a tileset
 * (lh/os/system/megadrive/tileset.h), the map of a plane
 * (lh/os/system/megadrive/draw/map.h).
 */

#ifndef LH_SRC_OS_SYSTEM_MEGADRIVE_UPLOAD_H
#define LH_SRC_OS_SYSTEM_MEGADRIVE_UPLOAD_H

#include <lh/core/bool.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/ptr.h>
#include <lh/core/size.h>
#include <lh/os/system/megadrive/upload/fields.h>

/**
 * @def LH_OS_SYSTEM_MEGADRIVE_UPLOAD_LINES_MARGIN
 * @brief Lines of a blank that "lines left" never counts.
 *
 * The beam's phase in the blank
 * (::lh_os_system_megadrive_vdp_get_vblank_phase) is not monotone: the V
 * counter repeats `0xE5`..`0xEA`, so the phase reads 16 at the blank's line 10
 * and 11 at its line 11 — it steps back five lines at that jump, and a sample
 * taken in the six lines before it reads up to six lines late. A run that is
 * accepted on a sample and then meets the jump has five lines more than the
 * sample promised, so five lines of the blank are kept back: the phase a run
 * may start at is five lines earlier than the arithmetic of the budget alone
 * allows. For the 4096 bytes of a plane's map that is blank line 11 at the
 * latest, where the 22 lines the run takes would allow 16.
 *
 * The margin is arithmetic, not a state: it costs no memory and no read, and
 * it is the same in every blank. It is not checked on hardware.
 */
#define LH_OS_SYSTEM_MEGADRIVE_UPLOAD_LINES_MARGIN 5U

/**
 * @def LH_OS_SYSTEM_MEGADRIVE_UPLOAD_BLANK_NONE
 * @brief The blank of an upload that has counted none yet.
 *
 * No frame counter holds this value before it wraps: 2^32 frames of NTSC is
 * about 828 days.
 */
#define LH_OS_SYSTEM_MEGADRIVE_UPLOAD_BLANK_NONE 0xFFFFFFFFU

/**
 * @struct lh_os_system_megadrive_upload
 * @brief An upload to the Mega Drive's video RAM in vertical blank.
 */
struct lh_os_system_megadrive_upload
{
    /** Members: ::lh_os_system_megadrive_upload_fields. */
    lh_os_system_megadrive_upload_fields(lh_usize_t, lh_u32_t);
};

/** @copybrief lh_os_system_megadrive_upload */
typedef struct lh_os_system_megadrive_upload lh_os_system_megadrive_upload_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Bytes of DMA one vertical blank takes. */
lh_usize_t
lh_os_system_megadrive_upload_get_budget(const lh_os_system_megadrive_upload_t *self);

/** @brief Store the bytes of DMA one vertical blank takes. */
lh_void
lh_os_system_megadrive_upload_set_budget(lh_os_system_megadrive_upload_t *self, lh_usize_t budget);

/** @brief Bytes sent in the blank ::lh_os_system_megadrive_upload_get_blank names. */
lh_usize_t
lh_os_system_megadrive_upload_get_used(const lh_os_system_megadrive_upload_t *self);

/** @brief Store the bytes sent in the blank ::lh_os_system_megadrive_upload_get_blank names. */
lh_void
lh_os_system_megadrive_upload_set_used(lh_os_system_megadrive_upload_t *self, lh_usize_t used);

/**
 * @brief Which blank the bytes used belong to: the frame counter read once
 *        that blank had run ::LH_OS_SYSTEM_MEGADRIVE_FRAME_SETTLED_PHASE
 *        lines, or ::LH_OS_SYSTEM_MEGADRIVE_UPLOAD_BLANK_NONE when the upload
 *        has counted none yet.
 */
lh_u32_t
lh_os_system_megadrive_upload_get_blank(const lh_os_system_megadrive_upload_t *self);

/** @brief Store which blank the bytes used belong to. */
lh_void
lh_os_system_megadrive_upload_set_blank(lh_os_system_megadrive_upload_t *self, lh_u32_t blank);

/**
 * @brief Set @p self up to send @p budget bytes of DMA in one vertical blank;
 *        nothing is sent yet, and no blank is counted.
 *
 * @param self   The upload.
 * @param budget Bytes of DMA one vertical blank takes (7168 in H40, NTSC).
 */
lh_void
lh_os_system_megadrive_upload_init(lh_os_system_megadrive_upload_t *self, lh_usize_t budget);

/**
 * @brief The largest run a vertical blank takes from its first line: the most
 *        bytes for which ::lh_os_system_megadrive_upload_has_room_in_lines
 *        holds with every line a blank offers
 *        (::lh_os_system_megadrive_upload_get_lines_left at phase `0`).
 *
 * The blank's rule turned around: `bytes * 38 <= lines_left * budget` is
 * `bytes <= lines_left * budget / 38`. What
 * ::lh_os_system_megadrive_upload_get_part cuts a transfer by, and what
 * ::lh_os_system_megadrive_upload_reserve requires of a run it is asked for.
 * Pure: it reads no port and keeps no state.
 *
 * A blank takes its whole budget only at its very first line, and the margin
 * keeps five lines back, so the run is smaller than the budget: 6224 of 7168
 * bytes in H40, NTSC. A budget whose product with the lines does not fit
 * ::lh_usize_t gives `0`, like the rule it is built on.
 *
 * @param self The upload; its budget is the blank's.
 * @return The largest run a blank takes from its first line.
 */
lh_usize_t
lh_os_system_megadrive_upload_get_blank_run(const lh_os_system_megadrive_upload_t *self);

/**
 * @brief Bytes of the next part of a transfer of @p bytes: what one vertical
 *        blank takes from its first line
 *        (::lh_os_system_megadrive_upload_get_blank_run), or the whole transfer
 *        when it is smaller than that.
 *
 * A transfer larger than that run is sent in parts of the run, one blank each;
 * a transfer that fits is one part. Nothing is checked: a budget too small for
 * a single line gives a part of zero bytes, and a caller that loops on parts
 * would never end, so the budget has to be positive.
 *
 * @param self  The upload.
 * @param bytes Bytes left to send; positive.
 * @return The smaller of @p bytes and the blank's run.
 */
lh_usize_t
lh_os_system_megadrive_upload_get_part(const lh_os_system_megadrive_upload_t *self,
                                       lh_usize_t bytes);

/**
 * @brief Whether the vertical blank being filled still has @p bytes of its
 *        budget left.
 *
 * What ::lh_os_system_megadrive_upload_reserve asks before it sends without
 * waiting for the next blank: the bytes already sent in this blank plus
 * @p bytes, against the budget. The beam may have left the blank without the
 * upload knowing — it waits only when it has to — so a true answer is what
 * the budget allows, never more than what the blank still has.
 *
 * @param self  The upload.
 * @param bytes Bytes the caller wants to send.
 * @return `lh_bool_true` when @p bytes fit in what is left of the budget;
 *         `lh_bool_false` otherwise, including when the bytes used already
 *         exceed the budget.
 */
lh_bool_t
lh_os_system_megadrive_upload_has_room(const lh_os_system_megadrive_upload_t *self,
                                       lh_usize_t bytes);

/**
 * @brief How many lines of the vertical blank are left when the beam is
 *        ::LH_OS_SYSTEM_MEGADRIVE_UPLOAD_LINES_MARGIN lines or more into it,
 *        counted from the phase @p phase.
 *
 * The lines a run may still take: the blank's
 * ::LH_OS_SYSTEM_MEGADRIVE_VDP_VBLANK_LINES less the phase, less the margin.
 * Pure: it reads no port and keeps no state, so it is checked on the machine
 * this repository is developed on
 * (test/src/lh/os/system/megadrive/upload.cpp) and may be called with any
 * phase.
 *
 * @param phase The beam's line counted from the start of the blank
 *              (::lh_os_system_megadrive_vdp_get_vblank_phase), `0..261`;
 *              anything from 33 on, the blank's own last line included, has
 *              nothing left.
 * @return The lines left, `0..33`.
 */
lh_u32_t
lh_os_system_megadrive_upload_get_lines_left(lh_u32_t phase);

/**
 * @brief Whether a run of @p bytes ends before the vertical blank does when
 *        ::lh_os_system_megadrive_upload_get_lines_left says @p lines_left
 *        lines are left.
 *
 * The rule of the blank: a blank of
 * ::LH_OS_SYSTEM_MEGADRIVE_VDP_VBLANK_LINES lines takes the budget, so
 * `bytes * lines <= lines_left * budget`. Pure, like the brick it is built
 * on. A product that does not fit ::lh_usize_t is refused: nothing is known
 * about it, and refusing costs a blank's wait while sending costs the picture.
 *
 * @param self       The upload; its budget is the blank's.
 * @param bytes      Bytes the caller wants to send.
 * @param lines_left Lines the blank has left
 *                   (::lh_os_system_megadrive_upload_get_lines_left).
 * @return `lh_bool_true` when the run ends inside the blank;
 *         `lh_bool_false` otherwise.
 */
lh_bool_t
lh_os_system_megadrive_upload_has_room_in_lines(const lh_os_system_megadrive_upload_t *self,
                                                lh_usize_t bytes, lh_u32_t lines_left);

/**
 * @brief The last line of a vertical blank at which a run of @p bytes still
 *        goes at once: the largest phase for which
 *        ::lh_os_system_megadrive_upload_has_room_in_lines holds.
 *
 * What a host that starts a play so that it ends inside a blank needs: the
 * play must end by this phase, or the run waits for the next blank. Pure.
 *
 * @param self  The upload; its budget is the blank's.
 * @param bytes Bytes the caller wants to send.
 * @param out   Receives the phase, `0` when the run goes at the blank's first
 *              line only; unchanged when no line takes it.
 * @return `lh_bool_false` when no line of a blank takes @p bytes — the run
 *         needs more lines than a blank has left once the margin is taken
 *         off (a whole budget does, and goes at the start of a blank it waits
 *         for instead); ::lh_bool_true otherwise.
 */
lh_bool_t
lh_os_system_megadrive_upload_try_get_latest_phase(const lh_os_system_megadrive_upload_t *self,
                                                   lh_usize_t bytes, lh_u32_t *out);

/**
 * @brief ::lh_os_system_megadrive_upload_try_get_latest_phase, checked
 *        (::lh_runtime_error_code_out_of_range).
 */
lh_u32_t
lh_os_system_megadrive_upload_get_latest_phase(const lh_os_system_megadrive_upload_t *self,
                                               lh_usize_t bytes);

/**
 * @brief Make room in vertical blank for @p bytes of DMA: send at once when
 *        the beam is in a blank that has the budget and the lines for it,
 *        and wait for the next blank otherwise; then count them as used.
 *
 * The beam's blank is counted first: when the beam is in a blank, the wait for
 * its ::LH_OS_SYSTEM_MEGADRIVE_FRAME_SETTLED_PHASE-th line (at most two
 * lines) makes the frame counter a blank's identity that does not lag, and a
 * blank other than the one the bytes used belong to starts at zero used.
 * A run that does not fit in what is left of that blank — of its budget, or of
 * its lines — waits for the next blank instead, which starts a new budget;
 * that run goes at the blank's first line, which is what the budget's
 * measurement covers (bench/megadrive/dma.c).
 *
 * The vertical blank interrupt must be on
 * (::lh_os_system_megadrive_frame_enable): the blank is identified by the
 * frame counter it starts.
 *
 * The run has to fit in what a blank has left at its first line
 * (::lh_os_system_megadrive_upload_get_blank_run), and that is checked: a
 * larger run is not cut here but refused
 * (::lh_runtime_error_code_out_of_range), because a blank the upload waited
 * for takes it at its first line and nothing asks again.
 * ::lh_os_system_megadrive_upload_send cuts a transfer into such runs before it
 * reserves them.
 */
lh_void
lh_os_system_megadrive_upload_reserve(lh_os_system_megadrive_upload_t *self, lh_usize_t bytes);

/**
 * @brief Send @p bytes from @p source to VRAM @p address by DMA in vertical
 *        blank, in parts of at most what a blank takes from its first line
 *        (::lh_os_system_megadrive_upload_get_blank_run).
 *
 * @param self    The upload.
 * @param source  Word-aligned RAM.
 * @param address The VRAM address.
 * @param bytes   Even.
 */
lh_void
lh_os_system_megadrive_upload_send(lh_os_system_megadrive_upload_t *self, const lh_byte_t *source,
                                   lh_usize_t address, lh_usize_t bytes);

LH_COMPILER_EXTERN_C_END

#endif /* LH_SRC_OS_SYSTEM_MEGADRIVE_UPLOAD_H */
