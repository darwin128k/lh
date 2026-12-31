/**
 * @file fields.h
 * @brief Members of ::lh_web_js_object_prop_t.
 */

#ifndef LH_WEB_JS_OBJECT_PROP_FIELDS_H
#define LH_WEB_JS_OBJECT_PROP_FIELDS_H

/**
 * @def lh_web_js_object_prop_fields
 * @brief Property key and value pair for ::lh_web_js_object_t.
 */
#define lh_web_js_object_prop_fields(str_type, value_type)                                         \
    str_type key;                                                                                  \
    value_type value

#endif /* LH_WEB_JS_OBJECT_PROP_FIELDS_H */
