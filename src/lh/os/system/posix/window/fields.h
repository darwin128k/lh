/**
 * @file fields.h
 * @brief Member fields of ::lh_os_system_posix_window_t.
 */

#ifndef LH_SRC_OS_SYSTEM_POSIX_WINDOW_FIELDS_H
#define LH_SRC_OS_SYSTEM_POSIX_WINDOW_FIELDS_H

/**
 * @def lh_os_system_posix_window_fields
 * @brief One window of ours and what the backend keeps for it that X does not:
 *        the tick, and whether input is let through.
 */
#define lh_os_system_posix_window_fields                                                           \
    struct lh_os_system_posix_window *next;                                                        \
    struct lh_os_window *user;                                                                     \
    struct lh_os_system_posix_window *owner;                                                       \
    lh_os_system_posix_xid_t window;                                                               \
    int width;                                                                                     \
    int height;                                                                                    \
    int corner;                                                                                    \
    lh_bool_t enabled;                                                                             \
    lh_bool_t maximized;                                                                           \
    lh_u32_t tick_ms;                                                                              \
    lh_u64_t tick_due_us;                                                                          \
    lh_byte_t *blit_buffer;                                                                        \
    lh_usize_t blit_capacity

#endif /* LH_SRC_OS_SYSTEM_POSIX_WINDOW_FIELDS_H */
