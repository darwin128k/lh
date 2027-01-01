/**
 * @file fields.h
 * @brief Member fields of ::lh_os_terminal_pending_t.
 */

#ifndef LH_OS_TERMINAL_PENDING_FIELDS_H
#define LH_OS_TERMINAL_PENDING_FIELDS_H

/**
 * @def lh_os_terminal_pending_fields(char_type, size_type, capacity)
 * @brief The kept bytes and how many there are.
 *
 * @param char_type ::lh_char_t.
 * @param size_type ::lh_usize_t.
 * @param capacity  ::LH_OS_TERMINAL_PENDING_MAX.
 */
#define lh_os_terminal_pending_fields(char_type, size_type, capacity)                              \
    char_type bytes[capacity];                                                                     \
    size_type size

#endif /* LH_OS_TERMINAL_PENDING_FIELDS_H */
