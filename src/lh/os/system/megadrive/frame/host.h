/**
 * @file host.h
 * @brief The Mega Drive's frame host: one entity that owns the chain a frame
 *        goes through — the machine, the colour converter and the map backend
 *        — and the flush that sends the plane's map to VRAM.
 *        ::lh_os_system_megadrive_frame_host_t.
 *
 * A program that draws a frame used to assemble that chain by hand: the map
 * backend, the table of its slots, the palette, the converter, the table of
 * the converter's slots and the machine, each wired to the next by address.
 * The host owns all six by value and wires them in
 * ::lh_os_system_megadrive_frame_host_init, so a caller hands it only what it
 * does not own — the plane's map in RAM, the tileset, the palette's colours
 * and the DMA budget — and then plays frames:
 *
 *     machine -> converter (palette: colour -> index) -> map backend
 *
 * The host keeps nothing of its own: no frame counter, no copy of the map, no
 * damage of its own. What a frame uploaded is asked of the bricks it owns —
 * ::lh_os_system_megadrive_frame_host_get_flush_bytes for the bytes a flush
 * sends, ::lh_os_system_megadrive_frame_host_get_map for the upload's `used`,
 * `blank` and `get_latest_phase`. The frame counter
 * (lh/os/system/megadrive/frame.h) is deliberately not read here: it is only
 * a blank's identity once that blank has run
 * ::LH_OS_SYSTEM_MEGADRIVE_FRAME_SETTLED_PHASE lines, which is the caller's
 * own timing, and a host that read it would tie a frame to a phase it does
 * not choose.
 *
 * The API is two halves. The pure half — `try_play` and `play` — runs the
 * machine and nothing else: no port is touched and nothing is sent, so it
 * means something on any machine. The port half — `flush`, `try_frame` and
 * `frame` — sends the plane's map to VRAM by DMA in vertical blank, and
 * therefore only means something against the VDP.
 *
 * The host needs no deinit and can play any number of frames. It must stay
 * where it was set up: the chain inside it is wired by address.
 */

#ifndef LH_SRC_OS_SYSTEM_MEGADRIVE_FRAME_HOST_H
#define LH_SRC_OS_SYSTEM_MEGADRIVE_FRAME_HOST_H

#include <lh/core/draw/converter/backend.h>
#include <lh/core/draw/machine.h>
#include <lh/core/draw/palette.h>
#include <lh/os/system/megadrive/draw/map.h>
#include <lh/os/system/megadrive/frame/host/fields.h>

/**
 * @struct lh_os_system_megadrive_frame_host
 * @brief The Mega Drive's frame host: the chain a frame goes through, owned.
 */
struct lh_os_system_megadrive_frame_host
{
    /** Members: ::lh_os_system_megadrive_frame_host_fields. */
    lh_os_system_megadrive_frame_host_fields(lh_os_system_megadrive_draw_map_t, lh_draw_backend_t,
                                             lh_draw_palette_t, lh_draw_converter_t,
                                             lh_draw_machine_t);
};

/** @copybrief lh_os_system_megadrive_frame_host */
typedef struct lh_os_system_megadrive_frame_host lh_os_system_megadrive_frame_host_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The map backend the host draws into: the plane's map in RAM. */
const lh_os_system_megadrive_draw_map_t *
lh_os_system_megadrive_frame_host_get_map(const lh_os_system_megadrive_frame_host_t *self);

/** @brief The map backend, to change. */
lh_os_system_megadrive_draw_map_t *
lh_os_system_megadrive_frame_host_get_map_mut(lh_os_system_megadrive_frame_host_t *self);

/** @brief The table of the map backend's slots. */
const lh_draw_backend_t *
lh_os_system_megadrive_frame_host_get_map_table(const lh_os_system_megadrive_frame_host_t *self);

/** @brief The table of the map backend's slots, to change. */
lh_draw_backend_t *
lh_os_system_megadrive_frame_host_get_map_table_mut(lh_os_system_megadrive_frame_host_t *self);

/** @brief The palette: the colours a pixel names by index. */
const lh_draw_palette_t *
lh_os_system_megadrive_frame_host_get_palette(const lh_os_system_megadrive_frame_host_t *self);

/** @brief The palette, to change. */
lh_draw_palette_t *
lh_os_system_megadrive_frame_host_get_palette_mut(lh_os_system_megadrive_frame_host_t *self);

/** @brief The converter between the machine and the map backend. */
const lh_draw_converter_t *
lh_os_system_megadrive_frame_host_get_converter(const lh_os_system_megadrive_frame_host_t *self);

/** @brief The converter, to change. */
lh_draw_converter_t *
lh_os_system_megadrive_frame_host_get_converter_mut(lh_os_system_megadrive_frame_host_t *self);

/** @brief The table of the converter's slots: what the machine plays into. */
const lh_draw_backend_t *
lh_os_system_megadrive_frame_host_get_converter_table(
    const lh_os_system_megadrive_frame_host_t *self);

/** @brief The table of the converter's slots, to change. */
lh_draw_backend_t *
lh_os_system_megadrive_frame_host_get_converter_table_mut(
    lh_os_system_megadrive_frame_host_t *self);

/** @brief The machine that plays the display lists. */
const lh_draw_machine_t *
lh_os_system_megadrive_frame_host_get_machine(const lh_os_system_megadrive_frame_host_t *self);

/** @brief The machine, to change. */
lh_draw_machine_t *
lh_os_system_megadrive_frame_host_get_machine_mut(lh_os_system_megadrive_frame_host_t *self);

/**
 * @brief Bytes one flush sends: the whole plane's map, two bytes a cell.
 *
 * What ::lh_os_system_megadrive_frame_host_flush hands to the upload, and the
 * size of the run the VDP receives. The map backend's own figure
 * (::lh_os_system_megadrive_draw_map_get_flush_bytes): nothing is kept here.
 *
 * @param self The host.
 * @return Twice the number of cells the plane's map holds.
 */
lh_usize_t
lh_os_system_megadrive_frame_host_get_flush_bytes(const lh_os_system_megadrive_frame_host_t *self);

/**
 * @brief Set @p self up to play frames into @p cells: the whole chain, wired.
 *
 * The map backend comes first (::lh_os_system_megadrive_draw_map_init: every
 * cell is given the tile of the first colour of @p tileset, the backdrop, so
 * the backdrop shows where nothing is drawn), then the table of its slots, the
 * palette, the converter, the table of the converter's slots and the machine.
 * The converter turns every colour into the index of its nearest colour of
 * @p colors (::lh_draw_palette_try_convert).
 *
 * The host owns the chain; what it is given is not owned and has to outlive
 * it. Nothing is drawn and nothing is sent.
 *
 * @param self          The host to set up; it must stay where it is, because
 *                      the chain inside it is wired by address.
 * @param cells         The plane's map in RAM; not owned; at least
 *                      ::LH_OS_SYSTEM_MEGADRIVE_DRAW_MAP_CELLS cells; aligned
 *                      to two bytes.
 * @param cell_count    How many cells @p cells holds.
 * @param plane_address Where the plane's map is in VRAM.
 * @param tileset       The solid tiles the cells name; not owned.
 * @param colors        `0xRRGGBBAA` per index; not owned; not null unless
 *                      @p color_count is `0`.
 * @param color_count   How many entries @p colors has.
 * @param budget        Bytes of DMA one vertical blank takes (7168 in H40,
 *                      NTSC).
 */
lh_void
lh_os_system_megadrive_frame_host_init(lh_os_system_megadrive_frame_host_t *self, lh_byte_t *cells,
                                       lh_usize_t cell_count, lh_u16_t plane_address,
                                       const lh_os_system_megadrive_tileset_t *tileset,
                                       const lh_u32_t *colors, lh_usize_t color_count,
                                       lh_usize_t budget);

/**
 * @brief Play @p size bytes of a display list at @p data as one frame over
 *        @p damage: the machine's play, and nothing else.
 *
 * No port is touched and nothing is sent to VRAM: only the plane's map in RAM
 * changes, so this half means something on any machine. What was drawn before
 * a broken list stays in RAM; sending it is
 * ::lh_os_system_megadrive_frame_host_flush.
 *
 * @param self   The host.
 * @param data   The list; not null unless @p size is `0`. Not owned.
 * @param size   Bytes of the list.
 * @param damage Region to redraw, in list coordinates; for a full frame, the
 *               whole screen.
 * @return ::lh_bool_false when the list is broken — the machine's own answer
 *         (::lh_draw_machine_try_play); ::lh_bool_true otherwise.
 */
lh_bool_t
lh_os_system_megadrive_frame_host_try_play(lh_os_system_megadrive_frame_host_t *self,
                                           const lh_byte_t *data, lh_usize_t size,
                                           const lh_math_rect_t *damage);

/**
 * @brief ::lh_os_system_megadrive_frame_host_try_play, checked
 *        (::lh_runtime_error_code_not_accepted).
 */
lh_void
lh_os_system_megadrive_frame_host_play(lh_os_system_megadrive_frame_host_t *self,
                                       const lh_byte_t *data, lh_usize_t size,
                                       const lh_math_rect_t *damage);

/**
 * @brief Send the plane's map to VRAM by DMA in vertical blank: the whole
 *        plane, one run of two bytes a cell.
 *
 * The map backend's flush (::lh_os_system_megadrive_draw_map_flush). The
 * upload sends the run at once when the blank the beam is in has room for it
 * and waits for the next blank otherwise, so a flush may take a frame. Nothing
 * is drawn here: a frame is ::lh_os_system_megadrive_frame_host_try_play or
 * `play`, then this.
 *
 * @param self The host; the vertical blank interrupt must be on
 *             (::lh_os_system_megadrive_frame_enable), because the upload
 *             tells one blank from the next by the frame counter.
 */
lh_void
lh_os_system_megadrive_frame_host_flush(lh_os_system_megadrive_frame_host_t *self);

/**
 * @brief Play one frame over @p damage and then send the plane's map to VRAM.
 *
 * ::lh_os_system_megadrive_frame_host_try_play followed by
 * ::lh_os_system_megadrive_frame_host_flush, and nothing else: the composite
 * for a caller that wants the frame on the screen. The map is sent whatever
 * the play reported — what was drawn before a broken list stays in RAM, and
 * that is what the screen should show.
 *
 * @param self   The host; the vertical blank interrupt must be on.
 * @param data   The list; not null unless @p size is `0`. Not owned.
 * @param size   Bytes of the list.
 * @param damage Region to redraw, in list coordinates; for a full frame, the
 *               whole screen.
 * @return ::lh_bool_false when the list is broken (the map is sent all the
 *         same); ::lh_bool_true otherwise.
 */
lh_bool_t
lh_os_system_megadrive_frame_host_try_frame(lh_os_system_megadrive_frame_host_t *self,
                                            const lh_byte_t *data, lh_usize_t size,
                                            const lh_math_rect_t *damage);

/**
 * @brief ::lh_os_system_megadrive_frame_host_try_frame, checked
 *        (::lh_runtime_error_code_not_accepted).
 */
lh_void
lh_os_system_megadrive_frame_host_frame(lh_os_system_megadrive_frame_host_t *self,
                                        const lh_byte_t *data, lh_usize_t size,
                                        const lh_math_rect_t *damage);

LH_COMPILER_EXTERN_C_END

#endif /* LH_SRC_OS_SYSTEM_MEGADRIVE_FRAME_HOST_H */
