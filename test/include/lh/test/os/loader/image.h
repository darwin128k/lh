/**
 * @file image.h
 * @brief The name of a loadable image on this system: ::lh_test_os_loader_image_get_name.
 */

#ifndef LH_TEST_OS_LOADER_IMAGE_H
#define LH_TEST_OS_LOADER_IMAGE_H

#include <lh/core/compiler/extern/c.h>
#include <lh/test/string.h>

LH_COMPILER_EXTERN_C_BEGIN

/** @brief @p stem and the extension a shared object has here, such as `.dll`. */
lh_test_string_t
lh_test_os_loader_image_get_name(lh_str_cptr stem);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_OS_LOADER_IMAGE_H */
