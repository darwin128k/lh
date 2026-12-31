/**
 * @file command.h
 * @brief One drawing command and its bytes: ::lh_draw_command_t.
 *
 * A display list is a flat run of bytes: chunks (lh/core/draw/chunk/header.h)
 * of commands, with no loops and no jumps. A stored command is its kind
 * (lh/core/draw/command/kind.h) in one byte, then the bytes of that kind;
 * every coordinate is a signed 16-bit little-endian integer
 * (lh/core/draw/scalar.h), every colour four little-endian bytes:
 *
 * | kind        | bytes after the kind              | total |
 * |-------------|-----------------------------------|-------|
 * | `fill_rect` | rect (x, y, width, height), color | 13    |
 * | `translate` | offset (dx, dy)                   | 5     |
 * | `clip`      | rect (x, y, width, height)        | 9     |
 * | `unclip`    | —                                 | 1     |
 *
 * ::lh_draw_command_t is the command in memory: the canvas
 * (lh/core/draw/canvas.h) fills one and stores it with
 * ::lh_draw_command_pack; the reader (lh/core/draw/reader.h) reads one back
 * with ::lh_draw_command_try_unpack. It owns nothing.
 */

#ifndef LH_DRAW_COMMAND_H
#define LH_DRAW_COMMAND_H

#include <lh/core/draw/command/fields.h>
#include <lh/core/draw/command/kind.h>
#include <lh/core/draw/rect.h>

/**
 * @def LH_DRAW_COMMAND_MAX_PACKED_SIZE
 * @brief Bytes of the longest stored command (`blit_mask`): a buffer of this
 *        size holds any command.
 */
#define LH_DRAW_COMMAND_MAX_PACKED_SIZE (1U + LH_DRAW_RECT_PACKED_SIZE + 4U + 2U)

/**
 * @struct lh_draw_command
 * @brief One drawing command in memory.
 */
struct lh_draw_command
{
    /** Members: ::lh_draw_command_fields. */
    lh_draw_command_fields(lh_draw_command_kind_t, lh_math_rect_t, lh_math_point_t, lh_u32_t);
};

/** @copybrief lh_draw_command */
typedef struct lh_draw_command lh_draw_command_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief What the command does. */
lh_draw_command_kind_t
lh_draw_command_get_kind(const lh_draw_command_t *self);

/** @brief Store what the command does. */
lh_void
lh_draw_command_set_kind(lh_draw_command_t *self, lh_draw_command_kind_t kind);

/** @brief The rectangle of a `fill_rect` or a `clip`. */
const lh_math_rect_t *
lh_draw_command_get_rect(const lh_draw_command_t *self);

/** @brief The rectangle of a `fill_rect` or a `clip`, to change in place. */
lh_math_rect_t *
lh_draw_command_get_rect_mut(lh_draw_command_t *self);

/** @brief The move of a `translate`. */
const lh_math_point_t *
lh_draw_command_get_offset(const lh_draw_command_t *self);

/** @brief The move of a `translate`, to change in place. */
lh_math_point_t *
lh_draw_command_get_offset_mut(lh_draw_command_t *self);

/** @brief The colour of a `fill_rect`, `0xRRGGBBAA`. */
lh_u32_t
lh_draw_command_get_color(const lh_draw_command_t *self);

/** @brief Store the colour of a `fill_rect`, `0xRRGGBBAA`. */
lh_void
lh_draw_command_set_color(lh_draw_command_t *self, lh_u32_t color);

/** @brief The caller-table image index of a `blit`. */
lh_u16_t
lh_draw_command_get_image_index(const lh_draw_command_t *self);

/** @brief Store the caller-table image index of a `blit`. */
lh_void
lh_draw_command_set_image_index(lh_draw_command_t *self, lh_u16_t image_index);

/** @brief Corner radius in pixels of a `fill_round`. */
lh_u16_t
lh_draw_command_get_radius(const lh_draw_command_t *self);

/** @brief Store the corner radius in pixels of a `fill_round`. */
lh_void
lh_draw_command_set_radius(lh_draw_command_t *self, lh_u16_t radius);

/**
 * @brief Bytes a command of @p kind takes when stored, the kind byte included.
 *
 * @return The size from the table in this file; `0` for
 *         ::lh_draw_command_kind_none and for any value at or past
 *         ::LH_DRAW_COMMAND_KIND_COUNT, which are not commands.
 */
lh_usize_t
lh_draw_command_get_packed_size_by_kind(lh_draw_command_kind_t kind);

/** @brief Bytes @p self takes when stored (::lh_draw_command_get_packed_size_by_kind). */
lh_usize_t
lh_draw_command_get_packed_size(const lh_draw_command_t *self);

/** @brief Make @p self a fill of @p rect with @p color (`0xRRGGBBAA`). */
lh_void
lh_draw_command_init_fill_rect(lh_draw_command_t *self, const lh_math_rect_t *rect, lh_u32_t color);

/** @brief Make @p self a `blit` of @p rect from caller image @p image_index. */
lh_void
lh_draw_command_init_blit(lh_draw_command_t *self, const lh_math_rect_t *rect,
                          lh_u16_t image_index);

/** @brief Make @p self a `blit_mask` of @p rect tinted by @p color from caller mask @p mask_index.
 */
lh_void
lh_draw_command_init_blit_mask(lh_draw_command_t *self, const lh_math_rect_t *rect, lh_u32_t color,
                               lh_u16_t mask_index);

/** @brief Make @p self a `fill_round` of @p rect with corner @p radius and @p color (`0xRRGGBBAA`).
 */
lh_void
lh_draw_command_init_fill_round(lh_draw_command_t *self, const lh_math_rect_t *rect,
                                lh_u16_t radius, lh_u32_t color);

/** @brief Make @p self a `border` of @p rect with @p thickness and @p color (`0xRRGGBBAA`). */
lh_void
lh_draw_command_init_border(lh_draw_command_t *self, const lh_math_rect_t *rect, lh_u16_t thickness,
                            lh_u32_t color);

/** @brief Make @p self a move of the origin by `(@p dx, @p dy)`. */
lh_void
lh_draw_command_init_translate(lh_draw_command_t *self, lh_math_scalar_t dx, lh_math_scalar_t dy);

/** @brief Make @p self a clip to @p rect. */
lh_void
lh_draw_command_init_clip(lh_draw_command_t *self, const lh_math_rect_t *rect);

/** @brief Make @p self the end of the latest clip. */
lh_void
lh_draw_command_init_unclip(lh_draw_command_t *self);

/**
 * @brief True when @p self changes where drawing goes instead of drawing: a
 *        `translate`, a `clip` or an `unclip` (lh/core/draw/state.h).
 */
lh_bool_t
lh_draw_command_is_state(const lh_draw_command_t *self);

/**
 * @brief True when @p self can be stored: its kind is a command and every
 *        coordinate it uses fits the format (::lh_draw_scalar_is_packable).
 */
lh_bool_t
lh_draw_command_is_packable(const lh_draw_command_t *self);

/**
 * @brief Write @p self into @p out: the kind byte, then the bytes of the kind.
 *
 * The fast form: nothing is checked. @p self must pass
 * ::lh_draw_command_is_packable; a kind that is not a command writes nothing.
 *
 * @param self Command to store.
 * @param out  Destination for ::lh_draw_command_get_packed_size bytes.
 */
lh_void
lh_draw_command_pack(const lh_draw_command_t *self, lh_byte_ptr out);

/**
 * @brief Decode one command, returning its encoded byte count, or zero on failure.
 * On failure the command is left unchanged. This is the decode primitive used
 * by both the drawing reader and the instruction-set callback.
 */
lh_usize_t
lh_draw_command_try_unpack_size(lh_draw_command_t *self, const lh_byte_ptr in, lh_usize_t size);

/**
 * @brief Read one stored command from the start of @p in into @p self.
 *
 * @param self Command to fill. On failure it is left as it was.
 * @param in   Stored bytes; not null unless @p size is `0`.
 * @param size Bytes available at @p in. Only the command's own bytes are read.
 * @return ::lh_bool_false when @p size is `0`, the kind byte is not a command,
 *         or the command needs more than @p size bytes;
 *         ::lh_bool_true otherwise. The command took
 *         ::lh_draw_command_get_packed_size bytes.
 */
lh_bool_t
lh_draw_command_try_unpack(lh_draw_command_t *self, const lh_byte_ptr in, lh_usize_t size);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_COMMAND_H */
