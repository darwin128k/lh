/**
 * @file fields.h
 * @brief Macro for declaring the members of ::lh_os_font_backend_t.
 */

#ifndef LH_OS_FONT_BACKEND_FIELDS_H
#define LH_OS_FONT_BACKEND_FIELDS_H

/**
 * @def lh_os_font_backend_fields(find_fn)
 * @brief The slots of the font discovery contract: one pointer per call.
 *
 * @param find_fn ::lh_os_font_backend_find_fn.
 */
#define lh_os_font_backend_fields(find_fn) find_fn *find

#endif /* LH_OS_FONT_BACKEND_FIELDS_H */
