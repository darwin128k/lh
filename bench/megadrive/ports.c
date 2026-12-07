/**
 * @file ports.c
 * @brief The port-touching half of the Mega Drive's map backend, checked
 *        against a real VDP.
 *
 * The map backend's chain ends in writes to the VDP's own addresses, and those
 * cannot be checked on the machine this repository is developed on: a DMA that
 * has to fit inside a vertical blank, a command that selects a memory and an
 * address, what CRAM, VRAM and a plane's map hold afterwards. This stand does
 * each of them on a 68000 and reads the VDP back, so every port function of
 * cram.h, screen.h, tileset.h, upload.h, draw/map.h and vdp.h is exercised and
 * its result compared with what it should be.
 *
 * What it checks, in order:
 *
 * - `cram_write_colors`: a whole line of CRAM, then three colours at an index
 *   that is not zero, each read back through a CRAM read command;
 * - `tileset_build` and `tileset_send`: the solid tiles of the line, sent by
 *   DMA in vertical blank, read back from VRAM;
 * - `upload_send`: a transfer of three budgets' worth of bytes, cut into parts
 *   of one blank each, read back from VRAM; `upload_frames` is how many
 *   vertical blanks it took;
 * - `screen_fill`: a whole plane written through the data port, read back;
 * - `draw_map_fill_rect` and `draw_map_flush`: a rectangle drawn into the map
 *   in RAM, one DMA of the whole plane, and the 2048 cells of the plane read
 *   back against the map the backend drew into.
 *
 * The results stay in RAM for a debugger (ports.gdb stops at `_halt`;
 * `volatile`, so link-time optimization keeps what only a debugger reads):
 * `cram_differing`, `cram_offset_differing`, `tileset_differing`,
 * `upload_differing`, `screen_fill_differing`, `flush_differing` (how many
 * words read back differ from what was written — 0 when the VDP holds what it
 * should), and `upload_frames` / `flush_bytes` (what the upload cost and what
 * one flush sends).
 */

#include <lh/os/system/megadrive/color.h>
#include <lh/os/system/megadrive/cram.h>
#include <lh/os/system/megadrive/draw/map.h>
#include <lh/os/system/megadrive/frame.h>
#include <lh/os/system/megadrive/tiles.h>
#include <lh/os/system/megadrive/vdp.h>

#define DMA_BUDGET 7168U

/* The plane the map backend draws into, and the plane behind it. */
#define PLANE_ADDRESS 0xC000U
#define PLANE_B_ADDRESS 0xE000U
/* The solid tiles: the first tiles of VRAM, so a cell of the map can name
   them. */
#define TILESET_ADDRESS 0x0000U
/* A transfer larger than one blank, sent by the upload: free VRAM, past the
   tiles and before the planes. */
#define UPLOAD_ADDRESS 0x1000U
#define UPLOAD_BYTES 20000U

/* The 16 colours of CRAM line 0, 0xRRGGBBAA. */
const lh_u32_t colors[LH_OS_SYSTEM_MEGADRIVE_CRAM_LINE_COLORS] = {
    0x202840FFU, 0x000000FFU, 0xE0E0E0FFU, 0x2060C0FFU, 0xC04020FFU, 0x20A040FFU,
    0xE0C020FFU, 0x8040C0FFU, 0x606060FFU, 0xFFFFFFFFU, 0x40C0E0FFU, 0xE08040FFU,
    0x404040FFU, 0xA0A0A0FFU, 0x800000FFU, 0x004080FFU,
};

/* Three colours written over the line, at an index that is not zero. */
const lh_u32_t overrides[3] = {0xFFFFFFFFU, 0x000000FFU, 0xE0E0E0FFU};

/* The plane's map in RAM, the solid tiles of the tileset, and the bytes the
   upload sends. */
lh_u16_t map_cells[LH_OS_SYSTEM_MEGADRIVE_DRAW_MAP_CELLS];
lh_u32_t solid_tiles[LH_OS_SYSTEM_MEGADRIVE_TILESET_SIZE / 4U];
lh_u16_t source[UPLOAD_BYTES / 2U];

volatile lh_usize_t cram_differing;
volatile lh_usize_t cram_offset_differing;
volatile lh_usize_t tileset_differing;
volatile lh_usize_t upload_differing;
volatile lh_u32_t upload_frames;
volatile lh_usize_t screen_fill_differing;
volatile lh_usize_t flush_differing;
volatile lh_usize_t flush_bytes;

/* Mode 5, 320x224, display, DMA and the vertical blank interrupt on; plane A
   at 0xC000, B at 0xE000, window 0xF000, sprites 0xD800, H scroll 0xFC00;
   64x32 planes; backdrop colour 0; auto-increment 2. */
const lh_u8_t vdp_registers[] = {0x04, 0x74, 0x30, 0x3C, 0x07, 0x6C, 0x00, 0x00, 0x00, 0x00,
                                 0xFF, 0x00, 0x81, 0x3F, 0x00, 0x02, 0x01, 0x00, 0x00};

lh_void
set_up_screen(lh_void)
{
    (lh_void) lh_os_system_megadrive_vdp_get_status();
    for (lh_u8_t i = 0U; i < sizeof(vdp_registers); ++i)
    {
        lh_os_system_megadrive_vdp_set_register(i, vdp_registers[i]);
    }
}

/* How many of the @p count colours CRAM holds from colour @p index on differ
   from the CRAM words of @p line. */
lh_usize_t
count_cram_differing(lh_u16_t index, const lh_u32_t *line, lh_usize_t count)
{
    lh_usize_t differing = 0U;
    lh_os_system_megadrive_vdp_write_command(lh_os_system_megadrive_vdp_get_cram_read_command(
        lh_os_system_megadrive_cram_get_address(index)));
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        if (lh_os_system_megadrive_vdp_read_data() != lh_os_system_megadrive_color_to_cram(line[i]))
        {
            ++differing;
        }
    }
    return differing;
}

/* How many words of the tileset's tiles in VRAM differ from the solid tile of
   the colour they belong to: every byte of the tile of index `i` is
   `i * 0x11`. */
lh_usize_t
count_tileset_differing(lh_void)
{
    lh_usize_t differing = 0U;
    lh_os_system_megadrive_vdp_write_command(
        lh_os_system_megadrive_vdp_get_vram_read_command(TILESET_ADDRESS));
    for (lh_u8_t index = 0U; index < LH_OS_SYSTEM_MEGADRIVE_CRAM_LINE_COLORS; ++index)
    {
        const lh_u16_t pair = lh_os_system_megadrive_tiles_get_pair(index);
        for (lh_usize_t byte = 0U; byte < LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE / 2U;
             ++byte)
        {
            if (lh_os_system_megadrive_vdp_read_data() != lh_cast_static(lh_u16_t, pair * 0x0101U))
            {
                ++differing;
            }
        }
    }
    return differing;
}

/* How many words of what the upload sent differ from the bytes it was sent
   from. */
lh_usize_t
count_upload_differing(lh_void)
{
    lh_usize_t differing = 0U;
    lh_os_system_megadrive_vdp_write_command(
        lh_os_system_megadrive_vdp_get_vram_read_command(UPLOAD_ADDRESS));
    for (lh_usize_t word = 0U; word < UPLOAD_BYTES / 2U; ++word)
    {
        if (lh_os_system_megadrive_vdp_read_data() != source[word])
        {
            ++differing;
        }
    }
    return differing;
}

/* How many cells of the plane at @p plane_address name a tile other than
   @p tile_index. */
lh_usize_t
count_plane_differing(lh_u16_t plane_address, lh_u16_t tile_index)
{
    lh_usize_t differing = 0U;
    lh_os_system_megadrive_vdp_write_command(
        lh_os_system_megadrive_vdp_get_vram_read_command(plane_address));
    for (lh_usize_t cell = 0U; cell < LH_OS_SYSTEM_MEGADRIVE_DRAW_MAP_CELLS; ++cell)
    {
        if (lh_os_system_megadrive_vdp_read_data() != tile_index)
        {
            ++differing;
        }
    }
    return differing;
}

/* How many cells of the plane in VRAM differ from the map the backend drew
   into: 0 when the flush put the whole plane there. */
lh_usize_t
count_flush_differing(const lh_os_system_megadrive_draw_map_t *map_backend)
{
    const lh_byte_t *cells = lh_os_system_megadrive_draw_map_get_cells(map_backend);
    lh_usize_t differing = 0U;
    lh_os_system_megadrive_vdp_write_command(lh_os_system_megadrive_vdp_get_vram_read_command(
        lh_os_system_megadrive_draw_map_get_plane_address(map_backend)));
    for (lh_usize_t cell = 0U; cell < LH_OS_SYSTEM_MEGADRIVE_DRAW_MAP_CELLS; ++cell)
    {
        if (lh_os_system_megadrive_vdp_read_data() !=
            lh_os_system_megadrive_draw_map_get_cell(cells, cell))
        {
            ++differing;
        }
    }
    return differing;
}

int
main(lh_void)
{
    set_up_screen();
    lh_os_system_megadrive_frame_enable();

    /* CRAM: a whole line, then three colours at an index that is not zero. */
    lh_os_system_megadrive_cram_write_colors(0U, colors, LH_OS_SYSTEM_MEGADRIVE_CRAM_LINE_COLORS);
    cram_differing = count_cram_differing(0U, colors, LH_OS_SYSTEM_MEGADRIVE_CRAM_LINE_COLORS);
    lh_os_system_megadrive_cram_write_colors(5U, overrides, 3U);
    cram_offset_differing = count_cram_differing(5U, overrides, 3U);

    /* The tileset: built in RAM, sent by DMA in vertical blank. */
    lh_os_system_megadrive_tileset_t tileset;
    lh_os_system_megadrive_tileset_init(&tileset, (lh_byte_t *)solid_tiles,
                                        LH_OS_SYSTEM_MEGADRIVE_TILESET_SIZE, TILESET_ADDRESS,
                                        DMA_BUDGET);
    lh_os_system_megadrive_tileset_build(&tileset);
    lh_os_system_megadrive_tileset_send(&tileset);
    tileset_differing = count_tileset_differing();

    /* An upload larger than one blank: cut into parts of a budget each. */
    for (lh_usize_t word = 0U; word < UPLOAD_BYTES / 2U; ++word)
    {
        source[word] = lh_cast_static(lh_u16_t, word * 7U + 3U);
    }
    lh_os_system_megadrive_upload_t upload;
    lh_os_system_megadrive_upload_init(&upload, DMA_BUDGET);
    const lh_u32_t start = lh_os_system_megadrive_frame_get_count();
    lh_os_system_megadrive_upload_send(&upload, (const lh_byte_t *)source, UPLOAD_ADDRESS,
                                       UPLOAD_BYTES);
    upload_frames = lh_os_system_megadrive_frame_get_count() - start;
    upload_differing = count_upload_differing();

    /* A plane filled through the data port. */
    lh_os_system_megadrive_screen_fill(PLANE_B_ADDRESS, 0U);
    screen_fill_differing = count_plane_differing(PLANE_B_ADDRESS, 0U);

    /* The map backend: a rectangle into the map in RAM, one flush of the whole
       plane. */
    lh_os_system_megadrive_draw_map_t map_backend;
    lh_os_system_megadrive_draw_map_init(&map_backend, (lh_byte_t *)map_cells,
                                         LH_OS_SYSTEM_MEGADRIVE_DRAW_MAP_CELLS, PLANE_ADDRESS,
                                         &tileset, DMA_BUDGET);
    lh_math_rect_t rectangle;
    lh_math_rect_init(&rectangle, 8, 16, 16, 16);
    lh_os_system_megadrive_draw_map_fill_rect(&map_backend, &rectangle, 3U);
    lh_os_system_megadrive_draw_map_flush(&map_backend);
    flush_bytes = lh_os_system_megadrive_draw_map_get_flush_bytes(&map_backend);
    flush_differing = count_flush_differing(&map_backend);

    /* Back in crt0.s, which stops at _halt: a debugger breaks there. */
    return 0;
}
