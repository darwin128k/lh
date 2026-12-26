/**
 * @file fields.h
 * @brief Member fields of ::lh_os_system_posix_xcrossing_event_t.
 */

#ifndef LH_SRC_OS_SYSTEM_POSIX_X11_XCROSSING_EVENT_FIELDS_H
#define LH_SRC_OS_SYSTEM_POSIX_X11_XCROSSING_EVENT_FIELDS_H

/**
 * @def lh_os_system_posix_xcrossing_event_fields
 * @brief `XCrossingEvent`, in Xlib's order.
 */
#define lh_os_system_posix_xcrossing_event_fields                                                  \
    lh_os_system_posix_xany_event_fields;                                                          \
    lh_os_system_posix_xid_t root;                                                                 \
    lh_os_system_posix_xid_t subwindow;                                                            \
    unsigned long time;                                                                            \
    int x;                                                                                         \
    int y;                                                                                         \
    int x_root;                                                                                    \
    int y_root;                                                                                    \
    int mode;                                                                                      \
    int detail;                                                                                    \
    int same_screen;                                                                               \
    int focus;                                                                                     \
    unsigned int state

#endif /* LH_SRC_OS_SYSTEM_POSIX_X11_XCROSSING_EVENT_FIELDS_H */
