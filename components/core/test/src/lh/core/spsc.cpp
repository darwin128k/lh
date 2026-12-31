#include <gtest/gtest.h>
#include <lh/core/spsc.h>
#include <memory>

namespace
{
using queue_owner = std::unique_ptr<lh_spsc_t, decltype(&lh_spsc_destroy)>;
} // namespace
TEST(spsc, rejects_invalid_capacity_and_rejects_newest_when_full)
{
    unsigned storage[8];
    EXPECT_EQ(lh_spsc_create(storage, 3, sizeof storage[0]), nullptr);
    queue_owner queue(lh_spsc_create(storage, 8, sizeof storage[0]), lh_spsc_destroy);
    ASSERT_NE(queue, nullptr);
    EXPECT_EQ(lh_spsc_peek(queue.get()), nullptr);
    for (unsigned i = 0; i < 8; ++i)
    {
        ASSERT_TRUE(lh_spsc_push(queue.get(), &i));
    }
    unsigned newest = 8;
    EXPECT_FALSE(lh_spsc_push(queue.get(), &newest));
    for (unsigned i = 0; i < 8; ++i)
    {
        const auto item = static_cast<const unsigned *>(lh_spsc_peek(queue.get()));
        ASSERT_NE(item, nullptr);
        EXPECT_EQ(*item, i);
        lh_spsc_release(queue.get());
    }
    EXPECT_EQ(lh_spsc_peek(queue.get()), nullptr);
}
