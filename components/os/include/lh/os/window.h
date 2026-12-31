/**
 * @file window.h
 * @brief One window — ::lh_os_window_t.
 *
 * Top-level windows are opened into an ::lh_os_app_t from outside; the first
 * linked window is main (index 0). A window may own modal children. Set
 * ::lh_os_window_set_on_close to learn when the window dies — including
 * when the user closes it (reason ::lh_os_window_close_reason_os) — and
 * ::lh_os_window_set_on_close_request to be asked first.
 *
 * The message pump lives on ::lh_os_app_run, not on the window.
 *
 * A caller can style the window instead of taking the OS frame, and none of it is
 * hardcoded here: ::lh_os_window_set_frame_v says whose frame it is,
 * ::lh_os_window_set_corner_radius cuts its corners,
 * ::lh_os_window_set_translucent_v gives it the shape of its own pixels, and
 * ::lh_os_window_set_on_zone answers point by point what the window system should do
 * — move it, resize it, or leave the press to the app. What that looks like is the
 * caller's, so a project draws and hit-tests its own title bar and its own buttons.
 *
 * Input is one chain of sinks (::lh_input_sink_fn). The window hands every event
 * to its sink (::lh_os_window_set_on_input); a recognizer in front of the sink
 * (::lh_os_window_set_recognizer) adds the gestures, and the window runs its
 * timers. A view at the end of the chain is one more sink, so a window, a
 * recognizer and a view need nothing else wired.
 *
 * **The window is the application's; what is below it is a contract**
 * (::lh_os_window_backend_t). The window calls the table it took from its
 * application when it was opened — Win32, X11 and AppKit through the system
 * backend, a board's panel, a test's fake — and the backend calls the window back
 * through the `on_native_*` up-calls. The window knows nothing of which one it
 * got, and the same code runs with an operating system and without one. What the
 * backend keeps for a window is one opaque pointer (::lh_os_window_get_native).
 */

#ifndef LH_OS_WINDOW_H
#define LH_OS_WINDOW_H

#include <lh/config.h>
#include <lh/core/input/recognizer.h>
#include <lh/os/window/backend.h>
#include <lh/os/window/fields.h>

struct lh_os_app;

/**
 * @struct lh_os_window
 * @brief One window: app or parent, modal children, the reactions, and the place.
 */
struct lh_os_window
{
    /** Members: ::lh_os_window_fields. */
    lh_os_window_fields(struct lh_os_app, struct lh_os_window, struct lh_input_recognizer,
                        lh_os_window_backend_t);
};
/** @copybrief lh_os_window */
typedef struct lh_os_window lh_os_window_t;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Owning app when top-level, or ::lh_null.
 */
struct lh_os_app *
lh_os_window_get_app(const lh_os_window_t *self);

/**
 * @brief Parent when a modal child, or ::lh_null.
 */
lh_os_window_t *
lh_os_window_get_parent(const lh_os_window_t *self);

/**
 * @brief Put @p recognizer in front of @p self's input sink; ::lh_null for none.
 *
 * The gestures of a window, and all of it in one call:
 *
 * - every event ::lh_os_window_on_native_input gets goes to
 *   ::lh_input_recognizer_feed, which hands the sink of
 *   ::lh_os_window_set_on_input the event and then the gestures it completes
 *   (synthesized, ::lh_input_event_is_synthesized). Without a recognizer the
 *   sink gets the raw events alone;
 * - a focus loss (::lh_input_kind_focus_out) goes the same way, and the
 *   recognizer cancels every pointer it held: a synthesized pointer cancel, a
 *   cancelled drag end. Nothing else needs calling;
 * - every tick of the window calls ::lh_input_recognizer_update at the
 *   backend's `now`, before `on_tick`. Without an `on_tick` period
 *   (::lh_os_window_set_on_tick) the window arms its timer by itself, for the
 *   recognizer's next deadline (::lh_input_recognizer_get_next_deadline) and
 *   for that only, so a long press arrives on time and an idle window has no
 *   timer. With a period, the update rides on it: a deadline is then late by
 *   up to one period.
 *
 * Without a sink the recognizer is neither fed nor updated: there is nobody to
 * send to. Do not call
 * ::lh_input_recognizer_update for this recognizer from `on_tick` too: the window already has. The
 * recognizer is the caller's and must outlive the window, or be cleared first. A level-1 setter:
 * stored as given.
 *
 * Example usage:
 * @code{.c}
 * lh_input_recognizer_init(lh_addr_of(recognizer), lh_null);              // defaults
 * lh_os_window_set_on_input(lh_addr_of(window), my_view_sink, lh_addr_of(view));
 * lh_os_window_set_recognizer(lh_addr_of(window), lh_addr_of(recognizer));
 * @endcode
 *
 * @param self       The window; checked by ::lh_assert_runtime_ref.
 * @param recognizer The recognizer, or ::lh_null for raw events only.
 */
lh_void
lh_os_window_set_recognizer(lh_os_window_t *self, lh_input_recognizer_t *recognizer);

/**
 * @brief The recognizer in front of @p self's sink
 *        (::lh_os_window_set_recognizer), or ::lh_null (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
lh_input_recognizer_t *
lh_os_window_get_recognizer(const lh_os_window_t *self);

/**
 * @brief True while @p self is maximized.
 */
lh_bool_t
lh_os_window_is_maximized(const lh_os_window_t *self);

/**
 * @brief Where @p self opens, or ::lh_os_window_placement_default.
 */
lh_os_window_placement_t
lh_os_window_get_placement(const lh_os_window_t *self);

/**
 * @brief The mouse buttons held over @p self as the last event of pointer `0`
 *        left them (::lh_input_button_to_mask); `0` after its cancel or a focus
 *        loss. Touch and pen contacts (pointer `1` and up) leave it alone.
 */
lh_u32_t
lh_os_window_get_pressed_buttons(const lh_os_window_t *self);

/**
 * @brief The node that links @p self into its application's window list (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
const lh_list_node_t *
lh_os_window_get_link(const lh_os_window_t *self);

/**
 * @brief The node that links @p self into its application's window list, to change
 *        in place (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @return The member itself, never ::lh_null.
 */
lh_list_node_t *
lh_os_window_get_link_mut(lh_os_window_t *self);

/**
 * @brief Store the application the window belongs to (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @param app The new value.
 */
lh_void
lh_os_window_set_app(lh_os_window_t *self, struct lh_os_app *app);

/**
 * @brief Store the window this one is a child of; ::lh_null for a top-level window (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @param parent The new value.
 */
lh_void
lh_os_window_set_parent(lh_os_window_t *self, struct lh_os_window *parent);

/**
 * @brief The list of child windows (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
const lh_list_t *
lh_os_window_get_children(const lh_os_window_t *self);

/**
 * @brief The list of child windows, to change in place (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @return The member itself, never ::lh_null.
 */
lh_list_t *
lh_os_window_get_children_mut(lh_os_window_t *self);

/**
 * @brief Whether the window is modal to its parent (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
lh_bool_t
lh_os_window_is_modal(const lh_os_window_t *self);

/**
 * @brief Store whether the window is modal to its parent (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @param modal The new value.
 */
lh_void
lh_os_window_set_modal(lh_os_window_t *self, lh_bool_t modal);

/**
 * @brief Whether the window is being closed (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
lh_bool_t
lh_os_window_is_closing(const lh_os_window_t *self);

/**
 * @brief Store whether the window is being closed (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @param closing The new value.
 */
lh_void
lh_os_window_set_closing(lh_os_window_t *self, lh_bool_t closing);

/**
 * @brief The left edge of the window's place (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
int
lh_os_window_get_x(const lh_os_window_t *self);

/**
 * @brief Store the left edge of the window's place (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @param x The new value.
 */
lh_void
lh_os_window_set_x(lh_os_window_t *self, int x);

/**
 * @brief The top edge of the window's place (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
int
lh_os_window_get_y(const lh_os_window_t *self);

/**
 * @brief Store the top edge of the window's place (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @param y The new value.
 */
lh_void
lh_os_window_set_y(lh_os_window_t *self, int y);

/**
 * @brief The width of the window's place (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
int
lh_os_window_get_width(const lh_os_window_t *self);

/**
 * @brief Store the width of the window's place (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @param width The new value.
 */
lh_void
lh_os_window_set_width(lh_os_window_t *self, int width);

/**
 * @brief The height of the window's place (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
int
lh_os_window_get_height(const lh_os_window_t *self);

/**
 * @brief Store the height of the window's place (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @param height The new value.
 */
lh_void
lh_os_window_set_height(lh_os_window_t *self, int height);

/**
 * @brief The callback told when the window changes size (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
lh_os_window_on_resize_cb
lh_os_window_get_on_resize_fn(const lh_os_window_t *self);

/**
 * @brief Store the callback told when the window changes size (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @param on_resize The new value.
 */
lh_void
lh_os_window_set_on_resize_fn(lh_os_window_t *self, lh_os_window_on_resize_cb on_resize);

/**
 * @brief The value passed to the resize callback (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
lh_ptr
lh_os_window_get_on_resize_context(const lh_os_window_t *self);

/**
 * @brief Store the value passed to the resize callback (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @param on_resize_context The new value.
 */
lh_void
lh_os_window_set_on_resize_context(lh_os_window_t *self, lh_ptr on_resize_context);

/**
 * @brief The callback that takes every raw input event (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
lh_input_sink_cb
lh_os_window_get_on_input_fn(const lh_os_window_t *self);

/**
 * @brief Store the callback that takes every raw input event (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @param on_input The new value.
 */
lh_void
lh_os_window_set_on_input_fn(lh_os_window_t *self, lh_input_sink_cb on_input);

/**
 * @brief The value passed to the input callback (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
lh_ptr
lh_os_window_get_on_input_context(const lh_os_window_t *self);

/**
 * @brief Store the value passed to the input callback (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @param on_input_context The new value.
 */
lh_void
lh_os_window_set_on_input_context(lh_os_window_t *self, lh_ptr on_input_context);

/**
 * @brief The callback told when the window dies (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
lh_os_window_on_close_cb
lh_os_window_get_on_close_fn(const lh_os_window_t *self);

/**
 * @brief Store the callback told when the window dies (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @param on_close The new value.
 */
lh_void
lh_os_window_set_on_close_fn(lh_os_window_t *self, lh_os_window_on_close_cb on_close);

/**
 * @brief The value passed to the close callback (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
lh_ptr
lh_os_window_get_on_close_context(const lh_os_window_t *self);

/**
 * @brief Store the value passed to the close callback (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @param on_close_context The new value.
 */
lh_void
lh_os_window_set_on_close_context(lh_os_window_t *self, lh_ptr on_close_context);

/**
 * @brief The callback asked whether the window may close (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
lh_os_window_on_close_request_cb
lh_os_window_get_on_close_request_fn(const lh_os_window_t *self);

/**
 * @brief Store the callback asked whether the window may close (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @param on_close_request The new value.
 */
lh_void
lh_os_window_set_on_close_request_fn(lh_os_window_t *self,
                                     lh_os_window_on_close_request_cb on_close_request);

/**
 * @brief The value passed to the close query callback (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
lh_ptr
lh_os_window_get_on_close_request_context(const lh_os_window_t *self);

/**
 * @brief Store the value passed to the close query callback (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @param on_close_request_context The new value.
 */
lh_void
lh_os_window_set_on_close_request_context(lh_os_window_t *self, lh_ptr on_close_request_context);

/**
 * @brief The callback told on the window's timer (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
lh_os_window_on_tick_cb
lh_os_window_get_on_tick_fn(const lh_os_window_t *self);

/**
 * @brief Store the callback told on the window's timer (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @param on_tick The new value.
 */
lh_void
lh_os_window_set_on_tick_fn(lh_os_window_t *self, lh_os_window_on_tick_cb on_tick);

/**
 * @brief The value passed to the tick callback (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
lh_ptr
lh_os_window_get_on_tick_context(const lh_os_window_t *self);

/**
 * @brief Store the value passed to the tick callback (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @param on_tick_context The new value.
 */
lh_void
lh_os_window_set_on_tick_context(lh_os_window_t *self, lh_ptr on_tick_context);

/**
 * @brief The period the window's timer runs at (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @return The period in milliseconds; `0` for no timer.
 */
lh_u32_t
lh_os_window_get_tick_ms(const lh_os_window_t *self);

/**
 * @brief Store the period the window's timer runs at (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @param tick_ms The new value.
 */
lh_void
lh_os_window_set_tick_ms(lh_os_window_t *self, lh_u32_t tick_ms);

/**
 * @brief Whether the window's timer runs for the recognizer alone (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
lh_bool_t
lh_os_window_is_recognizer_armed(const lh_os_window_t *self);

/**
 * @brief Store whether the window's timer runs for the recognizer alone (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @param recognizer_armed The new value.
 */
lh_void
lh_os_window_set_recognizer_armed(lh_os_window_t *self, lh_bool_t recognizer_armed);

/**
 * @brief The backend table @p self calls down through, or ::lh_null before it is
 *        opened (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
const lh_os_window_backend_t *
lh_os_window_get_backend(const lh_os_window_t *self);

/**
 * @brief Store the backend table @p self calls down through (level 1).
 *
 * Set by ::lh_os_window_open and ::lh_os_window_open_modal from the application or
 * the parent; a level-1 setter, not validated.
 *
 * @param self    The window; checked by ::lh_assert_runtime_ref.
 * @param backend The table; the caller's, and it must outlive the window.
 */
lh_void
lh_os_window_set_backend(lh_os_window_t *self, const lh_os_window_backend_t *backend);

/**
 * @brief The context passed to every call of the backend (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
lh_ptr
lh_os_window_get_backend_context(const lh_os_window_t *self);

/**
 * @brief Store the context passed to every call of the backend (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @param backend_context The new value.
 */
lh_void
lh_os_window_set_backend_context(lh_os_window_t *self, lh_ptr backend_context);

/**
 * @brief The backend's own state for @p self; ::lh_null while it is not open (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
lh_ptr
lh_os_window_get_native(const lh_os_window_t *self);

/**
 * @brief Store the backend's own state for @p self; ::lh_null while it is not open (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @param native The new value.
 */
lh_void
lh_os_window_set_native(lh_os_window_t *self, lh_ptr native);

/**
 * @brief Whose frame the window has, read by the backend in `open` (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
lh_os_window_frame_t
lh_os_window_get_frame(const lh_os_window_t *self);

/**
 * @brief Store whose frame the window has, read by the backend in `open` (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @param frame The new value.
 */
lh_void
lh_os_window_set_frame(lh_os_window_t *self, lh_os_window_frame_t frame);

/**
 * @brief The radius the corners are cut to; `0` is square (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
int
lh_os_window_get_corner(const lh_os_window_t *self);

/**
 * @brief Store the radius the corners are cut to; `0` is square (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @param corner The new value.
 */
lh_void
lh_os_window_set_corner(lh_os_window_t *self, int corner);

/**
 * @brief Whether the alpha of the window's pixels lets the desktop through (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
lh_bool_t
lh_os_window_is_translucent(const lh_os_window_t *self);

/**
 * @brief Store whether the alpha of the window's pixels lets the desktop through
 *        (level 1).
 *
 * A level-1 setter: the value is stored as given. ::lh_os_window_set_translucent_v
 * checks that the window is not open.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @param translucent The new value.
 */
lh_void
lh_os_window_set_translucent(lh_os_window_t *self, lh_bool_t translucent);

/**
 * @brief Store where the window opens (level 1).
 *
 * A level-1 setter: the value is stored as given. ::lh_os_window_set_placement_v
 * checks that the window is not open.
 *
 * @param self      The window; checked by ::lh_assert_runtime_ref.
 * @param placement The new value.
 */
lh_void
lh_os_window_set_placement(lh_os_window_t *self, lh_os_window_placement_t placement);

/**
 * @brief Store whether the window is maximized, as the backend reported (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self      The window; checked by ::lh_assert_runtime_ref.
 * @param maximized The new value.
 */
lh_void
lh_os_window_set_maximized(lh_os_window_t *self, lh_bool_t maximized);

/**
 * @brief The callback that answers the hit test (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
lh_os_window_on_zone_cb
lh_os_window_get_on_zone_fn(const lh_os_window_t *self);

/**
 * @brief Store the callback that answers the hit test (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self    The window; checked by ::lh_assert_runtime_ref.
 * @param on_zone The new value.
 */
lh_void
lh_os_window_set_on_zone_fn(lh_os_window_t *self, lh_os_window_on_zone_cb on_zone);

/**
 * @brief The value passed to the hit-test callback (level 1).
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
lh_ptr
lh_os_window_get_on_zone_context(const lh_os_window_t *self);

/**
 * @brief Store the value passed to the hit-test callback (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @param on_zone_context The new value.
 */
lh_void
lh_os_window_set_on_zone_context(lh_os_window_t *self, lh_ptr on_zone_context);

/**
 * @brief Store the mouse buttons held over the window (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self            The window; checked by ::lh_assert_runtime_ref.
 * @param pressed_buttons The new value.
 */
lh_void
lh_os_window_set_pressed_buttons(lh_os_window_t *self, lh_u32_t pressed_buttons);

/**
 * @brief Take @p self out of its app's window list and forget its app, parent and modal state.
 */
lh_void
lh_os_window_unlink(lh_os_window_t *self);

/**
 * @brief Set @p self to the empty (not-yet-open) state.
 *
 * No backend, the system frame, square corners, the default placement. Calls
 * nothing below.
 */
lh_void
lh_os_window_init(lh_os_window_t *self);

/**
 * @brief First modal child, or ::lh_null.
 */
lh_os_window_t *
lh_os_window_get_first_child(const lh_os_window_t *self);

/**
 * @brief Modal child after @p child, or ::lh_null.
 */
lh_os_window_t *
lh_os_window_get_next_child(const lh_os_window_t *self, const lh_os_window_t *child);

/**
 * @brief Notify @p on_close when the window dies.
 *
 * @p context is passed through. ::lh_null clears the slot. Fires for both
 * ::lh_os_window_close_reason_api and ::lh_os_window_close_reason_os.
 */
lh_void
lh_os_window_set_on_close(lh_os_window_t *self, lh_os_window_on_close_cb on_close, lh_ptr context);

/**
 * @brief Ask @p on_close_request before a user's close of the window goes on.
 *
 * @p context is passed through. ::lh_null clears the slot, and the window closes when
 * asked. ::lh_os_window_close and ::lh_os_window_deinit do not ask: there the
 * application has decided already.
 */
lh_void
lh_os_window_set_on_close_request(lh_os_window_t *self,
                                  lh_os_window_on_close_request_cb on_close_request,
                                  lh_ptr context);

/**
 * @brief Whether the window may close now that its user asks for it.
 *
 * The backend's way of asking ::lh_os_window_set_on_close_request, called before the
 * native window is touched. ::lh_bool_true when no callback is set.
 */
lh_bool_t
lh_os_window_can_close(lh_os_window_t *self);

/**
 * @brief Set what ::lh_os_window_set_on_resize tells @p self about its size.
 *
 * Without it a caller cannot tell a window apart from one whose size simply never
 * changes, which matters as soon as the window can be resized: a drag of one of the
 * zones named through ::lh_os_window_set_on_zone, or the window system's own
 * maximize.
 */
lh_void
lh_os_window_set_on_resize(lh_os_window_t *self, lh_os_window_on_resize_cb on_resize,
                           lh_ptr context);

/**
 * @brief Hand every input event of @p self to @p on_input, with @p context as
 *        its `self`.
 *
 * The input slot of a window: pointer down, up, move and cancel for every
 * mouse button and every touch or pen contact, the wheel in 1/120 notch, keys
 * down (with repeats) and up, typed text, focus in and out — each one
 * ::lh_input_event_t with its modifiers and a time on the ::lh_os_tick_ms
 * clock. ::lh_null clears the slot.
 *
 * With a recognizer (::lh_os_window_set_recognizer) the sink also gets the
 * gestures it makes, each after the event that completed it and synthesized
 * (::lh_input_event_is_synthesized); without one, the raw events only. A sink
 * that wants both a tap and a consumer calls the second itself: the chain has
 * one sink a link.
 *
 * Example usage:
 * @code{.c}
 * static lh_void
 * on_input(lh_self_ptr self, const lh_input_event_ptr event)
 * {
 *     struct my_main *my = lh_ptr_rcast(struct my_main, self);
 *
 *     my_view_input(lh_addr_of(my->view), event);
 * }
 *
 * lh_os_window_set_on_input(lh_addr_of(window), on_input, lh_addr_of(self));
 * @endcode
 */
lh_void
lh_os_window_set_on_input(lh_os_window_t *self, lh_input_sink_cb on_input, lh_ptr context);

/**
 * @brief Where @p self is and how big it is, into @p x, @p y, @p width and @p height.
 *
 * The **place** of the window: the rectangle it occupies. With an operating system
 * the system owns the size and says so (::lh_os_window_on_native_resize); without
 * one the application says so itself (:lh_os_window_set_size). Either way the place
 * is here, and the application can always ask.
 */
lh_void
lh_os_window_get_rect(const lh_os_window_t *self, int *x, int *y, int *width, int *height);

/**
 * @brief How big @p self is, into @p width and @p height.
 */
lh_void
lh_os_window_get_size(const lh_os_window_t *self, int *width, int *height);

/**
 * @brief Make @p self @p width by @p height.
 *
 * The application's own door into the size. The change is told to the application
 * (:lh_os_window_set_on_resize), so a layout has one place to hear it from, whether
 * the size came from the system or from here.
 */
lh_void
lh_os_window_set_size(lh_os_window_t *self, int width, int height);

/** When the recognizer of @p self next has something to send, into @p out; false, @p out
   untouched, with no recognizer, no sink or nothing waiting on time. A recognizer with no
   sink is not updated, so a deadline it cannot meet must not keep a 1 ms timer spinning. */
lh_bool_t
lh_os_window_get_recognizer_deadline(lh_os_window_t *self, lh_tick_t *out);

/**
 * @brief True while the backend holds a window for @p self
 *        (::lh_os_window_get_native is not ::lh_null).
 */
lh_bool_t
lh_os_window_is_open(const lh_os_window_t *self);

/**
 * @brief Name what the window system should do with each point of @p self.
 *
 * The one hook for styling a window's behaviour around its content, and the reason
 * none of it is hardcoded here: only the caller knows where its own chrome is. Answer
 * ::lh_os_window_zone_caption over a strip it drew itself and a press there moves the
 * window, with the OS's own move loop, its rules about the screen edges and the right
 * cursor; answer one of the edge and corner zones over a border and the OS resizes
 * the window; answer ::lh_os_window_zone_client — the default, and the answer when no
 * callback is set — and the press reaches the app as an ordinary one, so a button the
 * app drew on its own title bar keeps working.
 *
 * Set at any time: it is consulted per press and per pointer move, not read once.
 */
lh_void
lh_os_window_set_on_zone(lh_os_window_t *self, lh_os_window_on_zone_cb on_zone, lh_ptr context);

/**
 * @brief What the window system should do with the client point (@p x, @p y).
 *
 * The backend's way of asking ::lh_os_window_set_on_zone, so the answer is made in
 * one place whatever the system asks for. ::lh_os_window_zone_client when no callback
 * is set. @p x and @p y are client-area coordinates.
 */
lh_os_window_zone_t
lh_os_window_zone_at(lh_os_window_t *self, int x, int y);

/** The mouse buttons @p event leaves held over @p self: an event of pointer `0` says, its
   cancel or a focus loss lets go of all of them, anything else -- a touch contact
   included -- leaves them as they were. */
lh_void
lh_os_window_track_buttons(lh_os_window_t *self, const lh_input_event_ptr event);

/**
 * @brief Move @p self to @p x, @p y and make it @p width by @p height.
 *
 * The application's own door into the place: where there is a system the system
 * owns the size and moves the window itself, and this is for the case where there
 * is none. The size that comes with it tells the application about the change
 * (:lh_os_window_set_on_resize), so a layout has one place to hear it from.
 */
lh_void
lh_os_window_set_rect(lh_os_window_t *self, int x, int y, int width, int height);

/**
 * @brief Open @p self as a top-level window under @p app and show it.
 *
 * The window takes @p app's window backend (::lh_os_app_install_window_backend) and
 * calls its `open`. Links @p self at the end of @p app's list. The first window
 * opened is main (index 0).
 *
 * An application with no window backend, or with one that lacks a required slot,
 * is a checked failure (::lh_runtime_check_if): nothing is installed by default.
 *
 * @param app    The application; must not be null.
 * @param self   The window; not open and not linked.
 * @param title  The title; must not be null.
 * @param width  The client width asked for.
 * @param height The client height asked for.
 * @return True when the backend opened the window; false when it could not.
 */
lh_bool_t
lh_os_window_open(struct lh_os_app *app, lh_os_window_t *self, const lh_char_t *title, int width,
                  int height);

/**
 * @brief Open @p self as a modal child of @p parent and show it.
 *
 * The child takes @p parent's backend. Disables @p parent until @p self closes,
 * when the backend can (its `set_enabled` slot). Links into @p parent's children.
 *
 * @param parent The parent; open.
 * @param self   The window; not open, not linked and not @p parent.
 * @param title  The title; must not be null.
 * @param width  The client width asked for.
 * @param height The client height asked for.
 * @return True when the backend opened the window.
 */
lh_bool_t
lh_os_window_open_modal(lh_os_window_t *parent, lh_os_window_t *self, const lh_char_t *title,
                        int width, int height);

/**
 * @brief Minimize, maximize or restore @p self, the way its own frame's buttons do.
 *
 * These are here because a window with a frame of its own has no system buttons to
 * press: `minimize` sends it to the taskbar in its minimized state, `set_maximized`
 * fills the screen and puts it back, and the restore is the same call with the other
 * argument. A maximized window answers ::lh_os_window_is_maximized so a button knows
 * which way round to draw itself.
 *
 * A no-op when the window is closed, or when the backend has no such slot. A
 * maximized window is resized by the backend, which is why
 * ::lh_os_window_set_on_resize exists.
 */
lh_void
lh_os_window_minimize(lh_os_window_t *self);

/**
 * @brief Maximize @p self, or restore it when @p maximized is false. See
 *        ::lh_os_window_minimize.
 */
lh_void
lh_os_window_maximize(lh_os_window_t *self, lh_bool_t maximized);

/**
 * @brief Keep @p self above the windows of other programs, or put it back among them.
 *
 * A no-op when the window is closed, or when the backend has no such slot.
 *
 * @param self    The window; not null.
 * @param topmost Whether it stays above.
 */
lh_void
lh_os_window_set_topmost(lh_os_window_t *self, lh_bool_t topmost);

/**
 * @brief The picture the system shows for @p self: in the taskbar, in the window
 *        switcher, on a system frame.
 *
 * One picture for every size: the backend scales it to what the system asks for
 * (::lh_draw_image_try_scale), so give it the largest one there is. Nothing is kept:
 * the pixels are needed only until the call returns.
 *
 * A no-op when the window is closed, when the backend has no such slot, or for a
 * surface that is not valid (the rules of ::lh_os_window_present).
 *
 * @param self The window; not null.
 * @param icon Packed top-down R, G, B, A pixels; not null.
 */
lh_void
lh_os_window_set_icon(lh_os_window_t *self, const lh_os_window_surface_t *icon);

/**
 * @brief Update the title bar text of @p self to @p title (UTF-8).
 *
 * No-op when @p self is not open or the backend has no `set_title` slot.
 *
 * @param self  The window; checked by ::lh_assert_runtime_ref.
 * @param title Null-terminated UTF-8 string; checked by ::lh_assert_runtime_ref.
 */
lh_void
lh_os_window_set_title(lh_os_window_t *self, const lh_char_t *title);

/**
 * @brief Set the pointer cursor shape over @p self's client area.
 *
 * No-op when @p self is not open or the backend has no `set_cursor` slot.
 *
 * @param self   The window; checked by ::lh_assert_runtime_ref.
 * @param cursor Desired cursor shape.
 */
lh_void
lh_os_window_set_cursor(lh_os_window_t *self, lh_os_window_cursor_t cursor);

/**
 * @brief Set the minimum client size of @p self in logical points.
 *
 * Passing `0` for a dimension clears that constraint. No-op when @p self is
 * not open, a dimension is negative, or the backend has no `set_min_size` slot.
 *
 * @param self       The window; checked by ::lh_assert_runtime_ref.
 * @param min_width  Minimum client width (`>= 0`).
 * @param min_height Minimum client height (`>= 0`).
 */
lh_void
lh_os_window_set_min_size(lh_os_window_t *self, int min_width, int min_height);

/**
 * @brief Read the DPI / backing scale factor of @p self (`1.0f` at 96 DPI / 1x).
 *
 * Returns `1.0f` when @p self is not open or the backend has no `get_scale` slot.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 * @return Positive scale factor (`>= 1.0f` on standard/HiDPI displays).
 */
lh_float_t
lh_os_window_get_scale(const lh_os_window_t *self);

/**
 * @brief Ask the window system to repaint @p self on the next message-loop pass.
 *
 * No-op when @p self is not open or the backend has no `invalidate` slot.
 *
 * @param self The window; checked by ::lh_assert_runtime_ref.
 */
lh_void
lh_os_window_invalidate(lh_os_window_t *self);

/**
 * @brief Return the paint callback of @p self, or ::lh_null (level 1).
 */
lh_os_window_on_paint_cb
lh_os_window_get_on_paint_fn(const lh_os_window_t *self);

/**
 * @brief Set the paint callback for @p self, or ::lh_null to clear.
 */
lh_void
lh_os_window_set_on_paint(lh_os_window_t *self, lh_os_window_on_paint_cb on_paint,
                          lh_ptr context);

/**
 * @brief Set the file-drop callback for @p self, or ::lh_null to clear.
 */
lh_void
lh_os_window_set_on_drop_files(lh_os_window_t *self, lh_os_window_on_drop_files_cb on_drop_files,
                               lh_ptr context);

/**
 * @brief Let the system move @p self with the pointer that is down on it now.
 *
 * Called from the input sink, on the press that begins the move. It is what
 * ::lh_os_window_zone_caption asks for ahead of the press -- the system's own move
 * loop, with its rules about the screen edges -- for an application that has to see
 * the press first: a caption is the system's, and its right button and its wheel
 * never reach the application.
 *
 * The system takes the pointer, so the press ends in ::lh_input_kind_pointer_cancel
 * and not in a release. The call may return at once or when the move is over; the
 * window's tick (::lh_os_window_set_on_tick) runs either way.
 *
 * A no-op when the window is closed, or when the backend has no such slot.
 *
 * @param self The window; not null.
 */
lh_void
lh_os_window_start_move(lh_os_window_t *self);

/**
 * @brief Get @p self's client area size, or false when it is closed.
 *
 * The same two numbers ::lh_os_window_set_on_resize hands over, for a caller that
 * wants them once instead of waiting to be told. The backend is asked when it can
 * answer (`get_client_size`); otherwise the size the window was last told.
 */
lh_bool_t
lh_os_window_get_client_size(const lh_os_window_t *self, int *width, int *height);

/**
 * @brief Present a non-owning pixel surface in @p self synchronously.
 *
 * The window does not copy the pixels; the caller's buffer must remain valid
 * until this call returns. The Win32 backend draws synchronously. Returns false
 * for invalid surfaces, a closed window, or a backend without presentation.
 *
 * @param self The window; not null.
 * @param surface Packed top-down R, G, B, A pixels; not null.
 * @param damage Damaged surface rectangle, or null/empty for the whole surface.
 * @return True when the backend presented the pixels.
 */
lh_bool_t
lh_os_window_present(lh_os_window_t *self, const lh_os_window_surface_t *surface,
                     const lh_math_rect_t *damage);

/**
 * @brief Where @p self is on the screen, into @p x and @p y: the top-left corner in
 *        screen coordinates, which is what ::lh_os_window_set_placement_v counts in.
 *
 * The window system may answer differently from what placement asked for — a
 * window dragged somewhere, or restored from a maximize — so this is the position,
 * not the request. The backend is asked when it can answer (`get_position`);
 * otherwise the place the window keeps.
 *
 * @return True when the position was read; false when the window is closed.
 */
lh_bool_t
lh_os_window_get_position(const lh_os_window_t *self, int *x, int *y);

/**
 * @brief Draw @p self's frame and chrome instead of the OS's.
 *
 * Call before ::lh_os_window_open — what it says is read at creation time.
 * ::lh_os_window_frame_own creates the window with no OS frame at all: its client is
 * the whole window, so the width and height given to open are the client size with
 * nothing subtracted for a frame. Everything that was drawn on that frame is now the
 * app's to paint and the app's to hit test; tell the window system which of it moves
 * and resizes the window with ::lh_os_window_set_on_zone.
 *
 * The default, ::lh_os_window_frame_system, is the ordinary OS frame with its
 * caption, menu and resize borders, and needs nothing else set.
 */
lh_void
lh_os_window_set_frame_v(lh_os_window_t *self, lh_os_window_frame_t frame);

/**
 * @brief Cut @p self's corners to a rounded region of @p radius pixels.
 *
 * The corners are clipped away, not painted over: the window is cut to a rounded
 * region, which is the only way to round a window on a system with no compositor
 * behind it. Works with either frame and may be set before or after opening; `0` or
 * less is square.
 *
 * @p radius is in pixels and is clamped by the window system to what fits.
 */
lh_void
lh_os_window_set_corner_radius(lh_os_window_t *self, int radius);

/**
 * @brief Let the alpha of the pixels presented to @p self decide what is seen of the
 *        desktop behind it.
 *
 * The window has the shape of its pixels: where they are transparent there is no
 * window, and a press there goes to whatever is behind it; where they are partly
 * transparent the desktop is seen through them. ::lh_os_window_set_corner_radius cuts
 * nothing on such a window, and nothing is seen of it until its first pixels are
 * presented (::lh_os_window_present).
 *
 * Call before ::lh_os_window_open, like ::lh_os_window_set_frame_v. It takes a window
 * with a frame of its own (::lh_os_window_frame_own); with the system's frame it is not
 * read. On a system that cannot mix a window with the desktop (X11 without a
 * compositor) the partly transparent pixels are seen over black, and the shape stays.
 *
 * @param self The window; not null, not open.
 * @param translucent Whether the desktop is seen through.
 */
lh_void
lh_os_window_set_translucent_v(lh_os_window_t *self, lh_bool_t translucent);

/** The window timer of @p self for its recognizer, when no `on_tick` period runs it: armed
   for the recognizer's next deadline -- again when @p rearm, else only when it is not
   running yet -- and stopped once nothing waits on time. */
lh_void
lh_os_window_arm_recognizer(lh_os_window_t *self, lh_bool_t rearm);

/**
 * @brief Called from the backend when its window is gone.
 *
 * Invokes the on-close callback, clears the native state, re-enables a modal
 * parent, and unlinks from app or parent.
 */
lh_void
lh_os_window_on_native_destroy(lh_os_window_t *self);

/**
 * @brief Called from the backend after the client area changed.
 *
 * Records the maximized state and then fires ::lh_os_window_set_on_resize, so both
 * facts a caller needs about a size change arrive the same way.
 *
 * An empty client (either dimension zero) records the maximized state but fires
 * nothing: a window that has just been created sends its size before creation has
 * applied the one it was asked for, and a minimized window has no client at all.
 * Neither is a size to lay out for; the next message carrying a real one is.
 */
lh_void
lh_os_window_on_native_resize(lh_os_window_t *self, int width, int height, lh_bool_t maximized);

/**
 * @brief Notify @p on_tick every @p ms (::lh_os_window_on_tick_fn), or @p ms `0` to
 *        stop.
 *
 * This exists because of a way an app that polls something goes wrong without it. The
 * only thing a window gets back on its own is a **paint**, so the poll was run inside
 * the paint and its answer -- "I still have requests due" -- was thrown away. The
 * device was asked three questions and then went quiet, with a status line saying it had
 * answered everything. The obvious repair is to invalidate when the poll is not done,
 * and that is a **spin**: the next paint comes back at once, the gap between two
 * questions to the same device has not elapsed, the poll sends nothing and says it is
 * still busy, and 219 requests turn into 219 requests times the gap in wasted frames at
 * full CPU. A timer is what turns "ask for the next frame" into "come back at 20 ms".
 *
 * @p ms below the window system's minimum is raised to it rather than refused: a caller
 * that asks for 1 ms on a system whose timer resolution is 15.6 ms asked for as fast as
 * it can, and refusing turns a too-fast request into no timer at all.
 *
 * The period is kept either way; the backend's timer (its `set_timer` slot) is armed
 * when the window is open, and a period asked for before the window existed is armed
 * on opening. A backend without a timer leaves the ticks to whoever calls
 * ::lh_os_window_on_native_tick. @p on_tick ::lh_null stops the timer.
 */
lh_void
lh_os_window_set_on_tick(lh_os_window_t *self, lh_os_window_on_tick_cb on_tick, lh_ptr context,
                         lh_u32_t ms);

/**
 * @brief Close children, then have the backend destroy its window and unlink
 *        @p self.
 *
 * Ends in ::lh_os_window_on_native_destroy: from the backend, or from here when the
 * backend did not get to it. A window that was never opened is only unlinked.
 */
lh_void
lh_os_window_close(lh_os_window_t *self);

/**
 * @brief Say where @p self opens for the first time.
 *
 * Call before ::lh_os_window_open, like ::lh_os_window_set_frame_v: what it says is
 * read at creation. The default, ::lh_os_window_placement_default, is the window
 * system's own choice, which on Win32 is a cascade from the top-left corner and not
 * where a user expects a window to be.
 *
 * ::lh_os_window_placement_center puts it in the middle of the work area of the
 * monitor it opens on — a modal child on the monitor its owner is on — and keeps
 * the title reachable when the window is larger than that area.
 *
 * This is where a window *opens*. Moving one that is already up is the window
 * system's drag, and ::lh_os_window_maximize restores it to the rectangle it
 * was opened at.
 */
lh_void
lh_os_window_set_placement_v(lh_os_window_t *self, lh_os_window_placement_t placement);

/** The recognizer's timers at @p self's tick: what is due by now to the sink, then the timer
   for the next deadline. Nothing without a recognizer, a sink or a backend clock. */
lh_void
lh_os_window_update_recognizer(lh_os_window_t *self);

/** @p event down @p self's chain: to the sink, through the recognizer when there is one,
   whose timer is then armed for a deadline the event may have set. Nothing without a
   sink. */
lh_void
lh_os_window_send_input(lh_os_window_t *self, const lh_input_event_ptr event);

/**
 * @brief Close if needed and clear @p self.
 *
 * An open window is closed first (::lh_os_window_close); its close reaction is
 * cleared either way.
 */
lh_void
lh_os_window_deinit(lh_os_window_t *self);

/**
 * @brief Called from the backend when the window's timer goes off.
 *
 * Updates the recognizer first (::lh_os_window_set_recognizer), then invokes the
 * on-tick callback if there is one. The native side owns the schedule; this
 * is only the delivery, and it is a no-op for a window with no callback rather than a
 * crash -- a window whose timer was stopped by the window system, or one that was never
 * given a period, still gets messages.
 */
lh_void
lh_os_window_on_native_tick(lh_os_window_t *self);

/**
 * @brief Called from the backend with one input event.
 *
 * Records the buttons a mouse event leaves held
 * (::lh_os_window_get_pressed_buttons; a pointer cancel and a focus loss clear
 * them), then sends @p event down the chain (::lh_os_window_send_input): to
 * ::lh_os_window_set_on_input's sink, through the recognizer of
 * ::lh_os_window_set_recognizer when there is one. Every backend delivers
 * through here — Win32, X11, AppKit, a board's touch driver. The window may be
 * closed when this returns: the sink may close it.
 */
lh_void
lh_os_window_on_native_input(lh_os_window_t *self, const lh_input_event_ptr event);

/**
 * @brief Called from the backend when the window system asks @p self to paint.
 *
 * @return ::lh_bool_true if a paint callback was installed and called, ::lh_bool_false
 *         otherwise.
 */
lh_bool_t
lh_os_window_on_native_paint(lh_os_window_t *self);

/**
 * @brief Called from the backend when files are dropped onto @p self.
 */
lh_void
lh_os_window_on_native_drop_files(lh_os_window_t *self, const lh_str_view_t *paths,
                                  lh_usize_t count);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_WINDOW_H */
