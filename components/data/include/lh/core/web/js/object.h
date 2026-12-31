/**
 * @file object.h
 * @brief Runtime JavaScript object and array container (::lh_web_js_object_t).
 */

#ifndef LH_WEB_JS_OBJECT_H
#define LH_WEB_JS_OBJECT_H

#include <lh/core/web/js/object/fields.h>
#include <lh/core/web/js/object/prop.h>

/**
 * @struct lh_web_js_object
 * @brief Runtime JS object or array holding named properties and indexed elements.
 */
struct lh_web_js_object
{
    /** Members: ::lh_web_js_object_fields. */
    lh_web_js_object_fields(lh_bool_t, lh_array_t);
};

/** @copybrief lh_web_js_object */
typedef struct lh_web_js_object lh_web_js_object_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief True when @p self is an array object (level 1). */
lh_bool_t
lh_web_js_object_is_array(const lh_web_js_object_t *self);

/** @brief Set whether @p self is an array object (level 1). */
lh_void
lh_web_js_object_set_is_array(lh_web_js_object_t *self, lh_bool_t is_array);

/** @brief True when @p self is marked reachable by GC (level 1). */
lh_bool_t
lh_web_js_object_is_marked(const lh_web_js_object_t *self);

/** @brief Set the GC reachability mark on @p self (level 1). */
lh_void
lh_web_js_object_set_marked(lh_web_js_object_t *self, lh_bool_t marked);

/** @brief Borrow the named property array (level 1). */
const lh_array_t *
lh_web_js_object_get_props(const lh_web_js_object_t *self);

/** @brief Access the mutable named property array (level 1). */
lh_array_t *
lh_web_js_object_get_props_mut(lh_web_js_object_t *self);

/** @brief Borrow the indexed element array (level 1). */
const lh_array_t *
lh_web_js_object_get_elements(const lh_web_js_object_t *self);

/** @brief Access the mutable indexed element array (level 1). */
lh_array_t *
lh_web_js_object_get_elements_mut(lh_web_js_object_t *self);

/** @brief Initialize an empty object or array (level 2). */
lh_void
lh_web_js_object_init(lh_web_js_object_t *self, lh_bool_t is_array);

/** @brief Free all properties and elements owned by @p self (level 2). */
lh_void
lh_web_js_object_deinit(lh_web_js_object_t *self);

/** @brief Allocate and initialize a new object or array via the runtime allocator (level 2). */
lh_web_js_object_t *
lh_web_js_object_create(lh_bool_t is_array);

/** @brief Deinitialize and free an object created by ::lh_web_js_object_create (level 2). */
lh_void
lh_web_js_object_destroy(lh_web_js_object_t *self);

/** @brief Number of indexed elements in @p self (level 2). */
lh_usize_t
lh_web_js_object_get_length(const lh_web_js_object_t *self);

/** @brief Look up property @p key; writes into initialized @p out (or `undefined` if absent) (level 3). */
lh_bool_t
lh_web_js_object_try_get_prop(const lh_web_js_object_t *self, lh_str_view_t key,
                              lh_web_js_value_t *out);

/** @brief Set property @p key to a copy of @p value (level 3). */
lh_void
lh_web_js_object_set_prop(lh_web_js_object_t *self, lh_str_view_t key,
                          const lh_web_js_value_t *value);

/** @brief Read element at @p index into @p out (`undefined` if out of bounds) (level 3). */
lh_void
lh_web_js_object_get_element(const lh_web_js_object_t *self, lh_usize_t index,
                             lh_web_js_value_t *out);

/** @brief Write a copy of @p value at @p index, growing with `undefined` if needed (level 3). */
lh_void
lh_web_js_object_set_element(lh_web_js_object_t *self, lh_usize_t index,
                             const lh_web_js_value_t *value);

LH_COMPILER_EXTERN_C_END

#endif /* LH_WEB_JS_OBJECT_H */
