/**
 * @file message.h
 * @brief What a test adds to a check with `<<`.
 */

#ifndef LH_TEST_CPP_MESSAGE_H
#define LH_TEST_CPP_MESSAGE_H

#include <sstream>
#include <string>

namespace lh::test
{

/** @brief A text put together from anything a stream takes. */
class message
{
  public:
    template <typename T>
    message &
    operator<<(const T &value)
    {
        m_stream << value;
        return *this;
    }

    std::string
    str() const
    {
        return m_stream.str();
    }

  private:
    std::ostringstream m_stream;
};

} // namespace lh::test

#endif /* LH_TEST_CPP_MESSAGE_H */
