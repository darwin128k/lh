/**
 * @file gdi32.h
 * @brief Backend-private: the part of gdi32.dll the window uses -- the region a
 *        window is cut to, and the bitmaps its pixels and its icon go through --
 *        declared by us instead of `<windows.h>`.
 *
 * Same rules as user32.h. Everything here exists since Windows 95 / NT 3.1, except where
 * it says otherwise. The calls of user32.dll that take a bitmap
 * (::UpdateLayeredWindow, ::CreateIconIndirect) are here too, beside the types they need.
 */

#ifndef LH_SRC_OS_SYSTEM_WIN_GDI32_H
#define LH_SRC_OS_SYSTEM_WIN_GDI32_H

#include <lh/os/system/win/user32.h>

/** A region of a rounded rectangle, the corner ellipses being `width` by `height`.
   Passed to ::SetWindowRgn to round a window's corners. Present since Windows 95. */
LH_OS_SYSTEM_WIN_IMPORT lh_os_system_win_handle_t LH_OS_SYSTEM_WIN_CALL
CreateRoundRectRgn(lh_int_t left, lh_int_t top, lh_int_t right, lh_int_t bottom, lh_int_t width,
                   lh_int_t height);

/**
 * @struct lh_os_system_win_bitmap_info_header
 * @brief `BITMAPINFOHEADER`: the pixels of a bitmap that has no palette.
 */
struct lh_os_system_win_bitmap_info_header
{
    lh_os_system_win_dword_t size;          /**< `sizeof` the struct */
    lh_long_t width;                        /**< in pixels */
    lh_long_t height;                       /**< in pixels; negative for top-down rows */
    lh_os_system_win_word_t planes;         /**< always 1 */
    lh_os_system_win_word_t bit_count;      /**< bits per pixel */
    lh_os_system_win_dword_t compression;   /**< ::LH_OS_SYSTEM_WIN_BI_RGB */
    lh_os_system_win_dword_t size_image;    /**< 0 for `BI_RGB` */
    lh_long_t x_pels_per_meter;             /**< not used */
    lh_long_t y_pels_per_meter;             /**< not used */
    lh_os_system_win_dword_t clr_used;      /**< not used */
    lh_os_system_win_dword_t clr_important; /**< not used */
};
/** @copybrief lh_os_system_win_bitmap_info_header */
typedef struct lh_os_system_win_bitmap_info_header lh_os_system_win_bitmap_info_header_t;

/** @{ */
/** Bitmap constants: colours as they are, no compression, plain copy. */
#define LH_OS_SYSTEM_WIN_DIB_RGB_COLORS 0U
#define LH_OS_SYSTEM_WIN_BI_RGB 0U
#define LH_OS_SYSTEM_WIN_SRCCOPY 0x00CC0020UL
/** @} */

/** Copy pixels from memory to a device context. */
LH_OS_SYSTEM_WIN_IMPORT lh_int_t LH_OS_SYSTEM_WIN_CALL
StretchDIBits(lh_os_system_win_handle_t hdc, lh_int_t xDest, lh_int_t yDest, lh_int_t DestWidth,
              lh_int_t DestHeight, lh_int_t xSrc, lh_int_t ySrc, lh_int_t SrcWidth,
              lh_int_t SrcHeight, const lh_void *lpBits,
              const lh_os_system_win_bitmap_info_header_t *lpbmi, lh_os_system_win_uint_t iUsage,
              lh_os_system_win_dword_t rop);

/** A bitmap whose pixels are memory of ours, at `*ppvBits`. */
LH_OS_SYSTEM_WIN_IMPORT lh_os_system_win_handle_t LH_OS_SYSTEM_WIN_CALL
CreateDIBSection(lh_os_system_win_handle_t hdc, const lh_os_system_win_bitmap_info_header_t *lpbmi,
                 lh_os_system_win_uint_t usage, lh_ptr *ppvBits, lh_os_system_win_handle_t hSection,
                 lh_os_system_win_dword_t offset);

/** A bitmap of @p nBitCount bits per pixel from rows of 16-bit words. */
LH_OS_SYSTEM_WIN_IMPORT lh_os_system_win_handle_t LH_OS_SYSTEM_WIN_CALL
CreateBitmap(lh_int_t nWidth, lh_int_t nHeight, lh_os_system_win_uint_t nPlanes,
             lh_os_system_win_uint_t nBitCount, const lh_void *lpBits);

/** @{ */
/** A device context in memory, what is selected into it, and the end of each. */
LH_OS_SYSTEM_WIN_IMPORT lh_os_system_win_handle_t LH_OS_SYSTEM_WIN_CALL
CreateCompatibleDC(lh_os_system_win_handle_t hdc);

LH_OS_SYSTEM_WIN_IMPORT lh_os_system_win_handle_t LH_OS_SYSTEM_WIN_CALL
SelectObject(lh_os_system_win_handle_t hdc, lh_os_system_win_handle_t h);

LH_OS_SYSTEM_WIN_IMPORT lh_os_system_win_bool_t LH_OS_SYSTEM_WIN_CALL
DeleteObject(lh_os_system_win_handle_t ho);

LH_OS_SYSTEM_WIN_IMPORT lh_os_system_win_bool_t LH_OS_SYSTEM_WIN_CALL
DeleteDC(lh_os_system_win_handle_t hdc);

/** `GetDeviceCaps` index for horizontal DPI (96 at 100% scale). Present since Windows 95. */
#define LH_OS_SYSTEM_WIN_LOGPIXELSX 88

/** Read device-specific capabilities (e.g. ::LH_OS_SYSTEM_WIN_LOGPIXELSX). Present since Windows 95. */
LH_OS_SYSTEM_WIN_IMPORT lh_int_t LH_OS_SYSTEM_WIN_CALL
GetDeviceCaps(lh_os_system_win_handle_t hdc, lh_int_t index);

/** @} */

/**
 * @struct lh_os_system_win_size
 * @brief `SIZE`.
 */
struct lh_os_system_win_size
{
    lh_long_t cx; /**< width */
    lh_long_t cy; /**< height */
};
/** @copybrief lh_os_system_win_size */
typedef struct lh_os_system_win_size lh_os_system_win_size_t;

/**
 * @struct lh_os_system_win_blendfunction
 * @brief `BLENDFUNCTION`. Present since Windows 98 / 2000.
 */
struct lh_os_system_win_blendfunction
{
    lh_byte_t op;     /**< 0, `AC_SRC_OVER` */
    lh_byte_t flags;  /**< 0 */
    lh_byte_t alpha;  /**< one alpha for the whole window; 255 leaves the pixels' own */
    lh_byte_t format; /**< ::LH_OS_SYSTEM_WIN_AC_SRC_ALPHA */
};
/** @copybrief lh_os_system_win_blendfunction */
typedef struct lh_os_system_win_blendfunction lh_os_system_win_blendfunction_t;

/** `AC_SRC_ALPHA`: the pixels have an alpha, and are premultiplied by it. Present since
   Windows 98 / 2000. */
#define LH_OS_SYSTEM_WIN_AC_SRC_ALPHA 0x01U
/** `ULW_ALPHA`: mix with ::lh_os_system_win_blendfunction_t. Present since Windows 2000. */
#define LH_OS_SYSTEM_WIN_ULW_ALPHA 0x00000002UL

/** Give a `WS_EX_LAYERED` window its pixels, alpha and all. Of user32.dll; present since
   Windows 2000. */
LH_OS_SYSTEM_WIN_IMPORT lh_os_system_win_bool_t LH_OS_SYSTEM_WIN_CALL
UpdateLayeredWindow(lh_os_system_win_hwnd_t hWnd, lh_os_system_win_handle_t hdcDst,
                    lh_os_system_win_point_t *pptDst, lh_os_system_win_size_t *psize,
                    lh_os_system_win_handle_t hdcSrc, lh_os_system_win_point_t *pptSrc,
                    lh_os_system_win_dword_t crKey, lh_os_system_win_blendfunction_t *pblend,
                    lh_os_system_win_dword_t dwFlags);

/**
 * @struct lh_os_system_win_iconinfo
 * @brief `ICONINFO`.
 */
struct lh_os_system_win_iconinfo
{
    lh_os_system_win_bool_t is_icon; /**< true for an icon, false for a cursor */
    lh_os_system_win_dword_t x;      /**< a cursor's hot spot; not used */
    lh_os_system_win_dword_t y;      /**< a cursor's hot spot; not used */
    lh_os_system_win_handle_t mask;  /**< 1-bit bitmap; not looked at when colours have alpha */
    lh_os_system_win_handle_t color; /**< the pixels, straight alpha since Windows XP */
};
/** @copybrief lh_os_system_win_iconinfo */
typedef struct lh_os_system_win_iconinfo lh_os_system_win_iconinfo_t;

/** An icon out of two bitmaps, which stay the caller's. Of user32.dll. */
LH_OS_SYSTEM_WIN_IMPORT lh_os_system_win_handle_t LH_OS_SYSTEM_WIN_CALL
CreateIconIndirect(const lh_os_system_win_iconinfo_t *piconinfo);

/** The end of ::CreateIconIndirect. Of user32.dll. */
LH_OS_SYSTEM_WIN_IMPORT lh_os_system_win_bool_t LH_OS_SYSTEM_WIN_CALL
DestroyIcon(lh_os_system_win_handle_t hIcon);

#endif /* LH_SRC_OS_SYSTEM_WIN_GDI32_H */
