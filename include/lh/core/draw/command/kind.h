/**
 * @file kind.h
 * @brief What one drawing command does: ::lh_draw_command_kind_t.
 *
 * The kind is the first byte of every stored command (lh/core/draw/command.h);
 * the bytes after it depend on the kind. A new primitive is added in one
 * place on every layer: a kind here, its bytes in the command, a function on
 * the canvas (lh/core/draw/canvas.h), and later a branch of the machine and a
 * slot of the backend.
 */

#ifndef LH_DRAW_COMMAND_KIND_H
#define LH_DRAW_COMMAND_KIND_H

/**
 * @enum lh_draw_command_kind
 * @brief The kind of one ::lh_draw_command_t, as stored in its first byte.
 */
typedef enum lh_draw_command_kind
{
    lh_draw_command_kind_none = 0,   /**< Not a command: a zero byte is never valid. */
    lh_draw_command_kind_fill_rect,  /**< Fill a rectangle with one colour. */
    lh_draw_command_kind_translate,  /**< Move the origin of what follows. */
    lh_draw_command_kind_clip,       /**< Draw only inside a rectangle, until the unclip. */
    lh_draw_command_kind_unclip,     /**< End the latest clip. */
    lh_draw_command_kind_blit,       /**< Draw an indexed image rectangle. */
    lh_draw_command_kind_blit_mask,  /**< Composite an indexed 8-bit mask with a colour. */
    lh_draw_command_kind_fill_round, /**< Fill a rounded rectangle with one colour. */
    lh_draw_command_kind_border      /**< Draw an inner rectangular border. */
} lh_draw_command_kind_t;            /**< The kind of one drawing command. */

/**
 * @def LH_DRAW_COMMAND_KIND_COUNT
 * @brief Number of kinds, ::lh_draw_command_kind_none included: a stored kind
 *        byte at or past it is not a command.
 */
#define LH_DRAW_COMMAND_KIND_COUNT 9U

#endif /* LH_DRAW_COMMAND_KIND_H */
