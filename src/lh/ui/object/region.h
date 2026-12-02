/** @file region.h @brief Internal calls for UI work already mapped in code region 1. */
#ifndef LH_UI_OBJECT_REGION_H
#define LH_UI_OBJECT_REGION_H

#include <lh/ui/object.h>

LH_COMPILER_EXTERN_C_BEGIN

/* Call only while code region 1 is mapped; avoids a nested region switch. */
void
lh_ui_object_invalidate_region_1(const lh_ui_object_t *self);

/* Call only while code region 2 is mapped. */
void
lh_ui_object_set_layout_bounds_region_2(lh_ui_object_t *self, const lh_ui_rect_t *bounds);

LH_COMPILER_EXTERN_C_END

#endif
