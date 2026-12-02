/**
 * @file virtual.h
 * @brief Optional caller-owned state for a data-backed ::lh_ui_list_t.
 */

#ifndef LH_UI_LIST_VIRTUAL_H
#define LH_UI_LIST_VIRTUAL_H

#include <lh/ui/list/virtual/fields.h>
#include <lh/ui/list/bind/cb.h>
#include <lh/ui/scene.h>

/** @brief Recycled row pool and source binding state for a virtual list. */
typedef struct lh_ui_list_virtual
{
    lh_ui_list_virtual_fields(lh_ui_object_t *, lh_u16_t, lh_ui_list_bind_cb, void *,
                              LH_UI_SCENE_POINTER_CAPACITY);
} lh_ui_list_virtual_t;

LH_COMPILER_EXTERN_C_BEGIN

const lh_u16_t *
lh_ui_list_virtual_get_indices(const lh_ui_list_virtual_t *self);

lh_u16_t *
lh_ui_list_virtual_get_indices_mut(lh_ui_list_virtual_t *self);

void
lh_ui_list_virtual_set_indices(lh_ui_list_virtual_t *self, lh_u16_t *indices);

lh_ui_object_t *const *
lh_ui_list_virtual_get_rows(const lh_ui_list_virtual_t *self);

void
lh_ui_list_virtual_set_rows(lh_ui_list_virtual_t *self, lh_ui_object_t *const *rows);

const lh_ui_object_t *
lh_ui_list_virtual_get_focused_row(const lh_ui_list_virtual_t *self);

lh_ui_object_t *
lh_ui_list_virtual_get_focused_row_mut(lh_ui_list_virtual_t *self);

void
lh_ui_list_virtual_set_focused_row(lh_ui_list_virtual_t *self, lh_ui_object_t *focused_row);

lh_ui_list_bind_cb
lh_ui_list_virtual_get_bind(const lh_ui_list_virtual_t *self);

void
lh_ui_list_virtual_set_bind(lh_ui_list_virtual_t *self, lh_ui_list_bind_cb bind);

const void *
lh_ui_list_virtual_get_context(const lh_ui_list_virtual_t *self);

void *
lh_ui_list_virtual_get_context_mut(lh_ui_list_virtual_t *self);

void
lh_ui_list_virtual_set_context(lh_ui_list_virtual_t *self, void *context);

lh_u16_t
lh_ui_list_virtual_get_item_count(const lh_ui_list_virtual_t *self);

void
lh_ui_list_virtual_set_item_count(lh_ui_list_virtual_t *self, lh_u16_t item_count);

lh_u16_t
lh_ui_list_virtual_get_row_height(const lh_ui_list_virtual_t *self);

void
lh_ui_list_virtual_set_row_height(lh_ui_list_virtual_t *self, lh_u16_t row_height);

lh_u16_t
lh_ui_list_virtual_get_selected_index(const lh_ui_list_virtual_t *self);

void
lh_ui_list_virtual_set_selected_index(lh_ui_list_virtual_t *self, lh_u16_t selected_index);

lh_u8_t
lh_ui_list_virtual_get_row_capacity(const lh_ui_list_virtual_t *self);

void
lh_ui_list_virtual_set_row_capacity(lh_ui_list_virtual_t *self, lh_u8_t row_capacity);

lh_u16_t
lh_ui_list_virtual_get_pointer_item_index(const lh_ui_list_virtual_t *self, lh_u8_t slot);

void
lh_ui_list_virtual_set_pointer_item_index(lh_ui_list_virtual_t *self, lh_u8_t slot,
                                          lh_u16_t item_index);

LH_COMPILER_EXTERN_C_END

#endif
