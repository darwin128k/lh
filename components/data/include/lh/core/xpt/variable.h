/**
 * @file variable.h
 * @brief One variable of an XPORT dataset: its name, its place in an
 *        observation and what its bytes mean (::lh_xpt_variable_t).
 *
 * A dataset holds a fixed list of variables, and every observation repeats
 * their cells in the same order. A variable says where its cell starts inside
 * an observation (`offset`), how many bytes it takes (`length`), what it is
 * called (`name`) and whether those bytes are a number or text (`kind`).
 *
 * The reader fills the list once, from the NAMESTR records and from the data
 * itself; a caller reads it through ::lh_xpt_get_variable. The `name` view
 * points into the file the dataset was read from, so the file's bytes must
 * outlive every variable that names it. Nothing else is borrowed: a variable
 * is a plain value that can be copied.
 */

#ifndef LH_XPT_VARIABLE_H
#define LH_XPT_VARIABLE_H

#include <lh/core/str/view.h>
#include <lh/core/xpt/variable/fields.h>
#include <lh/core/xpt/variable/kind.h>

/**
 * @struct lh_xpt_variable
 * @brief Name, length, offset and kind of one variable. Fields via
 *        ::lh_xpt_variable_fields.
 */
struct lh_xpt_variable
{
    /** Members: ::lh_xpt_variable_fields. */
    lh_xpt_variable_fields(lh_str_view_t, lh_usize_t, lh_usize_t, lh_xpt_variable_kind_t);
};
/** @copybrief lh_xpt_variable */
typedef struct lh_xpt_variable lh_xpt_variable_t;

/* ── accessors ───────────────────────────────────────────────────────────── */

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The name of @p self, without the spaces the file pads it with.
 * @param self Variable to read.
 * @return The name; empty for a variable that has none.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_str_view_t
lh_xpt_variable_get_name(const lh_xpt_variable_t *self);

/** Make @p name the name of @p self; the view is borrowed, not copied. */
lh_void
lh_xpt_variable_set_name(lh_xpt_variable_t *self, lh_str_view_t name);

/**
 * @brief How many bytes one cell of @p self takes.
 * @param self Variable to read.
 * @return The length in bytes, `0` for a variable that takes none.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_usize_t
lh_xpt_variable_get_length(const lh_xpt_variable_t *self);

/** Make @p length the cell length of @p self, in bytes. */
lh_void
lh_xpt_variable_set_length(lh_xpt_variable_t *self, lh_usize_t length);

/**
 * @brief Where the cell of @p self starts inside an observation.
 * @param self Variable to read.
 * @return The offset in bytes from the start of the observation.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_usize_t
lh_xpt_variable_get_offset(const lh_xpt_variable_t *self);

/** Make @p offset the place of @p self inside an observation, in bytes. */
lh_void
lh_xpt_variable_set_offset(lh_xpt_variable_t *self, lh_usize_t offset);

/**
 * @brief Whether the cells of @p self hold numbers or text.
 * @param self Variable to read.
 * @return ::lh_xpt_variable_kind_numeric or ::lh_xpt_variable_kind_character.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_xpt_variable_kind_t
lh_xpt_variable_get_kind(const lh_xpt_variable_t *self);

/** Make @p kind what the cells of @p self hold. */
lh_void
lh_xpt_variable_set_kind(lh_xpt_variable_t *self, lh_xpt_variable_kind_t kind);

/**
 * @brief True when the cells of @p self hold text.
 * @param self Variable to read.
 * @return ::lh_bool_true for ::lh_xpt_variable_kind_character.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_bool_t
lh_xpt_variable_is_character(const lh_xpt_variable_t *self);

/**
 * @brief True when @p self is called @p name, byte for byte.
 *
 * The lengths are compared first, and nothing is compared byte for byte when
 * either name is empty or has no data: an empty name matches nothing, so a
 * nameless variable never answers to one.
 *
 * @param self Variable to read.
 * @param name Name to compare with; case matters.
 * @return ::lh_bool_true when the names are equal.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_bool_t
lh_xpt_variable_has_name(const lh_xpt_variable_t *self, lh_str_view_t name);

/* ── init ────────────────────────────────────────────────────────────────── */

/** Set the @p name, @p length, @p offset and @p kind of @p self in one go. */
lh_void
lh_xpt_variable_set(lh_xpt_variable_t *self, lh_str_view_t name, lh_usize_t length,
                    lh_usize_t offset, lh_xpt_variable_kind_t kind);

/**
 * @brief Set @p self to no variable: no name, no length, no offset, numeric.
 * @param self Variable to clear.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_xpt_variable_init(lh_xpt_variable_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_XPT_VARIABLE_H */
