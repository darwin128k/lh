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
 * - `ops`      — pointer to ::lh_ui_widget_ops_t;
 * - `instance` — pointer to the caller-owned widget state.
 */
#define lh_ui_widget_fields(ops_type, ptr_type)                                                    \
    const ops_type *ops;                                                                           \
    ptr_type instance

#endif /* LH_UI_WIDGET_FIELDS_H */
