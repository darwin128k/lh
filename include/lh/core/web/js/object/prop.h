/**
 * @file prop.h
 * @brief One key-value property of an ::lh_web_js_object_t.
 */

#ifndef LH_WEB_JS_OBJECT_PROP_H
#define LH_WEB_JS_OBJECT_PROP_H

#include <lh/core/web/js/object/prop/fields.h>
#include <lh/core/web/js/value.h>

/**
 * @struct lh_web_js_object_prop
 * @brief Named property slot inside a JavaScript object.
 */
struct lh_web_js_object_prop
{
    /** Members: ::lh_web_js_object_prop_fields. */
    lh_web_js_object_prop_fields(lh_str_t, lh_web_js_value_t);
};

/** @copybrief lh_web_js_object_prop */
typedef struct lh_web_js_object_prop lh_web_js_object_prop_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Borrow the property key (level 1). */
const lh_str_t *
lh_web_js_object_prop_get_key(const lh_web_js_object_prop_t *self);

/** @brief Access the mutable property key (level 1). */
lh_str_t *
lh_web_js_object_prop_get_key_mut(lh_web_js_object_prop_t *self);

/** @brief Borrow the property value (level 1). */
const lh_web_js_value_t *
lh_web_js_object_prop_get_value(const lh_web_js_object_prop_t *self);

/** @brief Access the mutable property value (level 1). */
lh_web_js_value_t *
lh_web_js_object_prop_get_value_mut(lh_web_js_object_prop_t *self);

/** @brief Initialize @p self with @p key and a copy of @p value (level 2). */
lh_void
lh_web_js_object_prop_init(lh_web_js_object_prop_t *self, lh_str_view_t key,
                           const lh_web_js_value_t *value);

/** @brief Release key and value storage owned by @p self (level 2). */
lh_void
lh_web_js_object_prop_deinit(lh_web_js_object_prop_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_WEB_JS_OBJECT_PROP_H */
