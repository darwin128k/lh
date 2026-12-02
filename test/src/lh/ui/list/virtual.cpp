extern "C"
{
#include <lh/ui/button.h>
#include <lh/ui/list/virtual.h>
}

#include <gtest/gtest.h>

namespace
{
void
bind_row(lh_ui_object_t *, lh_u16_t, void *)
{
}
} // namespace

TEST(lh_ui_list_virtual, accessors_round_trip_borrowed_storage_and_state)
{
    lh_ui_list_virtual_t state;
    lh_ui_button_t button;
    lh_ui_rect_t bounds;
    lh_ui_object_t *rows[1];
    lh_u16_t indices[1] = {4};
    lh_u16_t pointer_index;
    int context;
    lh_ui_rect_set(&bounds, 0, 0, 8, 8);
    lh_ui_button_init(&button, &bounds, nullptr, 0, nullptr);
    rows[0] = lh_ui_button_get_object(&button);

    lh_ui_list_virtual_set_indices(&state, indices);
    lh_ui_list_virtual_set_rows(&state, rows);
    lh_ui_list_virtual_set_focused_row(&state, rows[0]);
    lh_ui_list_virtual_set_bind(&state, bind_row);
    lh_ui_list_virtual_set_context(&state, &context);
    lh_ui_list_virtual_set_item_count(&state, 9);
    lh_ui_list_virtual_set_row_height(&state, 8);
    lh_ui_list_virtual_set_selected_index(&state, 4);
    lh_ui_list_virtual_set_row_capacity(&state, 1);
    lh_ui_list_virtual_set_pointer_item_index(&state, 0, 4);

    EXPECT_EQ(lh_ui_list_virtual_get_indices(&state), indices);
    EXPECT_EQ(lh_ui_list_virtual_get_indices_mut(&state), indices);
    EXPECT_EQ(lh_ui_list_virtual_get_rows(&state), rows);
    EXPECT_EQ(lh_ui_list_virtual_get_focused_row(&state), rows[0]);
    EXPECT_EQ(lh_ui_list_virtual_get_focused_row_mut(&state), rows[0]);
    EXPECT_EQ(lh_ui_list_virtual_get_bind(&state), bind_row);
    EXPECT_EQ(lh_ui_list_virtual_get_context(&state), &context);
    EXPECT_EQ(lh_ui_list_virtual_get_context_mut(&state), &context);
    EXPECT_EQ(lh_ui_list_virtual_get_item_count(&state), 9);
    EXPECT_EQ(lh_ui_list_virtual_get_row_height(&state), 8);
    EXPECT_EQ(lh_ui_list_virtual_get_selected_index(&state), 4);
    EXPECT_EQ(lh_ui_list_virtual_get_row_capacity(&state), 1);
    pointer_index = lh_ui_list_virtual_get_pointer_item_index(&state, 0);
    EXPECT_EQ(pointer_index, 4);
}
