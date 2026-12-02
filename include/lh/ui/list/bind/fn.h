/** @file fn.h @brief Bind one model item to a recycled list row. */
#ifndef LH_UI_LIST_BIND_FN_H
#define LH_UI_LIST_BIND_FN_H

#include <lh/core/numeric/fixed/types.h>
#include <lh/core/compiler/extern/c.h>

struct lh_ui_object;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Populate a caller-owned row with the item at @p index. */
typedef void(lh_ui_list_bind_fn)(struct lh_ui_object *row, lh_u16_t index, void *context);

LH_COMPILER_EXTERN_C_END

#endif
