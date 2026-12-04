/**
 * @file tileset.h
 * @brief The Mega Drive's tileset: the solid tile of every colour of a line of
 *        CRAM, and the tile index each of them has.
 *        ::lh_os_system_megadrive_tileset_t.
 *
 * A plane's map names tiles, not colours: a cell's entry is the index of a
 * tile in VRAM, and the tile's pixels are indices into a line of CRAM. So a
 * rectangle of one colour is one tile — solid, all its pixels the colour's
 * index — and a backend that draws into a map puts a colour in a cell by
 * naming that tile.
 *
 * A tile is 32 bytes (lh/os/system/megadrive/tiles.h): 8 rows of 4 bytes,
 * each byte two pixels of the same index. The solid tile of index `i` is 32
 * bytes of `i * 0x11`: the pair of two pixels of that index
 * (::lh_os_system_megadrive_tiles_get_pair). The tiles of a line of CRAM are
 * 16 of them, 512 bytes.
 *
 * The tiles sit in VRAM at an address the host picks, and that address has a
 * limit of its own: a plane's map names a tile with eleven bits, so it can
 * name every tile of VRAM (2048 of them, 32 bytes each). The address only has
 * to leave the tiles themselves in VRAM.
 *
 * The tiles are built in RAM and sent to VRAM by DMA in vertical blank
 * (lh/os/system/megadrive/upload.h).
 */

#ifndef LH_SRC_OS_SYSTEM_MEGADRIVE_TILESET_H
#define LH_SRC_OS_SYSTEM_MEGADRIVE_TILESET_H

#include <lh/os/system/megadrive/tileset/fields.h>
#include <lh/os/system/megadrive/upload.h>

/**
 * @def LH_OS_SYSTEM_MEGADRIVE_TILESET_SIZE
 * @brief Bytes of the tiles of a line of CRAM: 16 tiles of 32 bytes.
 */
#define LH_OS_SYSTEM_MEGADRIVE_TILESET_SIZE 512U

/**
 * @struct lh_os_system_megadrive_tileset
 * @brief The solid tiles of a line of CRAM.
 */
struct lh_os_system_megadrive_tileset
{
    /** Members: ::lh_os_system_megadrive_tileset_fields. */
    lh_os_system_megadrive_tileset_fields(lh_byte_t, lh_usize_t, lh_u16_t,
                                          lh_os_system_megadrive_upload_t);
};

/** @copybrief lh_os_system_megadrive_tileset */
typedef struct lh_os_system_megadrive_tileset lh_os_system_megadrive_tileset_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The RAM of the tiles themselves. */
lh_byte_t *
lh_os_system_megadrive_tileset_get_buffer_mut(lh_os_system_megadrive_tileset_t *self);

/** @brief Store the RAM of the tiles themselves; word-aligned, not owned. */
lh_void
lh_os_system_megadrive_tileset_set_buffer(lh_os_system_megadrive_tileset_t *self,
                                          lh_byte_t *buffer);

/** @brief Bytes of the buffer. */
lh_usize_t
lh_os_system_megadrive_tileset_get_capacity(const lh_os_system_megadrive_tileset_t *self);

/** @brief Store the bytes of the buffer. */
lh_void
lh_os_system_megadrive_tileset_set_capacity(lh_os_system_megadrive_tileset_t *self,
                                            lh_usize_t capacity);

/** @brief The VRAM address of the first of the tiles. */
lh_u16_t
lh_os_system_megadrive_tileset_get_address(const lh_os_system_megadrive_tileset_t *self);

/** @brief Store the VRAM address of the first of the tiles. */
lh_void
lh_os_system_megadrive_tileset_set_address(lh_os_system_megadrive_tileset_t *self,
                                           lh_u16_t address);

/** @brief How the tiles go to VRAM. */
const lh_os_system_megadrive_upload_t *
lh_os_system_megadrive_tileset_get_upload(const lh_os_system_megadrive_tileset_t *self);

/** @brief How the tiles go to VRAM, to change. */
lh_os_system_megadrive_upload_t *
lh_os_system_megadrive_tileset_get_upload_mut(lh_os_system_megadrive_tileset_t *self);

/**
 * @brief Set @p self up to hold the tiles of a line of CRAM at @p address in
 *        VRAM: an empty buffer, an upload with a blank's budget.
 *
 * @param self     The tileset.
 * @param buffer   Word-aligned RAM for the tiles; not owned; at least
 *                 ::LH_OS_SYSTEM_MEGADRIVE_TILESET_SIZE bytes.
 * @param capacity Bytes of @p buffer.
 * @param address  The VRAM address of the first tile; the tiles have to fit in
 *                 VRAM after it.
 * @param budget   Bytes of DMA one vertical blank takes (7168 in H40, NTSC).
 */
lh_void
lh_os_system_megadrive_tileset_init(lh_os_system_megadrive_tileset_t *self, lh_byte_t *buffer,
                                    lh_usize_t capacity, lh_u16_t address, lh_usize_t budget);

/**
 * @brief Write the solid tiles into the buffer: the tile of index @p i is
 *        32 bytes of that index.
 *
 * A buffer too small for the tiles of a line of CRAM is a checked failure.
 */
lh_void
lh_os_system_megadrive_tileset_build(lh_os_system_megadrive_tileset_t *self);

/**
 * @brief Send the tiles to VRAM by DMA in vertical blank: the whole tileset is
 *        one run of ::LH_OS_SYSTEM_MEGADRIVE_TILESET_SIZE bytes.
 */
lh_void
lh_os_system_megadrive_tileset_send(lh_os_system_megadrive_tileset_t *self);

/**
 * @brief The tile index the solid tile of the colour @p index has: what a
 *        plane's map names to show that colour.
 *
 * @param self  The tileset.
 * @param index The colour's index in the line of CRAM, below 16.
 * @return The index of the tile, from the address of the first one.
 */
lh_u16_t
lh_os_system_megadrive_tileset_get_tile_index(const lh_os_system_megadrive_tileset_t *self,
                                              lh_u8_t index);

LH_COMPILER_EXTERN_C_END

#endif /* LH_SRC_OS_SYSTEM_MEGADRIVE_TILESET_H */
