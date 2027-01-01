/**
 * @file menu.cpp
 * @brief Tests for `lh/os/menu.h` and `lh/os/menu/backend/system.h`.
 */

#include <lh/test/cpp.h>

#include <lh/os/menu.h>

#if LH_LIBRARY_OPTION_OS_WINDOW
#    include <lh/os/menu/backend/system.h>
#endif

namespace
{

struct fake_menu_ctx
{
    lh_u32_t calls;
    lh_usize_t last_count;
    int last_x;
    int last_y;
    lh_u32_t next_id;
};

lh_u32_t
fake_popup(lh_ptr context, struct lh_os_window *owner, const lh_os_menu_item_t *items,
           lh_usize_t count, int x, int y)
{
    (void)owner;
    (void)items;
    fake_menu_ctx *ctx = lh_ptr_rcast(fake_menu_ctx, context);
    ++ctx->calls;
    ctx->last_count = count;
    ctx->last_x = x;
    ctx->last_y = y;
    return ctx->next_id;
}

} // namespace

TEST(os_menu, empty_menu_without_backend_returns_zero)
{
    lh_os_menu_t menu;
    lh_os_menu_item_t item;

    lh_os_menu_init(lh_addr_of(menu), lh_null, lh_null);
    lh_os_menu_item_init(lh_addr_of(item), 1U, lh_str_view_lit("Copy"), lh_bool_true);

    EXPECT_EQ(lh_os_menu_popup(lh_addr_of(menu), lh_null, lh_addr_of(item), 1U, 10, 20), 0U);
}

TEST(os_menu, custom_backend_dispatches_items_and_coordinates)
{
    lh_os_menu_backend_t backend;
    lh_os_menu_t menu;
    lh_os_menu_item_t items[3];
    fake_menu_ctx ctx = {0U, 0U, 0, 0, 42U};

    lh_os_menu_item_init_check(lh_addr_of(items[0]), 42U, lh_str_view_lit("Show Code"),
                               lh_bool_true, lh_bool_true);
    lh_os_menu_item_init_separator(lh_addr_of(items[1]));
    lh_os_menu_item_init(lh_addr_of(items[2]), 43U, lh_str_view_lit("Copy"), lh_bool_false);

    EXPECT_EQ(lh_os_menu_item_get_id(lh_addr_of(items[0])), 42U);
    EXPECT_EQ(lh_os_menu_item_get_kind(lh_addr_of(items[0])), lh_os_menu_item_kind_check);
    EXPECT_EQ(lh_os_menu_item_is_checked(lh_addr_of(items[0])), lh_bool_true);
    EXPECT_EQ(lh_os_menu_item_get_kind(lh_addr_of(items[1])), lh_os_menu_item_kind_separator);
    EXPECT_EQ(lh_os_menu_item_is_enabled(lh_addr_of(items[2])), lh_bool_false);

    lh_os_menu_backend_init(lh_addr_of(backend));
    lh_os_menu_backend_set_popup(lh_addr_of(backend), fake_popup);
    lh_os_menu_init(lh_addr_of(menu), lh_addr_of(backend), lh_addr_of(ctx));

    EXPECT_EQ(lh_os_menu_popup(lh_addr_of(menu), lh_null, items, 3U, 120, 240), 42U);
    EXPECT_EQ(ctx.calls, 1U);
    EXPECT_EQ(ctx.last_count, 3U);
    EXPECT_EQ(ctx.last_x, 120);
    EXPECT_EQ(ctx.last_y, 240);
}

#if LH_LIBRARY_OPTION_OS_WINDOW
TEST(os_menu, system_backend_init_populates_popup_slot)
{
    lh_os_menu_backend_t backend;

    lh_os_menu_backend_system_init(lh_addr_of(backend));
    EXPECT_NE(lh_os_menu_backend_get_popup(lh_addr_of(backend)), lh_null);
}
#endif
