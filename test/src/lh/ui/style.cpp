#include <lh/ui/style.h>

#include <gtest/gtest.h>

TEST(lh_ui_style, initializes_shared_text_and_transparent_background_defaults)
{
    lh_ui_style_t style;
    lh_ui_style_init(&style);

    EXPECT_EQ(lh_ui_style_resolve_foreground(&style, LH_UI_STYLE_STATE_NORMAL), 0xFFFFFFFFu);
    EXPECT_EQ(lh_ui_style_resolve_background(&style, LH_UI_STYLE_STATE_NORMAL), 0x00000000u);
    EXPECT_EQ(lh_ui_style_resolve_font(&style), 0);
    EXPECT_EQ(lh_ui_style_resolve_align(&style), LH_UI_TEXT_ALIGN_LEFT);
    EXPECT_EQ(lh_ui_style_resolve_padding_left(&style), 0);
    lh_s8_t shadow_x = 1, shadow_y = 1;
    lh_u32_t shadow_color = 1;
    lh_ui_style_get_shadow(&style, &shadow_x, &shadow_y, &shadow_color);
    EXPECT_EQ(shadow_x, 0);
    EXPECT_EQ(shadow_y, 0);
    EXPECT_EQ(shadow_color, 0u);
    lh_u8_t border_width = 1;
    lh_u32_t border_color = 1;
    lh_ui_style_get_border(&style, &border_width, &border_color);
    EXPECT_EQ(border_width, 0);
    EXPECT_EQ(border_color, 0u);
    EXPECT_EQ(lh_ui_style_get_opacity(&style), 255);
}

TEST(lh_ui_style, keeps_opacity_local_and_updates_style_revision)
{
    lh_ui_style_t theme, child;
    lh_ui_style_init(&theme);
    lh_ui_style_init(&child);
    lh_ui_style_change_opacity(&theme, 128);
    ASSERT_TRUE(lh_ui_style_try_set_parent(&child, &theme));

    EXPECT_EQ(lh_ui_style_get_opacity(&theme), 128);
    EXPECT_EQ(lh_ui_style_get_opacity(&child), 255);
    const lh_u16_t revision = lh_ui_style_resolve_revision(&child);
    lh_ui_style_change_opacity(&child, 128);
    EXPECT_NE(lh_ui_style_resolve_revision(&child), revision);
    const lh_u16_t local_revision = lh_ui_style_resolve_revision(&child);
    lh_ui_style_change_opacity(&child, 128);
    EXPECT_EQ(lh_ui_style_resolve_revision(&child), local_revision);
}

TEST(lh_ui_style, stores_visual_states_and_padding)
{
    lh_ui_style_t style;
    lh_ui_style_init(&style);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_FOCUSED, 0x112233FFu, 0x445566FFu);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_DISABLED, 0x778899FFu, 0xAABBCCFFu);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_HOVERED, 0x010203FFu, 0x040506FFu);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_PRESSED, 0x070809FFu, 0x0A0B0CFFu);
    lh_ui_style_set_text(&style, 5, LH_UI_TEXT_ALIGN_CENTER);
    lh_ui_style_set_padding(&style, 1, 2, 3, 4);

    EXPECT_EQ(lh_ui_style_resolve_foreground(&style, LH_UI_STYLE_STATE_FOCUSED), 0x112233FFu);
    EXPECT_EQ(lh_ui_style_resolve_background(&style, LH_UI_STYLE_STATE_DISABLED), 0xAABBCCFFu);
    EXPECT_EQ(lh_ui_style_resolve_background(&style, LH_UI_STYLE_STATE_HOVERED), 0x040506FFu);
    EXPECT_EQ(lh_ui_style_resolve_foreground(&style, LH_UI_STYLE_STATE_PRESSED), 0x070809FFu);
    EXPECT_EQ(lh_ui_style_resolve_background(&style, LH_UI_STYLE_STATE_PRESSED), 0x0A0B0CFFu);
    EXPECT_EQ(lh_ui_style_resolve_font(&style), 5);
    EXPECT_EQ(lh_ui_style_resolve_align(&style), LH_UI_TEXT_ALIGN_CENTER);
    EXPECT_EQ(lh_ui_style_resolve_padding_top(&style), 1);
    EXPECT_EQ(lh_ui_style_resolve_padding_right(&style), 2);
    EXPECT_EQ(lh_ui_style_resolve_padding_bottom(&style), 3);
    EXPECT_EQ(lh_ui_style_resolve_padding_left(&style), 4);
}

TEST(lh_ui_style, invalid_state_does_not_index_out_of_bounds)
{
    lh_ui_style_t style;
    lh_ui_style_init(&style);
    lh_ui_style_set_colors(&style, static_cast<lh_ui_style_state_t>(255), 0, 0);

    EXPECT_EQ(lh_ui_style_resolve_foreground(&style, static_cast<lh_ui_style_state_t>(255)),
              0xFFFFFFFFu);
}

TEST(lh_ui_style, revision_changes_when_local_override_is_added_or_changed)
{
    lh_ui_style_t style;
    lh_ui_style_init(&style);
    const lh_u16_t initial = lh_ui_style_resolve_revision(&style);

    lh_ui_style_set_text(&style, 0, LH_UI_TEXT_ALIGN_LEFT);
    EXPECT_NE(lh_ui_style_resolve_revision(&style), initial);
    const lh_u16_t overridden = lh_ui_style_resolve_revision(&style);
    lh_ui_style_set_text(&style, 0, LH_UI_TEXT_ALIGN_LEFT);
    EXPECT_EQ(lh_ui_style_resolve_revision(&style), overridden);
    lh_ui_style_set_text(&style, 2, LH_UI_TEXT_ALIGN_CENTER);
    EXPECT_NE(lh_ui_style_resolve_revision(&style), overridden);
}

TEST(lh_ui_style, inherits_unset_properties_and_keeps_local_overrides)
{
    lh_ui_style_t theme, button;
    lh_ui_style_init(&theme);
    lh_ui_style_init(&button);
    lh_ui_style_set_colors(&theme, LH_UI_STYLE_STATE_NORMAL, 0x123456FFu, 0x102030FFu);
    lh_ui_style_set_colors(&theme, LH_UI_STYLE_STATE_FOCUSED, 0xFFFFFFFFu, 0x0080FFFFu);
    lh_ui_style_set_text(&theme, 7, LH_UI_TEXT_ALIGN_CENTER);
    lh_ui_style_set_padding(&theme, 1, 2, 3, 4);
    lh_ui_style_set_shadow(&theme, -3, 2, 0x10203080u);
    lh_ui_style_set_border(&theme, 2, 0x405060FFu);

    ASSERT_TRUE(lh_ui_style_try_set_parent(&button, &theme));
    EXPECT_EQ(lh_ui_style_get_parent(&button), &theme);
    EXPECT_EQ(lh_ui_style_resolve_foreground(&button, LH_UI_STYLE_STATE_NORMAL), 0x123456FFu);
    EXPECT_EQ(lh_ui_style_resolve_background(&button, LH_UI_STYLE_STATE_FOCUSED), 0x0080FFFFu);
    lh_u32_t foreground, background;
    lh_ui_style_get_colors(&button, LH_UI_STYLE_STATE_NORMAL, &foreground, &background);
    EXPECT_EQ(foreground, 0x123456FFu);
    EXPECT_EQ(background, 0x102030FFu);
    EXPECT_EQ(lh_ui_style_resolve_font(&button), 7);
    EXPECT_EQ(lh_ui_style_resolve_align(&button), LH_UI_TEXT_ALIGN_CENTER);
    EXPECT_EQ(lh_ui_style_resolve_padding_left(&button), 4);
    lh_s8_t shadow_x, shadow_y;
    lh_u32_t shadow_color;
    lh_ui_style_get_shadow(&button, &shadow_x, &shadow_y, &shadow_color);
    EXPECT_EQ(shadow_x, -3);
    EXPECT_EQ(shadow_y, 2);
    EXPECT_EQ(shadow_color, 0x10203080u);
    lh_u8_t border_width;
    lh_u32_t border_color;
    lh_ui_style_get_border(&button, &border_width, &border_color);
    EXPECT_EQ(border_width, 2);
    EXPECT_EQ(border_color, 0x405060FFu);
    lh_u8_t top, right, bottom, left;
    lh_ui_style_get_padding(&button, &top, &right, &bottom, &left);
    EXPECT_EQ(top, 1);
    EXPECT_EQ(right, 2);
    EXPECT_EQ(bottom, 3);
    EXPECT_EQ(left, 4);

    lh_ui_style_set_colors(&button, LH_UI_STYLE_STATE_FOCUSED, 0xFFFFFFFFu, 0x00000000u);
    lh_ui_style_set_text(&button, 0, LH_UI_TEXT_ALIGN_LEFT);
    lh_ui_style_set_padding(&button, 0, 0, 0, 0);
    lh_ui_style_set_shadow(&button, 1, 0, 0xFFFFFFFFu);
    lh_ui_style_set_border(&button, 1, 0xA0B0C0FFu);
    lh_ui_style_get_shadow(&button, &shadow_x, &shadow_y, &shadow_color);
    EXPECT_EQ(shadow_x, 1);
    EXPECT_EQ(shadow_y, 0);
    EXPECT_EQ(shadow_color, 0xFFFFFFFFu);
    lh_ui_style_get_border(&button, &border_width, &border_color);
    EXPECT_EQ(border_width, 1);
    EXPECT_EQ(border_color, 0xA0B0C0FFu);
    EXPECT_EQ(lh_ui_style_resolve_foreground(&button, LH_UI_STYLE_STATE_NORMAL), 0x123456FFu);
    EXPECT_EQ(lh_ui_style_resolve_background(&button, LH_UI_STYLE_STATE_FOCUSED), 0x00000000u);
    EXPECT_EQ(lh_ui_style_resolve_font(&button), 0);
    EXPECT_EQ(lh_ui_style_resolve_align(&button), LH_UI_TEXT_ALIGN_LEFT);
    EXPECT_EQ(lh_ui_style_resolve_padding_left(&button), 0);

    lh_ui_style_set_colors(&theme, LH_UI_STYLE_STATE_NORMAL, 0xAABBCCFFu, 0x010203FFu);
    lh_ui_style_set_colors(&theme, LH_UI_STYLE_STATE_FOCUSED, 0x010101FFu, 0x020202FFu);
    EXPECT_EQ(lh_ui_style_resolve_foreground(&button, LH_UI_STYLE_STATE_NORMAL), 0xAABBCCFFu);
    EXPECT_EQ(lh_ui_style_resolve_background(&button, LH_UI_STYLE_STATE_FOCUSED), 0x00000000u);
}

TEST(lh_ui_style, reset_clears_local_overrides_and_preserves_parent)
{
    lh_ui_style_t theme, button;
    lh_ui_style_init(&theme);
    lh_ui_style_init(&button);
    lh_ui_style_set_colors(&theme, LH_UI_STYLE_STATE_NORMAL, 0x123456FFu, 0x102030FFu);
    lh_ui_style_set_text(&theme, 7, LH_UI_TEXT_ALIGN_CENTER);
    ASSERT_TRUE(lh_ui_style_try_set_parent(&button, &theme));
    lh_ui_style_set_colors(&button, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFu, 0x000000FFu);
    lh_ui_style_set_text(&button, 2, LH_UI_TEXT_ALIGN_RIGHT);
    lh_ui_style_change_opacity(&button, 128);
    const lh_u16_t overridden_revision = lh_ui_style_resolve_revision(&button);

    lh_ui_style_reset(&button);

    EXPECT_EQ(lh_ui_style_get_parent(&button), &theme);
    EXPECT_EQ(lh_ui_style_resolve_foreground(&button, LH_UI_STYLE_STATE_NORMAL), 0x123456FFu);
    EXPECT_EQ(lh_ui_style_resolve_background(&button, LH_UI_STYLE_STATE_NORMAL), 0x102030FFu);
    EXPECT_EQ(lh_ui_style_resolve_font(&button), 7);
    EXPECT_EQ(lh_ui_style_resolve_align(&button), LH_UI_TEXT_ALIGN_CENTER);
    EXPECT_EQ(lh_ui_style_get_opacity(&button), 255);
    EXPECT_NE(lh_ui_style_resolve_revision(&button), overridden_revision);
    const lh_u16_t reset_revision = lh_ui_style_resolve_revision(&button);
    lh_ui_style_reset(&button);
    EXPECT_EQ(lh_ui_style_resolve_revision(&button), reset_revision);

    lh_ui_style_set_colors(&theme, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFu, 0x000000FFu);
    lh_ui_style_reset(&theme);
    EXPECT_EQ(lh_ui_style_resolve_foreground(&theme, LH_UI_STYLE_STATE_NORMAL), 0xFFFFFFFFu);
    EXPECT_EQ(lh_ui_style_resolve_background(&theme, LH_UI_STYLE_STATE_NORMAL), 0x00000000u);
    EXPECT_EQ(lh_ui_style_resolve_foreground(&button, LH_UI_STYLE_STATE_NORMAL), 0xFFFFFFFFu);
    EXPECT_EQ(lh_ui_style_resolve_background(&button, LH_UI_STYLE_STATE_NORMAL), 0x00000000u);
}

TEST(lh_ui_style, rejects_cycles_and_includes_ancestor_changes_in_effective_revision)
{
    lh_ui_style_t theme, button, accent;
    lh_ui_style_init(&theme);
    lh_ui_style_init(&button);
    lh_ui_style_init(&accent);

    ASSERT_TRUE(lh_ui_style_try_set_parent(&button, &theme));
    ASSERT_TRUE(lh_ui_style_try_set_parent(&accent, &button));
    EXPECT_FALSE(lh_ui_style_try_set_parent(&theme, &accent));
    EXPECT_FALSE(lh_ui_style_try_set_parent(&theme, &theme));

    const lh_u16_t before = lh_ui_style_resolve_revision(&accent);
    lh_ui_style_set_padding(&theme, 2, 3, 4, 5);
    EXPECT_NE(lh_ui_style_resolve_revision(&accent), before);

    ASSERT_TRUE(lh_ui_style_try_set_parent(&button, nullptr));
    EXPECT_EQ(lh_ui_style_get_parent(&button), nullptr);
    EXPECT_EQ(lh_ui_style_get_parent(&accent), &button);
}

/* A state with no colours anywhere in the chain looks as the normal state does; one
   given colours, here or in a parent, keeps its own. */
TEST(lh_ui_style, a_state_without_colours_takes_the_normal_ones)
{
    lh_ui_style_t parent;
    lh_ui_style_t style;
    lh_u32_t foreground = 0u;
    lh_u32_t background = 0u;

    lh_ui_style_init(&parent);
    lh_ui_style_init(&style);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_NORMAL, 0x111111FFu, 0x222222FFu);
    lh_ui_style_get_colors(&style, LH_UI_STYLE_STATE_PRESSED, &foreground, &background);
    EXPECT_EQ(foreground, 0x111111FFu);
    EXPECT_EQ(background, 0x222222FFu);

    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_PRESSED, 0x333333FFu, 0x444444FFu);
    lh_ui_style_get_colors(&style, LH_UI_STYLE_STATE_PRESSED, &foreground, &background);
    EXPECT_EQ(background, 0x444444FFu);

    lh_ui_style_set_colors(&parent, LH_UI_STYLE_STATE_HOVERED, 0x555555FFu, 0x666666FFu);
    ASSERT_TRUE(lh_ui_style_try_set_parent(&style, &parent));
    lh_ui_style_get_colors(&style, LH_UI_STYLE_STATE_HOVERED, &foreground, &background);
    EXPECT_EQ(background, 0x666666FFu);
}
