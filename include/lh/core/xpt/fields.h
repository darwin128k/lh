/**
 * @file fields.h
 * @brief Member fields of ::lh_xpt_t.
 */

#ifndef LH_XPT_FIELDS_H
#define LH_XPT_FIELDS_H

/**
 * @def lh_xpt_fields(view_type, variable_type, allocator_type, size_type, offset_type)
 * @brief What a dataset was read from, where its variables and observations
 *        are, and the allocator that owns the variable list.
 *
 * `view` is the whole file, `variables` the block of `variable_count`
 * descriptors read out of the NAMESTR records (allocated through `allocator`,
 * which is a copy of the allocator the caller named), `namestr_offset` where
 * those records start, `data_offset` where the observations start, `row_size`
 * how many bytes one observation takes and `observation_count` how many of
 * them the file holds.
 *
 * @param view_type     Type of `view` (::lh_memory_view_t).
 * @param variable_type Type of the `variables` elements (::lh_xpt_variable_t).
 * @param allocator_type Type of `allocator` (::lh_memory_allocator_t).
 * @param size_type     Type of the counts and of `row_size` (::lh_usize_t).
 * @param offset_type   Type of the two offsets (::lh_uoffset_t).
 */
#define lh_xpt_fields(view_type, variable_type, allocator_type, size_type, offset_type)            \
    view_type view;                                                                                \
    variable_type *variables;                                                                      \
    allocator_type allocator;                                                                      \
    size_type variable_count;                                                                      \
    size_type row_size;                                                                            \
    size_type observation_count;                                                                   \
    offset_type namestr_offset;                                                                    \
    offset_type data_offset

#endif /* LH_XPT_FIELDS_H */
