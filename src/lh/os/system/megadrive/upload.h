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
 * Every upload to VRAM goes through this brick: the tiles of a piece
 * (lh/os/system/megadrive/draw.h), the solid tiles of a tileset
 * (lh/os/system/megadrive/tileset.h), the map of a plane
 * (lh/os/system/megadrive/draw/map.h).
 */

#ifndef LH_SRC_OS_SYSTEM_MEGADRIVE_UPLOAD_H
#define LH_SRC_OS_SYSTEM_MEGADRIVE_UPLOAD_H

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
