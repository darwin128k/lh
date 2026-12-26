/**
 * @file fields.h
 * @brief Member fields of ::lh_ui_widget_t.
 */

#ifndef LH_UI_WIDGET_FIELDS_H
#define LH_UI_WIDGET_FIELDS_H

/**
 * @def lh_ui_widget_fields
 * @brief Non-owning handle binding a widget instance to its contract table:
 *
 * - `api`      — pointer to ::lh_ui_widget_api_t;
 * - `instance` — pointer to the caller-owned widget state;
 * - `flex`     — optional proportional grow weight inside ::lh_ui_layout_t (`0` = fixed);
 * - `enabled`  — whether the widget accepts input and focus (::lh_bool_true by default).
 */
#define lh_ui_widget_fields(api_type, ptr_type, flex_type, bool_type)                              \
    const api_type *api;                                                                           \
    ptr_type instance;                                                                             \
    flex_type flex;                                                                                \
    bool_type enabled

#endif /* LH_UI_WIDGET_FIELDS_H */
