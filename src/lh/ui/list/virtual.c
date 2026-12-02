/** @file virtual.c @brief Level-one storage access for virtual list state. */

#include <lh/ui/list/virtual.h>

const lh_u16_t *
lh_ui_list_virtual_get_indices(const lh_ui_list_virtual_t *self)
{
    return self->indices;
}

lh_u16_t *
lh_ui_list_virtual_get_indices_mut(lh_ui_list_virtual_t *self)
{
    return self->indices;
}

void
lh_ui_list_virtual_set_indices(lh_ui_list_virtual_t *self, lh_u16_t *indices)
{
    self->indices = indices;
}

lh_ui_object_t *const *
lh_ui_list_virtual_get_rows(const lh_ui_list_virtual_t *self)
{
    return self->rows;
}

void
lh_ui_list_virtual_set_rows(lh_ui_list_virtual_t *self, lh_ui_object_t *const *rows)
{
    self->rows = rows;
}

const lh_ui_object_t *
lh_ui_list_virtual_get_focused_row(const lh_ui_list_virtual_t *self)
{
    return self->focused_row;
}

lh_ui_object_t *
lh_ui_list_virtual_get_focused_row_mut(lh_ui_list_virtual_t *self)
{
    return self->focused_row;
}

void
lh_ui_list_virtual_set_focused_row(lh_ui_list_virtual_t *self, lh_ui_object_t *focused_row)
{
    self->focused_row = focused_row;
}

lh_ui_list_bind_cb
lh_ui_list_virtual_get_bind(const lh_ui_list_virtual_t *self)
{
    return self->bind;
}

void
lh_ui_list_virtual_set_bind(lh_ui_list_virtual_t *self, lh_ui_list_bind_cb bind)
{
    self->bind = bind;
}

const void *
lh_ui_list_virtual_get_context(const lh_ui_list_virtual_t *self)
{
    return self->context;
}

void *
lh_ui_list_virtual_get_context_mut(lh_ui_list_virtual_t *self)
{
    return self->context;
}

void
lh_ui_list_virtual_set_context(lh_ui_list_virtual_t *self, void *context)
{
    self->context = context;
}

lh_u16_t
lh_ui_list_virtual_get_item_count(const lh_ui_list_virtual_t *self)
{
    return self->item_count;
}

void
lh_ui_list_virtual_set_item_count(lh_ui_list_virtual_t *self, lh_u16_t item_count)
{
    self->item_count = item_count;
}

lh_u16_t
lh_ui_list_virtual_get_row_height(const lh_ui_list_virtual_t *self)
{
    return self->row_height;
}

void
lh_ui_list_virtual_set_row_height(lh_ui_list_virtual_t *self, lh_u16_t row_height)
{
    self->row_height = row_height;
}

lh_u16_t
lh_ui_list_virtual_get_selected_index(const lh_ui_list_virtual_t *self)
{
    return self->selected_index;
}

void
lh_ui_list_virtual_set_selected_index(lh_ui_list_virtual_t *self, lh_u16_t selected_index)
{
    self->selected_index = selected_index;
}

lh_u8_t
lh_ui_list_virtual_get_row_capacity(const lh_ui_list_virtual_t *self)
{
    return self->row_capacity;
}

void
lh_ui_list_virtual_set_row_capacity(lh_ui_list_virtual_t *self, lh_u8_t row_capacity)
{
    self->row_capacity = row_capacity;
}

lh_u16_t
lh_ui_list_virtual_get_pointer_item_index(const lh_ui_list_virtual_t *self, lh_u8_t slot)
{
    return self->pointer_item_indices[slot];
}

void
lh_ui_list_virtual_set_pointer_item_index(lh_ui_list_virtual_t *self, lh_u8_t slot,
                                          lh_u16_t item_index)
{
    self->pointer_item_indices[slot] = item_index;
}
