/**
 * @file fields.h
 * @brief Member fields of ::lh_os_system_posix_xext_t.
 */

#ifndef LH_SRC_OS_SYSTEM_POSIX_X11_XEXT_FIELDS_H
#define LH_SRC_OS_SYSTEM_POSIX_X11_XEXT_FIELDS_H

/**
 * @def lh_os_system_posix_xext_fields
 * @brief The libXext calls this backend makes: SHAPE, to cut a window's corners.
 */
#define lh_os_system_posix_xext_fields                                                             \
    int (*XShapeQueryExtension)(lh_os_system_posix_display_t * display, int *event_base,           \
                                int *error_base);                                                  \
    lh_void (*XShapeCombineRectangles)(lh_os_system_posix_display_t * display,                     \
                                       lh_os_system_posix_xid_t window, int kind, int x, int y,    \
                                       lh_os_system_posix_xrectangle_t *rectangles, int count,     \
                                       int operation, int ordering);                               \
    lh_void (*XShapeCombineMask)(lh_os_system_posix_display_t * display,                           \
                                 lh_os_system_posix_xid_t window, int kind, int x, int y,          \
                                 lh_os_system_posix_xid_t mask, int operation)

#endif /* LH_SRC_OS_SYSTEM_POSIX_X11_XEXT_FIELDS_H */
