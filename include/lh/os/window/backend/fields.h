/**
 * @file fields.h
 * @brief Macro for declaring the members of ::lh_os_window_backend_t.
 */

#ifndef LH_OS_WINDOW_BACKEND_FIELDS_H
#define LH_OS_WINDOW_BACKEND_FIELDS_H

/**
 * @def lh_os_window_backend_fields(open_fn, close_fn, now_fn, set_timer_fn, set_enabled_fn,
 * minimize_fn, set_maximized_fn, set_corner_radius_fn, get_client_size_fn, get_position_fn,
 * now_us_fn, present_fn, set_topmost_fn, set_icon_fn, start_move_fn, get_work_area_fn,
 * set_title_fn, set_cursor_fn, set_min_size_fn, get_scale_fn, invalidate_fn)
 * @brief The slots of the contract: one pointer per call.
 *
 * Each parameter is a function type; the members are pointers to it. The
 * backend's context is not a field: whoever holds the table holds the context
 * beside it and passes it into every call.
 *
 * @param open_fn ::lh_os_window_backend_open_fn.
 * @param close_fn ::lh_os_window_backend_close_fn.
 * @param now_fn ::lh_timer_clock_fn.
 * @param set_timer_fn ::lh_os_window_backend_set_timer_fn.
 * @param set_enabled_fn ::lh_os_window_backend_set_enabled_fn.
 * @param minimize_fn ::lh_os_window_backend_minimize_fn.
 * @param set_maximized_fn ::lh_os_window_backend_set_maximized_fn.
 * @param set_corner_radius_fn ::lh_os_window_backend_set_corner_radius_fn.
 * @param get_client_size_fn ::lh_os_window_backend_get_client_size_fn.
 * @param get_position_fn ::lh_os_window_backend_get_position_fn.
 * @param now_us_fn ::lh_os_window_backend_now_us_fn.
 * @param present_fn ::lh_os_window_backend_present_fn; optional pixel presentation.
 * @param set_topmost_fn ::lh_os_window_backend_set_topmost_fn.
 * @param set_icon_fn ::lh_os_window_backend_set_icon_fn.
 * @param start_move_fn ::lh_os_window_backend_start_move_fn.
 * @param get_work_area_fn ::lh_os_window_backend_get_work_area_fn.
 * @param set_title_fn ::lh_os_window_backend_set_title_fn.
 * @param set_cursor_fn ::lh_os_window_backend_set_cursor_fn.
 * @param set_min_size_fn ::lh_os_window_backend_set_min_size_fn.
 * @param get_scale_fn ::lh_os_window_backend_get_scale_fn.
 * @param invalidate_fn ::lh_os_window_backend_invalidate_fn.
 */
#define lh_os_window_backend_fields(                                                               \
    open_fn, close_fn, now_fn, set_timer_fn, set_enabled_fn, minimize_fn, set_maximized_fn,        \
    set_corner_radius_fn, get_client_size_fn, get_position_fn, now_us_fn, present_fn,              \
    set_topmost_fn, set_icon_fn, start_move_fn, get_work_area_fn, set_title_fn, set_cursor_fn,     \
    set_min_size_fn, get_scale_fn, invalidate_fn)                                                  \
    open_fn *open;                                                                                 \
    close_fn *close;                                                                               \
    now_fn *now;                                                                                   \
    set_timer_fn *set_timer;                                                                       \
    set_enabled_fn *set_enabled;                                                                   \
    minimize_fn *minimize;                                                                         \
    set_maximized_fn *set_maximized;                                                               \
    set_corner_radius_fn *set_corner_radius;                                                       \
    get_client_size_fn *get_client_size;                                                           \
    get_position_fn *get_position;                                                                 \
    now_us_fn *now_us;                                                                             \
    present_fn *present;                                                                           \
    set_topmost_fn *set_topmost;                                                                   \
    set_icon_fn *set_icon;                                                                         \
    start_move_fn *start_move;                                                                     \
    get_work_area_fn *get_work_area;                                                               \
    set_title_fn *set_title;                                                                       \
    set_cursor_fn *set_cursor;                                                                     \
    set_min_size_fn *set_min_size;                                                                 \
    get_scale_fn *get_scale;                                                                       \
    invalidate_fn *invalidate

#endif /* LH_OS_WINDOW_BACKEND_FIELDS_H */
