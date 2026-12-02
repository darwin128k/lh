/** @file fn.h @brief Function type for matching an object to a theme rule. */
#ifndef LH_UI_THEME_MATCH_FN_H
#define LH_UI_THEME_MATCH_FN_H
#include <lh/ui/object.h>
typedef lh_bool_t lh_ui_theme_match_fn(const lh_ui_object_t *object, const void *context);
#endif
