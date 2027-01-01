#include <lh/version.h>

// The header stands alone: the preprocessor knows the numbers before anything else of lh.
#if !defined(LH_VERSION_MAJOR) || !defined(LH_VERSION_MINOR) || !defined(LH_VERSION_PATCH)
#    error "lh/version.h does not define the version"
#endif
#if LH_VERSION_MAJOR == 0 && LH_VERSION_MINOR == 0 && LH_VERSION_PATCH == 0
#    error "lh/version.h holds no version"
#endif

#include <lh/test/cpp.h>

#include <string>

namespace
{

TEST(version_header, matches_the_version_file)
{
    const std::string text = std::to_string(LH_VERSION_MAJOR) + "." +
                             std::to_string(LH_VERSION_MINOR) + "." +
                             std::to_string(LH_VERSION_PATCH);
    EXPECT_EQ(text, LH_TEST_VERSION);
}

} // namespace
