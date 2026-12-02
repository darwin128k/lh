/** @file fn.h @brief Called when an object inside a class scope receives focus. */
#ifndef LH_UI_OBJECT_FOCUS_CHILD_FN_H
#define LH_UI_OBJECT_FOCUS_CHILD_FN_H
struct lh_ui_object;
typedef void lh_ui_object_focus_child_fn(struct lh_ui_object *scope,
                                         struct lh_ui_object *focused);
#endif
