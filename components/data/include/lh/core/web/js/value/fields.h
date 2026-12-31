/**
 * @file fields.h
 * @brief Members of ::lh_web_js_value_t.
 */

#ifndef LH_WEB_JS_VALUE_FIELDS_H
#define LH_WEB_JS_VALUE_FIELDS_H

/**
 * @def lh_web_js_value_fields
 * @brief Tagged runtime value representation for ::lh_web_js_value_t.
 */
#define lh_web_js_value_fields(kind_type, bool_type, real_type, str_type, ptr_type, size_type)     \
    kind_type kind;                                                                                \
    bool_type boolean;                                                                             \
    real_type number;                                                                              \
    str_type string;                                                                               \
    ptr_type object;                                                                               \
    size_type func

#endif /* LH_WEB_JS_VALUE_FIELDS_H */
