extern "C"
{
#include <lh/ui/keyboard/key.h>
}

#include <gtest/gtest.h>

TEST(lh_ui_keyboard_key, accessors_preserve_borrowed_label_and_value)
{
    lh_ui_keyboard_key_t key = {"A", 1, 'a'};
    const char replacement_label[] = "Enter";

    EXPECT_STREQ(lh_ui_keyboard_key_get_label(&key), "A");
    EXPECT_EQ(lh_ui_keyboard_key_get_label_length(&key), 1);
    EXPECT_EQ(lh_ui_keyboard_key_get_value(&key), 'a');

    lh_ui_keyboard_key_set_label(&key, replacement_label);
    lh_ui_keyboard_key_set_label_length(&key, sizeof(replacement_label) - 1);
    lh_ui_keyboard_key_set_value(&key, 13);

    EXPECT_STREQ(lh_ui_keyboard_key_get_label(&key), "Enter");
    EXPECT_EQ(lh_ui_keyboard_key_get_label_length(&key), 5);
    EXPECT_EQ(lh_ui_keyboard_key_get_value(&key), 13);
}
