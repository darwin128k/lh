/**
 * @file format.h
 * @brief ::lh_draw_image_format_t — detected encoded image container format.
 */

#ifndef LH_DRAW_IMAGE_FORMAT_H
#define LH_DRAW_IMAGE_FORMAT_H

/** @brief Encoded image formats recognized by ::lh_draw_image_detect_format. */
typedef enum lh_draw_image_format
{
    lh_draw_image_format_unknown = 0, /**< Unrecognized byte stream. */
    lh_draw_image_format_bmp,         /**< Windows BMP (`BM`). */
    lh_draw_image_format_png,         /**< Portable Network Graphics (`89 PNG`). */
    lh_draw_image_format_jpeg         /**< Baseline JPEG (`FF D8`). */
} lh_draw_image_format_t;

#endif /* LH_DRAW_IMAGE_FORMAT_H */
