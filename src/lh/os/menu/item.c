/**
 * @file item.c
 * @brief Implementation of `lh/os/menu/item.h`.
 */

#include <lh/os/menu/item.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/addr.h>

lh_u32_t
lh_os_menu_item_get_id(const lh_os_menu_item_t *self)
{
    lh_assert_runtime_ref(self);
    return self->id;
}

lh_void
lh_os_menu_item_set_id(lh_os_menu_item_t *self, lh_u32_t id)
{
    lh_assert_runtime_ref(self);
    self->id = id;
}

lh_os_menu_item_kind_t
lh_os_menu_item_get_kind(const lh_os_menu_item_t *self)
{
    lh_assert_runtime_ref(self);
    return self->kind;
}

lh_void
lh_os_menu_item_set_kind(lh_os_menu_item_t *self, lh_os_menu_item_kind_t kind)
{
    lh_assert_runtime_ref(self);
    self->kind = kind;
}

lh_str_view_t
lh_os_menu_item_get_label(const lh_os_menu_item_t *self)
{
    lh_assert_runtime_ref(self);
    return self->label;
}

lh_void
lh_os_menu_item_set_label(lh_os_menu_item_t *self, lh_str_view_t label)
{
    lh_assert_runtime_ref(self);
    self->label = label;
}

lh_bool_t
lh_os_menu_item_is_enabled(const lh_os_menu_item_t *self)
{
    lh_assert_runtime_ref(self);
    return self->enabled;
}

lh_void
lh_os_menu_item_set_enabled(lh_os_menu_item_t *self, lh_bool_t enabled)
{
    lh_assert_runtime_ref(self);
    self->enabled = enabled;
}

lh_bool_t
lh_os_menu_item_is_checked(const lh_os_menu_item_t *self)
{
    lh_assert_runtime_ref(self);
    return self->checked;
}

lh_void
lh_os_menu_item_set_checked(lh_os_menu_item_t *self, lh_bool_t checked)
{
    lh_assert_runtime_ref(self);
    self->checked = checked;
}

lh_void
lh_os_menu_item_init(lh_os_menu_item_t *self, lh_u32_t id, lh_str_view_t label, lh_bool_t enabled)
{
    lh_os_menu_item_set_id(self, id);
    lh_os_menu_item_set_kind(self, lh_os_menu_item_kind_action);
    lh_os_menu_item_set_label(self, label);
    lh_os_menu_item_set_enabled(self, enabled);
    lh_os_menu_item_set_checked(self, lh_bool_false);
}

lh_void
lh_os_menu_item_init_separator(lh_os_menu_item_t *self)
{
    lh_str_view_t empty;

    lh_str_view_init_empty(lh_addr_of(empty));
    lh_os_menu_item_set_id(self, 0U);
    lh_os_menu_item_set_kind(self, lh_os_menu_item_kind_separator);
    lh_os_menu_item_set_label(self, empty);
    lh_os_menu_item_set_enabled(self, lh_bool_false);
    lh_os_menu_item_set_checked(self, lh_bool_false);
}

lh_void
lh_os_menu_item_init_check(lh_os_menu_item_t *self, lh_u32_t id, lh_str_view_t label,
                           lh_bool_t checked, lh_bool_t enabled)
{
    lh_os_menu_item_set_id(self, id);
    lh_os_menu_item_set_kind(self, lh_os_menu_item_kind_check);
    lh_os_menu_item_set_label(self, label);
    lh_os_menu_item_set_enabled(self, enabled);
    lh_os_menu_item_set_checked(self, checked);
}
