/**
 * @file value.h
 * @brief Runtime JavaScript value (::lh_web_js_value_t) and ECMAScript conversions.
 *
 * A value holds a tagged ::lh_web_js_value_kind_t with inline storage for
 * booleans, numbers (::lh_real_t), an owned ::lh_str_t for strings, and an
 * opaque object pointer for the future runtime/GC layer. Call
 * ::lh_web_js_value_init before use and ::lh_web_js_value_deinit to release
 * string storage.
 */

#ifndef LH_WEB_JS_VALUE_H
#define LH_WEB_JS_VALUE_H

#include <lh/core/real.h>
#include <lh/core/str.h>
#include <lh/core/web/js/value/fields.h>
#include <lh/core/web/js/value/kind.h>

/**
 * @struct lh_web_js_value
 * @brief Tagged runtime JavaScript value. Fields via ::lh_web_js_value_fields.
 */
struct lh_web_js_value
{
    /** Members: ::lh_web_js_value_fields. */
    lh_web_js_value_fields(lh_web_js_value_kind_t, lh_bool_t, lh_real_t, lh_str_t, lh_ptr,
                           lh_usize_t);
};

/** @copybrief lh_web_js_value */
typedef struct lh_web_js_value lh_web_js_value_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Read the value's runtime kind (level 1). */
lh_web_js_value_kind_t
lh_web_js_value_get_kind(const lh_web_js_value_t *self);

/** @brief Store the value's runtime kind (level 1). */
lh_void
lh_web_js_value_set_kind(lh_web_js_value_t *self, lh_web_js_value_kind_t kind);

/** @brief Read the boolean payload (level 1). */
lh_bool_t
lh_web_js_value_get_bool(const lh_web_js_value_t *self);

/** @brief Store the boolean payload (level 1). */
lh_void
lh_web_js_value_set_bool(lh_web_js_value_t *self, lh_bool_t value);

/** @brief Read the numeric payload (level 1). */
lh_real_t
lh_web_js_value_get_number(const lh_web_js_value_t *self);

/** @brief Store the numeric payload (level 1). */
lh_void
lh_web_js_value_set_number(lh_web_js_value_t *self, lh_real_t value);

/** @brief Borrow the owned string buffer (level 1). */
const lh_str_t *
lh_web_js_value_get_string(const lh_web_js_value_t *self);

/** @brief Access the mutable owned string buffer (level 1). */
lh_str_t *
lh_web_js_value_get_string_mut(lh_web_js_value_t *self);

/** @brief Read the object handle payload (level 1). */
lh_ptr
lh_web_js_value_get_object(const lh_web_js_value_t *self);

/** @brief Store the object handle payload (level 1). */
lh_void
lh_web_js_value_set_object(lh_web_js_value_t *self, lh_ptr object);

/** @brief Read the compiled function index payload (level 1). */
lh_usize_t
lh_web_js_value_get_function(const lh_web_js_value_t *self);

/** @brief Store the compiled function index payload (level 1). */
lh_void
lh_web_js_value_set_function(lh_web_js_value_t *self, lh_usize_t fn_index);

/** @brief Initialize @p self as `undefined` (level 2). */
lh_void
lh_web_js_value_init(lh_web_js_value_t *self);

/** @brief Release string storage owned by @p self and reset to `undefined` (level 2). */
lh_void
lh_web_js_value_deinit(lh_web_js_value_t *self);

/** @brief Set @p self to `undefined` (level 2). */
lh_void
lh_web_js_value_set_undefined(lh_web_js_value_t *self);

/** @brief Set @p self to `null` (level 2). */
lh_void
lh_web_js_value_set_null(lh_web_js_value_t *self);

/** @brief Set @p self to boolean @p value (level 2). */
lh_void
lh_web_js_value_make_bool(lh_web_js_value_t *self, lh_bool_t value);

/** @brief Set @p self to number @p value (level 2). */
lh_void
lh_web_js_value_make_number(lh_web_js_value_t *self, lh_real_t value);

/** @brief Set @p self to a copy of string @p value (level 2). */
lh_void
lh_web_js_value_make_string(lh_web_js_value_t *self, lh_str_view_t value);

/** @brief Set @p self to object handle @p object (level 2). */
lh_void
lh_web_js_value_make_object(lh_web_js_value_t *self, lh_ptr object);

/** @brief Set @p self to compiled function index @p fn_index (level 2). */
lh_void
lh_web_js_value_make_function(lh_web_js_value_t *self, lh_usize_t fn_index);

/** @brief Copy @p other into @p self (level 2). */
lh_void
lh_web_js_value_assign(lh_web_js_value_t *self, const lh_web_js_value_t *other);

/** @brief True if @p self has kind @p kind (level 2). */
lh_bool_t
lh_web_js_value_has_kind(const lh_web_js_value_t *self, lh_web_js_value_kind_t kind);

/** @brief Return a quiet NaN ::lh_real_t (level 2). */
lh_real_t
lh_web_js_value_nan(lh_void);

/** @brief ECMAScript `ToBoolean` conversion (level 3). */
lh_bool_t
lh_web_js_value_to_bool(const lh_web_js_value_t *self);

/** @brief ECMAScript `ToNumber` conversion (level 3). */
lh_real_t
lh_web_js_value_to_number(const lh_web_js_value_t *self);

/**
 * @brief ECMAScript `ToString` conversion into initialized @p out (level 3).
 * @return ::lh_bool_true on success, ::lh_bool_false on invalid input or formatting failure.
 */
lh_bool_t
lh_web_js_value_try_to_string(const lh_web_js_value_t *self, lh_str_t *out);

/** @brief ECMAScript strict equality (`===`) (level 3). */
lh_bool_t
lh_web_js_value_strict_equals(const lh_web_js_value_t *a, const lh_web_js_value_t *b);

/** @brief ECMAScript abstract equality (`==`) (level 3). */
lh_bool_t
lh_web_js_value_equals(const lh_web_js_value_t *a, const lh_web_js_value_t *b);

LH_COMPILER_EXTERN_C_END

#endif /* LH_WEB_JS_VALUE_H */
