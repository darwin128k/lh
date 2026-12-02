#ifndef LH_UI_LIST_INTERNAL_H
#define LH_UI_LIST_INTERNAL_H

#include <lh/ui/list.h>

LH_COMPILER_EXTERN_C_BEGIN

void
lh_ui_list_set_object_class(lh_ui_list_t *self, const lh_ui_object_class_t *object_class);

void
lh_ui_list_set_default_class(lh_ui_list_t *self);

LH_COMPILER_EXTERN_C_END

#endif