/**
 * @file verdict.h
 * @brief Whether a check holds and, when it does not, what it saw.
 */

#ifndef LH_TEST_CPP_VERDICT_H
#define LH_TEST_CPP_VERDICT_H

#include <memory>
#include <string>
#include <type_traits>
#include <utility>

#include <lh/test/cpp/message.h>

namespace lh::test
{

/**
 * @brief The result of a check.
 *
 * A check that holds allocates nothing: some tests make a million of them. A function of a
 * test may return one to `EXPECT_TRUE` and explain itself with `<<`.
 */
class verdict
{
  public:
    /** @brief The two sides of a comparison, or a note, of a check that does not hold. */
    struct details
    {
        bool compared = false;
        std::string left;
        std::string right;
        message note;
    };

    /** @brief What @p condition is as a `bool`. */
    template <typename T, typename = std::enable_if_t<!std::is_same_v<std::decay_t<T>, verdict>>>
    explicit verdict(const T &condition)
        : m_details(static_cast<bool>(condition) ? nullptr : std::make_unique<details>())
    {
    }

    /** @brief A comparison that does not hold. */
    static verdict
    differs(std::string left, std::string right)
    {
        verdict result(false);

        result.m_details->compared = true;
        result.m_details->left = std::move(left);
        result.m_details->right = std::move(right);
        return result;
    }

    explicit
    operator bool() const
    {
        return m_details == nullptr;
    }

    /** @brief The reason, or `nullptr` for a check that holds. */
    const details *
    why() const
    {
        return m_details.get();
    }

    /** @brief Explain a check that does not hold; nothing for one that does. */
    template <typename T>
    verdict &&
    operator<<(const T &value) &&
    {
        if (m_details != nullptr)
        {
            m_details->note << value;
        }
        return std::move(*this);
    }

  private:
    std::unique_ptr<details> m_details;
};

} // namespace lh::test

#endif /* LH_TEST_CPP_VERDICT_H */
