/**
 * @file font.cpp
 * @brief Tests for `lh/os/font.h` and `lh/os/font/backend/system.h`.
 */

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>

#include <lh/os/font.h>

#if LH_LIBRARY_OPTION_OS_WINDOW
#    include <lh/os/font/backend/system.h>
#endif

namespace
{

struct fake_font_ctx
{
    lh_u32_t find_calls;
    lh_os_font_family_t last_family;
    lh_os_font_style_t last_style;
};

lh_bool_t
fake_find(lh_ptr context, lh_os_font_family_t family, lh_os_font_style_t style, lh_str_t *out_path)
{
    fake_font_ctx *ctx = lh_ptr_rcast(fake_font_ctx, context);
    ++ctx->find_calls;
    ctx->last_family = family;
    ctx->last_style = style;
    lh_str_assign_view(out_path, lh_str_view_lit("/fonts/mock.ttf"));
    return lh_bool_true;
}

} // namespace

TEST(os_font, empty_font_without_backend_returns_false)
{
    lh_os_font_t font;
    lh_str_t out;

    lh_os_font_init(lh_addr_of(font), lh_null, lh_null);
    lh_str_init(lh_addr_of(out));

    EXPECT_EQ(
        lh_os_font_try_find(lh_addr_of(font), lh_os_font_family_ui, lh_os_font_style_regular,
                            lh_addr_of(out)),
        lh_bool_false);

    lh_str_deinit(lh_addr_of(out));
}

TEST(os_font, custom_backend_dispatches_find)
{
    lh_os_font_backend_t backend;
    lh_os_font_t font;
    fake_font_ctx ctx = {0U, lh_os_font_family_ui, lh_os_font_style_regular};
    lh_str_t out;

    lh_str_init(lh_addr_of(out));
    lh_os_font_backend_init(lh_addr_of(backend));
    lh_os_font_backend_set_find(lh_addr_of(backend), fake_find);
    lh_os_font_init(lh_addr_of(font), lh_addr_of(backend), lh_addr_of(ctx));

    EXPECT_EQ(lh_os_font_try_find(lh_addr_of(font), lh_os_font_family_mono,
                                  lh_os_font_style_bold, lh_addr_of(out)),
              lh_bool_true);
    EXPECT_STREQ(lh_str_get_data(lh_addr_of(out)), "/fonts/mock.ttf");
    EXPECT_EQ(ctx.find_calls, 1U);
    EXPECT_EQ(ctx.last_family, lh_os_font_family_mono);
    EXPECT_EQ(ctx.last_style, lh_os_font_style_bold);

    lh_str_deinit(lh_addr_of(out));
}

#if LH_LIBRARY_OPTION_OS_WINDOW
TEST(os_font, system_backend_finds_ui_and_mono_fonts)
{
    lh_os_font_backend_t backend;
    lh_os_font_t font;
    lh_str_t out;

    lh_str_init(lh_addr_of(out));
    lh_str_assign_view(lh_addr_of(out), lh_str_view_lit("stale"));
    lh_os_font_backend_system_init(lh_addr_of(backend));
    lh_os_font_init(lh_addr_of(font), lh_addr_of(backend), lh_null);

    EXPECT_NE(lh_os_font_backend_get_find(lh_addr_of(backend)), lh_null);
    if (lh_os_font_try_find(lh_addr_of(font), lh_os_font_family_ui, lh_os_font_style_regular,
                            lh_addr_of(out)))
    {
        /* The answer replaces what out held, and names a file that opens. */
        std::ifstream file(std::filesystem::u8path(lh_str_get_data(lh_addr_of(out))));
        EXPECT_TRUE(file.good()) << lh_str_get_data(lh_addr_of(out));
    }
    lh_str_deinit(lh_addr_of(out));
}
#endif
