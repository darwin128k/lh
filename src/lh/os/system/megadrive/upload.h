/**
 * @file upload.h
 * @brief An upload to the Mega Drive's video RAM by DMA in vertical blank:
 *        the budget of a blank and the bytes used in it.
 *        ::lh_os_system_megadrive_upload_t.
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
 * @struct lh_os_system_megadrive_upload
 * @brief An upload to the Mega Drive's video RAM in vertical blank.
 */
struct lh_os_system_megadrive_upload
{
    /** Members: ::lh_os_system_megadrive_upload_fields. */
    lh_os_system_megadrive_upload_fields(lh_usize_t);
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

/** @brief Bytes sent in the current blank so far. */
lh_usize_t
lh_os_system_megadrive_upload_get_used(const lh_os_system_megadrive_upload_t *self);

/** @brief Store the bytes sent in the current blank so far. */
lh_void
lh_os_system_megadrive_upload_set_used(lh_os_system_megadrive_upload_t *self, lh_usize_t used);

/**
 * @brief Set @p self up to send @p budget bytes of DMA in one vertical blank;
 *        nothing is sent yet.
 *
 * @param self   The upload.
 * @param budget Bytes of DMA one vertical blank takes (7168 in H40, NTSC).
 */
lh_void
lh_os_system_megadrive_upload_init(lh_os_system_megadrive_upload_t *self, lh_usize_t budget);

/**
 * @brief Bytes of the next part of a transfer of @p bytes: what one vertical
 *        blank can take, or the whole transfer when it is smaller than that.
 *
 * A transfer larger than a blank's budget is sent in parts of the budget, one
 * blank each; a transfer that fits is one part. Nothing is checked: a budget
 * of zero gives a part of zero bytes, and a caller that loops on parts would
 * never end, so the budget has to be positive.
 *
 * @param self  The upload.
 * @param bytes Bytes left to send; positive.
 * @return The smaller of @p bytes and the budget.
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
 * @brief Make room in vertical blank for @p bytes of DMA: wait for the next
 *        blank when the beam is not in one, or when the current one has less
 *        than @p bytes of its budget left; then count them as used.
 *
 * Waiting starts a new blank's budget. Without waiting, a blank the beam
 * reached on its own is counted as the last one waited for: the budget left
 * may be smaller than counted, never larger.
 */
lh_void
lh_os_system_megadrive_upload_reserve(lh_os_system_megadrive_upload_t *self, lh_usize_t bytes);

/**
 * @brief Send @p bytes from @p source to VRAM @p address by DMA in vertical
 *        blank, in parts of at most the budget.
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
