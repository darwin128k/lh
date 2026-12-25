/**
 * @file tabs.h
 * @brief An OS-free tabbed container widget: ::lh_ui_tabs_t.
 *
 * Non-owning tab bar and page switcher over caller-owned @p titles and
 * optional @p pages (::lh_ui_widget_t pointers). Supports click selection,
 * keyboard `navigate` when focused, and event/paint forwarding to the active
 * page.
 */

#ifndef LH_UI_TABS_H
#define LH_UI_TABS_H

#include <lh/core/font.h>
#include <lh/ui/tabs/fields.h>
#include <lh/ui/widget.h>

/** @copybrief lh_ui_tabs */
typedef struct lh_ui_tabs lh_ui_tabs_t;

/** @brief Called when the active tab index changes. */
typedef lh_void
lh_ui_tabs_change_fn(lh_ui_tabs_t *tabs, lh_usize_t index, lh_ptr context);

/** @copybrief lh_ui_tabs_change_fn */
typedef lh_ui_tabs_change_fn *lh_ui_tabs_change_fn_ptr;

/**
 * @struct lh_ui_tabs
 * @brief Non-owning tab bar and active-page switcher.
 */
struct lh_ui_tabs
{
    /** Members: ::lh_ui_tabs_fields. */
    lh_ui_tabs_fields(lh_math_rect_t, lh_str_view_t, lh_ui_widget_t, lh_font_t, lh_usize_t,
                      lh_sindex_t, lh_math_scalar_t, lh_bool_t, lh_u32_t, lh_ui_tabs_change_fn,
                      lh_ptr);
};

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Placement rectangle of @p self. */
const lh_math_rect_t *
lh_ui_tabs_get_rect(const lh_ui_tabs_t *self);

/** @brief Store placement rectangle of @p self. */
lh_void
lh_ui_tabs_set_rect(lh_ui_tabs_t *self, const lh_math_rect_t *rect);

/** @brief Number of tabs. */
lh_usize_t
lh_ui_tabs_get_count(const lh_ui_tabs_t *self);

/** @brief Active tab index, or `-1` when empty. */
lh_sindex_t
lh_ui_tabs_get_active_tab(const lh_ui_tabs_t *self);

/** @brief Select @p index (clamped to `[0, count)`), without firing callback. */
lh_void
lh_ui_tabs_set_active_tab(lh_ui_tabs_t *self, lh_sindex_t index);

/** @brief Tab header bar height in pixels. */
lh_math_scalar_t
lh_ui_tabs_get_tab_height(const lh_ui_tabs_t *self);

/** @brief Set tab header bar height in pixels. */
lh_void
lh_ui_tabs_set_tab_height(lh_ui_tabs_t *self, lh_math_scalar_t height);

/** @brief Font used for tab titles, or ::lh_null. */
const lh_font_t *
lh_ui_tabs_get_font(const lh_ui_tabs_t *self);

/** @brief Set font used for tab titles. */
lh_void
lh_ui_tabs_set_font(lh_ui_tabs_t *self, const lh_font_t *font);

/** @brief True when @p self holds keyboard focus. */
lh_bool_t
lh_ui_tabs_is_active(const lh_ui_tabs_t *self);

/** @brief Set keyboard focus state. */
lh_void
lh_ui_tabs_set_active(lh_ui_tabs_t *self, lh_bool_t active);

/** @brief Set tab bar, inactive tab, active tab, indicator, and text colours. */
lh_void
lh_ui_tabs_set_colors(lh_ui_tabs_t *self, lh_u32_t bar_color, lh_u32_t tab_color,
                      lh_u32_t active_tab_color, lh_u32_t indicator_color, lh_u32_t text_color);

/** @brief Set tab change callback and its @p context. */
lh_void
lh_ui_tabs_set_on_change(lh_ui_tabs_t *self, lh_ui_tabs_change_fn_ptr fn, lh_ptr context);

/**
 * @brief Initialize @p self at @p rect over @p count @p titles and optional @p pages.
 */
lh_void
lh_ui_tabs_init(lh_ui_tabs_t *self, const lh_math_rect_t *rect, const lh_str_view_t *titles,
                lh_ui_widget_t *const *pages, lh_usize_t count, lh_math_scalar_t tab_height);

/** @brief Arrange @p self at @p rect and arrange non-null page widgets below the tab bar. */
lh_void
lh_ui_tabs_arrange(lh_ui_tabs_t *self, const lh_math_rect_t *rect);

/** @brief Paint the tab bar and active page into @p canvas. */
lh_void
lh_ui_tabs_paint(const lh_ui_tabs_t *self, lh_draw_canvas_t *canvas);

/** @brief Handle tab selection/navigation or forward @p event to the active page. */
lh_bool_t
lh_ui_tabs_try_handle(lh_ui_tabs_t *self, const lh_input_event_t *event);

/** @brief Component contract table for binding ::lh_ui_tabs_t as ::lh_ui_widget_t. */
const lh_ui_widget_api_t *
lh_ui_tabs_get_widget_api(void);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_TABS_H */
