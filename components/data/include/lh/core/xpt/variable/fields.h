/**
 * @file fields.h
 * @brief Member fields of ::lh_xpt_variable_t.
 */

#ifndef LH_XPT_VARIABLE_FIELDS_H
#define LH_XPT_VARIABLE_FIELDS_H

/**
 * @def lh_xpt_variable_fields(name_type, size_type, offset_type, kind_type)
 * @brief Where one variable sits in an observation and what its bytes mean.
 *
 * `name` is the variable's name as it is written in the file, `length` how
 * many bytes one of its cells takes, `offset` where its cell starts inside an
 * observation, and `kind` whether those bytes are a number or text.
 *
 * @param name_type   Type of `name` (::lh_str_view_t).
 * @param size_type   Type of `length` (::lh_usize_t).
 * @param offset_type Type of `offset` (::lh_usize_t).
 * @param kind_type   Type of `kind` (::lh_xpt_variable_kind_t).
 */
#define lh_xpt_variable_fields(name_type, size_type, offset_type, kind_type)                       \
    name_type name;                                                                                \
    size_type length;                                                                              \
    offset_type offset;                                                                            \
    kind_type kind

#endif /* LH_XPT_VARIABLE_FIELDS_H */
