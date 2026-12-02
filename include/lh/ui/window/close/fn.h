/** @file fn.h @brief Handle activation of a window's close control. */
#ifndef LH_UI_WINDOW_CLOSE_FN_H
#define LH_UI_WINDOW_CLOSE_FN_H

struct lh_ui_scene;
struct lh_ui_window;

/** @brief Called after the pointer is released inside a window close control. */
typedef void lh_ui_window_close_fn(struct lh_ui_scene *scene,
                                  struct lh_ui_window *window, void *context);

#endif
