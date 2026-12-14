/**
 * @file fields.h
 * @brief Members of ::lh_ui_scene_t.
 */

#ifndef LH_UI_SCENE_FIELDS_H
#define LH_UI_SCENE_FIELDS_H

/**
 * @def lh_ui_scene_fields
 * @brief The non-owning button array and the active button index.
 *
 * @param buttons_type ::lh_ui_button_t **.
 * @param size_type    ::lh_usize_t.
 * @param index_type   ::lh_sindex_t.
 */
#define lh_ui_scene_fields(buttons_type, size_type, index_type)                                    \
    buttons_type buttons;                                                                          \
    size_type count;                                                                               \
    index_type active

#endif /* LH_UI_SCENE_FIELDS_H */
