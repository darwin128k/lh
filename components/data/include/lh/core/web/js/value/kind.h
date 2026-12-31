/**
 * @file kind.h
 * @brief ::lh_web_js_value_kind_t — the runtime tag of an ::lh_web_js_value_t.
 */

#ifndef LH_WEB_JS_VALUE_KIND_H
#define LH_WEB_JS_VALUE_KIND_H

/** @brief Runtime value kinds of the JavaScript engine. */
typedef enum lh_web_js_value_kind
{
    lh_web_js_value_kind_undefined = 0, /**< `undefined`. */
    lh_web_js_value_kind_null,          /**< `null`. */
    lh_web_js_value_kind_bool,          /**< `true` or `false`. */
    lh_web_js_value_kind_number,        /**< IEEE 754 ::lh_real_t number. */
    lh_web_js_value_kind_string,        /**< Owned UTF-8 ::lh_str_t string. */
    lh_web_js_value_kind_object,        /**< Borrowed/managed object handle (`lh_ptr`). */
    lh_web_js_value_kind_function,      /**< Compiled function index (`lh_usize_t`). */
    lh_web_js_value_kind_native         /**< Native host function index (`lh_usize_t`). */
} lh_web_js_value_kind_t;

#endif /* LH_WEB_JS_VALUE_KIND_H */
