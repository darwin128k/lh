/**
 * @file fields.h
 * @brief Members of ::lh_ui_wrap_t.
 */

#ifndef LH_UI_WRAP_FIELDS_H
#define LH_UI_WRAP_FIELDS_H

/**
 * @def lh_ui_wrap_fields
 * @brief Outer padding and horizontal/vertical gaps between wrapped items.
 *
 * @param scalar_type ::lh_math_scalar_t.
 */
#define lh_ui_wrap_fields(scalar_type)                                                             \
    scalar_type padding;                                                                           \
    scalar_type gap_x;                                                                             \
    scalar_type gap_y

#endif /* LH_UI_WRAP_FIELDS_H */
