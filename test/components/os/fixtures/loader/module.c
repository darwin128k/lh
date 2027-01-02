/**
 * @file module.c
 * @brief A real shared module with observable start and stop calls.
 */

#include <lh/os/module/api.h>

/** Start/stop counters visible while an independent native reference is held. */
lh_uint_t lh_test_loader_counts[2];

/**
 * @brief Start the fixture.
 * @param self Host-owned module object, not used.
 * @return True after recording activation.
 */
lh_bool_t
lh_test_loader_start(struct lh_os_module *self)
{
    (void)self;
    ++lh_test_loader_counts[0];
    return lh_bool_true;
}

/**
 * @brief Stop the fixture.
 * @param self Host-owned module object, not used.
 */
lh_void
lh_test_loader_stop(struct lh_os_module *self)
{
    (void)self;
    ++lh_test_loader_counts[1];
}

/** The module method table exported by the native image. */
const lh_os_module_api_t lh_test_loader_entry = {lh_test_loader_start, lh_test_loader_stop};
