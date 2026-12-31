/**
 * @file fields.h
 * @brief Members of ::lh_web_js_object_t.
 */

#ifndef LH_WEB_JS_OBJECT_FIELDS_H
#define LH_WEB_JS_OBJECT_FIELDS_H

/**
 * @def lh_web_js_object_fields
 * @brief Array flag, property table, and indexed elements for ::lh_web_js_object_t.
 */
#define lh_web_js_object_fields(bool_type, array_type)                                             \
    bool_type is_array;                                                                            \
    bool_type marked;                                                                              \
    array_type props;                                                                              \
    array_type elements

#endif /* LH_WEB_JS_OBJECT_FIELDS_H */
