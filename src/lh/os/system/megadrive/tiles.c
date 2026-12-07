/**
 * @file tiles.c
 * @brief The Mega Drive's 4-bit tile: the byte a solid tile is made of.
 */

#include <lh/os/system/megadrive/tiles.h>

#include <lh/core/bit/ops.h>
#include <lh/core/cast/static.h>

lh_byte_t
lh_os_system_megadrive_tiles_get_pair(lh_u8_t index)
{
    return lh_cast_static(lh_byte_t, lh_bit_or(lh_bit_shl(index, 4), index));
}
