#include <lh/test/cpp.h>

#include <lh/os/terminal/pending.h>

#include <cstring>

namespace
{

TEST(os_terminal_pending, starts_with_nothing)
{
    lh_os_terminal_pending_t pending;
    lh_char_t out[4];

    lh_os_terminal_pending_init(&pending);
    EXPECT_EQ(lh_os_terminal_pending_get_size(&pending), 0U);
    EXPECT_EQ(lh_os_terminal_pending_take(&pending, out, sizeof(out)), 0U);
}

TEST(os_terminal_pending, gives_the_oldest_first_and_keeps_what_has_no_room)
{
    lh_os_terminal_pending_t pending;
    lh_char_t out[4] = {};

    lh_os_terminal_pending_init(&pending);
    lh_os_terminal_pending_put(&pending, "abcd", 4U);
    EXPECT_EQ(lh_os_terminal_pending_take(&pending, out, 1U), 1U);
    EXPECT_EQ(out[0], 'a');
    EXPECT_EQ(lh_os_terminal_pending_take(&pending, out, 2U), 2U);
    EXPECT_EQ(memcmp(out, "bc", 2U), 0);
    EXPECT_EQ(lh_os_terminal_pending_take(&pending, out, sizeof(out)), 1U);
    EXPECT_EQ(out[0], 'd');
    EXPECT_EQ(lh_os_terminal_pending_get_size(&pending), 0U);
}

TEST(os_terminal_pending, a_new_character_replaces_the_old)
{
    lh_os_terminal_pending_t pending;
    lh_char_t out[4] = {};

    lh_os_terminal_pending_init(&pending);
    lh_os_terminal_pending_put(&pending, "abc", 3U);
    lh_os_terminal_pending_put(&pending, "x", 1U);
    EXPECT_EQ(lh_os_terminal_pending_take(&pending, out, sizeof(out)), 1U);
    EXPECT_EQ(out[0], 'x');
}

} // namespace
