/**
 * @file scene.h
 * @brief ::lh_ui_scene_t — a root object and focus within its UI tree.
 *
 * The scene references caller-owned objects; it does not create or destroy
 * them. Directional focus traversal follows depth-first tree order by default;
 * scenes may select spatial navigation. Both modes skip objects hidden or
 * disabled anywhere in their parent chain. An optional focus scope restricts
 * navigation to a subtree.
 */

#ifndef LH_UI_SCENE_H
#define LH_UI_SCENE_H

#include <lh/ui/input.h>
#include <lh/ui/painter.h>
#include <lh/ui/scene/fields.h>
#include <lh/ui/scene/navigation.h>
#include <lh/ui/scene/paint/dispatch/cb.h>
#include <lh/ui/theme.h>

/** @brief Maximum simultaneous pointers tracked by each scene (default: 2). */
#ifndef LH_UI_SCENE_POINTER_CAPACITY
#    define LH_UI_SCENE_POINTER_CAPACITY 2
#endif
#if LH_UI_SCENE_POINTER_CAPACITY < 1 || LH_UI_SCENE_POINTER_CAPACITY > 255
#    error LH_UI_SCENE_POINTER_CAPACITY must be between 1 and 255
#endif

/** @brief A scene over a caller-owned object tree. */
typedef struct lh_ui_scene
{
    lh_ui_scene_fields(lh_ui_object_t *, const lh_ui_theme_t *, LH_UI_SCENE_POINTER_CAPACITY);
} lh_ui_scene_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Root of the scene. @param self Not ::lh_null. */
const lh_ui_object_t *
lh_ui_scene_get_root(const lh_ui_scene_t *self);

/** @brief The root object, to change: what ::lh_ui_scene_get_root returns, mutable. @param self Not
 * ::lh_null. */
lh_ui_object_t *
lh_ui_scene_get_root_mut(lh_ui_scene_t *self);

/** @brief Focused object, or ::lh_null. @param self Not ::lh_null. */
const lh_ui_object_t *
lh_ui_scene_get_focused(const lh_ui_scene_t *self);

/** @brief Object currently under the most recently updated pointer, or
 * ::lh_null. */
const lh_ui_object_t *
lh_ui_scene_get_hovered(const lh_ui_scene_t *self);

/** @brief The hovered object, to change: what ::lh_ui_scene_get_hovered returns, mutable. @param
 * self Not ::lh_null. */
lh_ui_object_t *
lh_ui_scene_get_hovered_mut(lh_ui_scene_t *self);

/** @brief Focus scope, or ::lh_null when focus may move through the full scene.
 */
const lh_ui_object_t *
lh_ui_scene_get_focus_scope(const lh_ui_scene_t *self);

/** @brief Read the raw theme reference stored on the scene. */
const lh_ui_theme_t *
lh_ui_scene_get_theme_ref(const lh_ui_scene_t *self);

/** @brief Replace the stored theme reference without resolving styles. */
void
lh_ui_scene_set_theme_ref(lh_ui_scene_t *self, const lh_ui_theme_t *theme);

/** @brief Current directional focus-navigation policy. */
lh_ui_scene_navigation_mode_t
lh_ui_scene_get_navigation_mode(const lh_ui_scene_t *self);

/** @brief Optional paint dispatcher, or ::lh_null for direct callback calls. */
lh_ui_scene_paint_dispatch_cb
lh_ui_scene_get_paint_dispatch(const lh_ui_scene_t *self);

/** @brief Borrowed context passed to the optional paint dispatcher. */
void *
lh_ui_scene_get_paint_dispatch_context(const lh_ui_scene_t *self);

/**
 * @brief The next object in depth-first order.
 *
 * @param root   The root of the tree; not ::lh_null.
 * @param object The object to start from; not ::lh_null.
 * @return The next object, or ::lh_null when the subtree ended.
 */
const lh_ui_object_t *
lh_ui_scene_next_depth_first(const lh_ui_object_t *root, const lh_ui_object_t *object);

/**
 * @brief The previous object in reverse depth-first order.
 *
 * @param root   The root of the tree; not ::lh_null.
 * @param object The object to start from; not ::lh_null.
 * @return The previous object, or ::lh_null when the tree started.
 */
const lh_ui_object_t *
lh_ui_scene_previous_depth_first(const lh_ui_object_t *root, const lh_ui_object_t *object);

/**
 * @brief The object that follows the subtree of an object in depth-first order.
 *
 * @param root   The root of the tree; not ::lh_null.
 * @param object The object whose subtree ends; not ::lh_null.
 * @return The next object, or ::lh_null when the tree ended.
 */
const lh_ui_object_t *
lh_ui_scene_next_after_subtree(const lh_ui_object_t *root, const lh_ui_object_t *object);

/**
 * @brief Whether @p object is @p subtree or below it.
 * @param subtree The root of the subtree.
 * @param object  The object; ::lh_null is in no subtree.
 */
lh_bool_t
lh_ui_scene_is_in_subtree(const lh_ui_object_t *subtree, const lh_ui_object_t *object);

/**
 * @brief @p parent_opacity multiplied by the opacity of @p object's style (rounded);
 *        @p parent_opacity itself for an object with no style.
 * @param object         The object.
 * @param parent_opacity 0..255.
 * @return 0..255.
 */
lh_u8_t
lh_ui_scene_get_composite_opacity(const lh_ui_object_t *object, lh_u8_t parent_opacity);

/** @brief Store @p root as the root of the scene. @param self Not ::lh_null. */
void
lh_ui_scene_set_root(lh_ui_scene_t *self, lh_ui_object_t *root);

/** @brief Store @p paint_dispatch_context as the paint dispatch context of the scene. @param self
 * Not ::lh_null. */
void
lh_ui_scene_set_paint_dispatch_context(lh_ui_scene_t *self, void *paint_dispatch_context);

/** @brief Store @p focus_scope as the focus scope of the scene. @param self Not ::lh_null. */
void
lh_ui_scene_set_focus_scope(lh_ui_scene_t *self, lh_ui_object_t *focus_scope);

/** @brief The hovered pointer id of the scene. @param self Not ::lh_null. */
lh_u8_t
lh_ui_scene_get_hovered_pointer_id(const lh_ui_scene_t *self);

/** @brief Store @p hovered_pointer_id as the hovered pointer id of the scene. @param self Not
 * ::lh_null. */
void
lh_ui_scene_set_hovered_pointer_id(lh_ui_scene_t *self, lh_u8_t hovered_pointer_id);

/** @brief The has hovered pointer of the scene. @param self Not ::lh_null. */
lh_u8_t
lh_ui_scene_get_has_hovered_pointer(const lh_ui_scene_t *self);

/** @brief Store @p has_hovered_pointer as the has hovered pointer of the scene. @param self Not
 * ::lh_null. */
void
lh_ui_scene_set_has_hovered_pointer(lh_ui_scene_t *self, lh_u8_t has_hovered_pointer);

/** @brief The pointer target of the scene. @param self Not ::lh_null. */
lh_ui_object_t *const *
lh_ui_scene_get_pointer_target(const lh_ui_scene_t *self);

/** @brief The pointer target of the scene, to change in place. @param self Not ::lh_null. */
lh_ui_object_t **
lh_ui_scene_get_pointer_target_mut(lh_ui_scene_t *self);

/** @brief The pointer capture of the scene. @param self Not ::lh_null. */
lh_ui_object_t *const *
lh_ui_scene_get_pointer_capture(const lh_ui_scene_t *self);

/** @brief The pointer capture of the scene, to change in place. @param self Not ::lh_null. */
lh_ui_object_t **
lh_ui_scene_get_pointer_capture_mut(lh_ui_scene_t *self);

/** @brief The pointer ids of the scene. @param self Not ::lh_null. */
const lh_u8_t *
lh_ui_scene_get_pointer_ids(const lh_ui_scene_t *self);

/** @brief The pointer ids of the scene, to change in place. @param self Not ::lh_null. */
lh_u8_t *
lh_ui_scene_get_pointer_ids_mut(lh_ui_scene_t *self);

/** @brief The pointer active of the scene. @param self Not ::lh_null. */
const lh_u8_t *
lh_ui_scene_get_pointer_active(const lh_ui_scene_t *self);

/** @brief The pointer active of the scene, to change in place. @param self Not ::lh_null. */
lh_u8_t *
lh_ui_scene_get_pointer_active_mut(lh_ui_scene_t *self);

/** @brief The pointer pressed of the scene. @param self Not ::lh_null. */
const lh_u8_t *
lh_ui_scene_get_pointer_pressed(const lh_ui_scene_t *self);

/** @brief The pointer pressed of the scene, to change in place. @param self Not ::lh_null. */
lh_u8_t *
lh_ui_scene_get_pointer_pressed_mut(lh_ui_scene_t *self);

/** @brief The repeat action of the scene. @param self Not ::lh_null. */
lh_u8_t
lh_ui_scene_get_repeat_action(const lh_ui_scene_t *self);

/** @brief Store @p repeat_action as the repeat action of the scene. @param self Not ::lh_null. */
void
lh_ui_scene_set_repeat_action(lh_ui_scene_t *self, lh_u8_t repeat_action);

/** @brief The repeat counter of the scene. @param self Not ::lh_null. */
lh_u8_t
lh_ui_scene_get_repeat_counter(const lh_ui_scene_t *self);

/** @brief Store @p repeat_counter as the repeat counter of the scene. @param self Not ::lh_null. */
void
lh_ui_scene_set_repeat_counter(lh_ui_scene_t *self, lh_u8_t repeat_counter);

/** @brief Store @p paint_dispatch as the paint dispatch of the scene. @param self Not ::lh_null. */
void
lh_ui_scene_set_paint_dispatch(lh_ui_scene_t *self, lh_ui_scene_paint_dispatch_cb paint_dispatch);

/** @brief Store @p focused as the focused of the scene. @param self Not ::lh_null. */
void
lh_ui_scene_set_focused(lh_ui_scene_t *self, lh_ui_object_t *focused);

/** @brief Store @p hovered as the hovered of the scene. @param self Not ::lh_null. */
void
lh_ui_scene_set_hovered(lh_ui_scene_t *self, lh_ui_object_t *hovered);

/** @brief Store @p navigation_mode as the navigation mode of the scene. @param self Not ::lh_null.
 */
void
lh_ui_scene_set_navigation_mode(lh_ui_scene_t *self, lh_u8_t navigation_mode);

/** @brief Select tree-order or spatial navigation for directional actions.
 * Invalid modes are ignored. New scenes start in tree-order mode.
 */
void
lh_ui_scene_set_navigation_mode_v(lh_ui_scene_t *self, lh_ui_scene_navigation_mode_t mode);

/**
 * @brief Set the focus of the scene, without checking the eligibility.
 *
 * The object and its ancestors are notified about the new focus. Use
 * ::lh_ui_scene_try_set_focus to check the eligibility first.
 *
 * @param self   Not ::lh_null.
 * @param object The focused object, or ::lh_null to clear the focus.
 */
void
lh_ui_scene_change_focused(lh_ui_scene_t *self, lh_ui_object_t *object);

/** @brief Borrowed scene theme, or ::lh_null. */
const lh_ui_theme_t *
lh_ui_scene_get_theme(const lh_ui_scene_t *self);

/**
 * @brief Set an optional dispatcher for widget paint callbacks.
 *
 * A platform may use this hook to run a callback through a code window,
 * instrumentation layer, or other execution context. The callback and its
 * arguments are borrowed for the duration of the call. A dispatcher must call
 * the paint callback exactly once, synchronously, before it returns. Passing
 * ::lh_null restores direct callback invocation.
 */
void
lh_ui_scene_bind_paint_dispatch(lh_ui_scene_t *self, lh_ui_scene_paint_dispatch_cb dispatch,
                                void *context);

/** @brief Bind an optional caller-owned journal, which must outlive the scene.
 */
void
lh_ui_scene_set_damage(lh_ui_scene_t *self, lh_ui_damage_t *damage);

/**
 * @brief Whether an object belongs to the tree of the scene.
 *
 * @param self   Not ::lh_null.
 * @param object The object to look for; may be ::lh_null.
 * @return ::lh_bool_true when the object is the root of the scene or one of its
 *         descendants.
 */
lh_bool_t
lh_ui_scene_contains(const lh_ui_scene_t *self, const lh_ui_object_t *object);

/**
 * @brief The bounds of an object in scene pixels.
 *
 * The bounds are the local bounds of the object plus the local bounds of all
 * its ancestors.
 *
 * @param self   Not ::lh_null.
 * @param object The object to measure; not ::lh_null.
 * @param bounds Receives the bounds; not ::lh_null.
 * @return ::lh_bool_true when the object belongs to the scene and its bounds fit
 *         into 16 bits; ::lh_bool_false when they do not.
 */
lh_bool_t
lh_ui_scene_try_get_absolute_bounds(const lh_ui_scene_t *self, const lh_ui_object_t *object,
                                    lh_math_rect_t *bounds);

/**
 * @brief Whether every scroll scope from @p object up to the root can scroll it into
 *        view: no ancestor stops a reveal.
 * @param self   The scene.
 * @param object Not ::lh_null.
 */
lh_bool_t
lh_ui_scene_is_revealable(const lh_ui_scene_t *self, const lh_ui_object_t *object);

/**
 * @brief The absolute bounds of @p object and the part of them every ancestor lets
 *        through, inside @p viewport; with @p local_visual, that box (relative to the
 *        object) stands for the object's own bounds — a shadow that reaches past them.
 * @param self         The scene.
 * @param object       Not ::lh_null.
 * @param viewport     The visible area.
 * @param local_visual A box relative to the object, or ::lh_null for its bounds.
 * @param bounds       Receives the absolute bounds.
 * @param clip         Receives the visible part.
 * @return ::lh_bool_false when nothing of it is visible.
 */
lh_bool_t
lh_ui_scene_try_get_visual_clip(const lh_ui_scene_t *self, const lh_ui_object_t *object,
                                const lh_math_rect_t *viewport, const lh_math_rect_t *local_visual,
                                lh_math_rect_t *bounds, lh_math_rect_t *clip);

/**
 * @brief Call @p paint for @p object, through the scene's paint dispatcher when one is
 *        set (::lh_ui_scene_bind_paint_dispatch), directly otherwise; nothing for no
 *        paint.
 * @param scene   The scene.
 * @param paint   The object's paint slot, or ::lh_null.
 * @param object  The object.
 * @param painter The painter.
 * @param bounds  Where the object is, in scene pixels.
 * @param focused Whether it has the focus.
 */
void
lh_ui_scene_invoke_paint(const lh_ui_scene_t *scene, lh_ui_object_paint_cb paint,
                         const lh_ui_object_t *object, lh_ui_painter_t *painter,
                         const lh_math_rect_t *bounds, lh_bool_t focused);

/**
 * @brief The opacity of @p object and every ancestor multiplied together
 *        (::lh_ui_scene_get_composite_opacity from the object up).
 * @param object The object; 255 for ::lh_null.
 * @return 0..255.
 */
lh_u8_t
lh_ui_scene_get_ancestor_opacity(const lh_ui_object_t *object);

/**
 * @brief Bind a detached root object to the scene; focus starts empty.
 *
 * The root and all objects in its tree remain owned by the caller and must
 * outlive the scene. Use ::lh_ui_scene_try_remove_child to safely detach an
 * object subtree while the scene is active.
 */
void
lh_ui_scene_init(lh_ui_scene_t *self, lh_ui_object_t *root);

/** @brief Resolve theme styles and detect changed shared style revisions.
 * Call after mutating a theme/rule or a shared style, and after tree/class
 * changes when theme selectors depend on those objects. This walks the tree.
 */
void
lh_ui_scene_sync_styles(lh_ui_scene_t *self);

/**
 * @brief Whether an object may take the focus in the scene.
 *
 * The object must belong to the scene, be focusable, and be visible and enabled
 * along its whole parent chain. The focus scope must contain it.
 *
 * @param self   Not ::lh_null.
 * @param object The object to check; may be ::lh_null.
 * @return ::lh_bool_true when the object is eligible.
 */
lh_bool_t
lh_ui_scene_is_eligible(const lh_ui_scene_t *self, const lh_ui_object_t *object);

/**
 * @brief The visible part of an object, clipped by its ancestors and the
 * viewport.
 *
 * @param self     Not ::lh_null.
 * @param object   The object to clip; not ::lh_null.
 * @param viewport The bounds of the scene; not ::lh_null.
 * @param bounds   Receives the bounds of the object; not ::lh_null.
 * @param clip     Receives the visible part of the object; not ::lh_null.
 * @return ::lh_bool_true when the object is visible; ::lh_bool_false when it is clipped
 *         away or does not belong to the scene.
 */
lh_bool_t
lh_ui_scene_try_get_clip(const lh_ui_scene_t *self, const lh_ui_object_t *object,
                         const lh_math_rect_t *viewport, lh_math_rect_t *bounds, lh_math_rect_t *clip);

/** @brief Bind a caller-owned theme and resolve it for the current tree.
 * After changing object classes, tree membership, or theme rules, call
 * ::lh_ui_scene_sync_styles before painting to refresh resolved styles.
 */
void
lh_ui_scene_set_theme(lh_ui_scene_t *self, const lh_ui_theme_t *theme);

/**
 * @brief Set focus, or clear it by passing ::lh_null.
 * @return ::lh_bool_true if focus was changed or cleared; false if the object is
 *         not focusable, not eligible, or not in this scene.
 */
lh_bool_t
lh_ui_scene_try_set_focus(lh_ui_scene_t *self, lh_ui_object_t *object);

/** @brief Restrict focus to a visible, enabled @p scope and its descendants;
 * ::lh_null clears the restriction. */
lh_bool_t
lh_ui_scene_try_set_focus_scope(lh_ui_scene_t *self, lh_ui_object_t *scope);

/**
 * @brief Move the focus to the next or the previous eligible object.
 *
 * The traversal wraps at the ends of the tree and stops at the focus scope.
 *
 * @param self    Not ::lh_null.
 * @param direction One of the semantic directional input bits.
 * @return ::lh_bool_true when the focus moved; ::lh_bool_false when no object is
 * eligible.
 */
lh_bool_t
lh_ui_scene_try_traverse_focus(lh_ui_scene_t *self, lh_bool_t forward);

/**
 * @brief Paint the visible objects that intersect a region.
 *
 * The painter and the region are borrowed; the function draws into the given
 * region and does not own anything.
 *
 * @param self     Not ::lh_null.
 * @param painter  The painter to draw with; not ::lh_null.
 * @param viewport The bounds of the scene; not ::lh_null.
 * @param region   The part of the scene to paint; not ::lh_null.
 */
void
lh_ui_scene_paint_region(const lh_ui_scene_t *self, lh_ui_painter_t *painter,
                         const lh_math_rect_t *viewport, const lh_math_rect_t *region);

/**
 * @brief Detach a child while clearing scene references into its subtree.
 *
 * Active pointers whose target or capture lies in the subtree receive cancel
 * before it is detached. Focus, focus scope, and hover are cleared as needed.
 * Keep all subtree objects alive until this function returns.
 *
 * @return ::lh_bool_true when @p child was detached from a parent in this scene.
 */
lh_bool_t
lh_ui_scene_try_remove_child(lh_ui_scene_t *self, lh_ui_object_t *parent, lh_ui_object_t *child);

/**
 * @brief Focus the next eligible object in depth-first insertion order,
 * wrapping at the end.
 *
 * @param self Not ::lh_null.
 * @return ::lh_bool_true when the focus moved; ::lh_bool_false when no object is
 * eligible.
 */
lh_bool_t
lh_ui_scene_try_focus_next(lh_ui_scene_t *self);

/**
 * @brief Focus the previous eligible object in reverse depth-first order,
 * wrapping at the start.
 *
 * @param self Not ::lh_null.
 * @return ::lh_bool_true when the focus moved; ::lh_bool_false when no object is
 * eligible.
 */
lh_bool_t
lh_ui_scene_try_focus_previous(lh_ui_scene_t *self);

/**
 * @brief Paint visible objects in tree order, clipping to ancestors and @p
 * viewport. Paint callbacks use the scene's current layout. Apply geometry and
 * tree changes before or after painting.
 */
void
lh_ui_scene_paint(const lh_ui_scene_t *self, lh_ui_painter_t *painter,
                  const lh_math_rect_t *viewport);

/** @brief Repaint objects intersecting retained damage, preserving tree draw
 * order.
 *
 * Each dirty region is clipped to @p viewport and replayed through the visible
 * tree independently, preserving backend composition order. The caller must
 * arrange for a background/root object to repaint pixels exposed by removals or
 * moves, and clear the journal after this call when the frame is committed.
 * An empty journal performs no traversal. Call ::lh_ui_scene_sync_styles before
 * painting when shared styles may have changed.
 */
void
lh_ui_scene_paint_damage(const lh_ui_scene_t *self, lh_ui_painter_t *painter,
                         const lh_math_rect_t *viewport, const lh_ui_damage_t *damage);

/** @brief Move focus to the nearest eligible visible or scroll-revealable
 * object. */
lh_bool_t
lh_ui_scene_try_focus_direction(lh_ui_scene_t *self, lh_ui_scene_direction_t direction);

/** @brief Send a valid Unicode scalar to the focused object's handler.
 * @return ::lh_bool_true when that handler consumes it; otherwise ::lh_bool_false.
 */
lh_bool_t
lh_ui_scene_try_text_input(lh_ui_scene_t *self, lh_u32_t codepoint);

/** @brief Send a text editing command to the focused object's handler. */
lh_bool_t
lh_ui_scene_try_text_action(lh_ui_scene_t *self, lh_u8_t action);

/** @brief Process semantic actions and return actions left to application
 * policy. Directional held actions repeat after a short initial delay. Any text
 * codepoint in @p input is sent to the focused object before key actions.
 */
lh_u8_t
lh_ui_scene_update(lh_ui_scene_t *self, const lh_ui_input_t *input);

/** @brief Dispatch one normalized mouse/touch event in scene pixel coordinates.
 *
 * The scene tracks up to ::LH_UI_SCENE_POINTER_CAPACITY pointers independently.
 * Each pointer is captured from down through up/cancel. Activation is delivered
 * only when release occurs over that pointer's original eligible object.
 *
 * @param self  Not ::lh_null.
 * @param pointer_id Identifier of the pointer; the scene tracks a few at once.
 * @param action What the pointer did.
 * @param x      Pointer position in scene pixels.
 * @param y      Pointer position in scene pixels.
 * @return ::lh_bool_true when an object took the event; ::lh_bool_false when nothing was
 *         under the pointer or no object handled it.
 */
lh_bool_t
lh_ui_scene_try_pointer_event(lh_ui_scene_t *self, lh_u8_t pointer_id,
                              lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y);

/** @brief Run dirty layout callbacks in parent-first order; clean trees are
 * skipped. */
void
lh_ui_scene_layout(lh_ui_scene_t *self);

/**
 * @brief Whether an object and all its ancestors are visible and enabled.
 *
 * @param object The object to check; may be ::lh_null.
 * @return ::lh_bool_true when the whole chain is visible and enabled.
 */
lh_bool_t
lh_ui_scene_is_enabled_chain(const lh_ui_object_t *object);

/**
 * @brief The object under a point of the scene.
 *
 * The topmost visible object wins. An object that cannot take the focus is
 * returned when it has an activate or a pointer handler.
 *
 * @param self Not ::lh_null.
 * @param x    Pointer position in scene pixels.
 * @param y    Pointer position in scene pixels.
 * @return The object under the point, or ::lh_null when there is none.
 */
const lh_ui_object_t *
lh_ui_scene_hit_test(const lh_ui_scene_t *self, lh_s16_t x, lh_s16_t y);

/**
 * @brief Activate an object, when it and its ancestors are visible and enabled.
 *
 * @param object The object to activate; not ::lh_null.
 */
void
lh_ui_scene_activate_object(lh_ui_object_t *object);

/**
 * @brief Offer a pointer event to the object under the pointer and to its
 * ancestors.
 *
 * @param self       Not ::lh_null.
 * @param target     The object under the pointer; not ::lh_null.
 * @param pointer_id Identifier of the pointer.
 * @param action     What the pointer did.
 * @param x          Pointer position in scene pixels.
 * @param y          Pointer position in scene pixels.
 * @return The object that took the event, or ::lh_null when nobody took it.
 */
lh_ui_object_t *
lh_ui_scene_try_dispatch_pointer_bubble(lh_ui_scene_t *self, lh_ui_object_t *target,
                                        lh_u8_t pointer_id, lh_ui_pointer_action_t action,
                                        lh_s16_t x, lh_s16_t y);

/**
 * @brief Offer a pointer event to the ancestors of an object.
 *
 * @param self       Not ::lh_null.
 * @param start      The first object to ask; may be ::lh_null.
 * @param target     The object under the pointer; not ::lh_null.
 * @param pointer_id Identifier of the pointer.
 * @param action     What the pointer did.
 * @param x          Pointer position in scene pixels.
 * @param y          Pointer position in scene pixels.
 * @return The object that took the event, or ::lh_null when nobody took it.
 */
lh_ui_object_t *
lh_ui_scene_try_dispatch_pointer_interceptors(lh_ui_scene_t *self, lh_ui_object_t *start,
                                              lh_ui_object_t *target, lh_u8_t pointer_id,
                                              lh_ui_pointer_action_t action, lh_s16_t x,
                                              lh_s16_t y);

/**
 * @brief The slot that tracks a pointer of the scene.
 *
 * @param self       Not ::lh_null.
 * @param pointer_id Identifier of the pointer.
 * @return The slot index, or ::LH_UI_SCENE_POINTER_CAPACITY when the pointer
 *         is not tracked.
 */
lh_u8_t
lh_ui_scene_get_pointer_slot(const lh_ui_scene_t *self, lh_u8_t pointer_id);

/**
 * @brief An unused slot of the scene.
 *
 * @param self Not ::lh_null.
 * @return The slot index, or ::LH_UI_SCENE_POINTER_CAPACITY when every slot is
 *         taken.
 */
lh_u8_t
lh_ui_scene_find_free_pointer_slot(const lh_ui_scene_t *self);

/**
 * @brief Move the focus by a direction, asking the scope first.
 *
 * The focused object and its ancestors receive the direction first; when
 * none handles it, the scene traverses its tree or spatial layout.
 *
 * @param self    Not ::lh_null.
 * @param direction One semantic directional input bit.
 * @return ::lh_bool_true when a local handler consumed it or focus moved.
 */
lh_bool_t
lh_ui_scene_try_move_focus(lh_ui_scene_t *self, lh_u8_t direction);

/**
 * @brief Make @p target the object pointer @p pointer_id hovers: the one before it and
 *        @p target are invalidated when they change.
 * @param self       The scene.
 * @param pointer_id The pointer.
 * @param target     The object under it, or ::lh_null.
 */
void
lh_ui_scene_change_hovered(lh_ui_scene_t *self, lh_u8_t pointer_id, lh_ui_object_t *target);

/**
 * @brief Forget the hovered object when pointer @p pointer_id is the one hovering, and
 *        invalidate it.
 * @param self       The scene.
 * @param pointer_id The pointer that left.
 */
void
lh_ui_scene_clear_hovered(lh_ui_scene_t *self, lh_u8_t pointer_id);

/**
 * @brief Mark pointer slot @p slot pressed or released, and invalidate its target when
 *        the object's pressed look changes with it.
 * @param self    The scene.
 * @param slot    A pointer slot, below ::LH_UI_SCENE_POINTER_CAPACITY.
 * @param pressed The new state.
 */
void
lh_ui_scene_change_pointer_pressed(lh_ui_scene_t *self, lh_u8_t slot, lh_bool_t pressed);

/**
 * @brief Hand a cancel action to the cancel slots from the focused object (or the focus
 *        scope, or the root) up to the focus scope, until one takes it.
 * @param self The scene.
 * @return ::lh_bool_true when a slot took it.
 */
lh_bool_t
lh_ui_scene_try_cancel_scope(lh_ui_scene_t *self);

LH_COMPILER_EXTERN_C_END

#endif
