/**
 * @file animation.h
 * @brief Caller-owned scalar animation, driven by the application's clock.
 *
 * The application supplies a monotonic 32-bit tick to start and update. One
 * tick may be a frame, millisecond, or another application-defined unit.
 * Durations are limited to 65535 ticks. No clock, scheduler, or heap is used.
 * Level-one accessors expose raw track storage; prefer try_start and stop to
 * keep the track fields coherent.
 */

#ifndef LH_UI_ANIMATION_H
#define LH_UI_ANIMATION_H

#include <lh/core/bool.h>
#include <lh/ui/animation/easing.h>
#include <lh/ui/animation/fields.h>
#include <lh/ui/animation/value_changed/cb.h>

typedef struct lh_ui_animation lh_ui_animation_t;

struct lh_ui_animation
{
    lh_ui_animation_fields(lh_ui_animation_value_changed_cb, void *, lh_u32_t, lh_u16_t,
                           lh_ui_animation_easing_t, lh_bool_t);
};

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Callback invoked when the stored value changes. */
lh_ui_animation_value_changed_cb
lh_ui_animation_get_value_changed(const lh_ui_animation_t *self);

/** @brief Replace the value callback without changing the current track. */
void
lh_ui_animation_set_value_changed(lh_ui_animation_t *self,
                                  lh_ui_animation_value_changed_cb callback);

/** @brief Read the borrowed callback context. */
const void *
lh_ui_animation_get_context(const lh_ui_animation_t *self);

/** @brief Read the borrowed callback context for a mutable callback. */
void *
lh_ui_animation_get_context_mut(lh_ui_animation_t *self);

/** @brief Replace the borrowed callback context. */
void
lh_ui_animation_set_context(lh_ui_animation_t *self, void *context);

/** @brief Read the track's start tick. */
lh_u32_t
lh_ui_animation_get_started_at(const lh_ui_animation_t *self);

/** @brief Set the track's start tick without changing other track fields. */
void
lh_ui_animation_set_started_at(lh_ui_animation_t *self, lh_u32_t started_at);

/** @brief Read the track's starting value. */
lh_u16_t
lh_ui_animation_get_from(const lh_ui_animation_t *self);

/** @brief Set the track's starting value. */
void
lh_ui_animation_set_from(lh_ui_animation_t *self, lh_u16_t from);

/** @brief Read the track's target value. */
lh_u16_t
lh_ui_animation_get_to(const lh_ui_animation_t *self);

/** @brief Set the track's target value. */
void
lh_ui_animation_set_to(lh_ui_animation_t *self, lh_u16_t to);

/** @brief The most recently computed scalar value. */
lh_u16_t
lh_ui_animation_get_value(const lh_ui_animation_t *self);

/** @brief Set the stored scalar value without invoking the callback. */
void
lh_ui_animation_set_value(lh_ui_animation_t *self, lh_u16_t value);

/** @brief Read the track duration in application ticks. */
lh_u16_t
lh_ui_animation_get_duration(const lh_ui_animation_t *self);

/** @brief Set the track duration in application ticks. */
void
lh_ui_animation_set_duration(lh_ui_animation_t *self, lh_u16_t duration);

/** @brief Read the track's easing curve. */
lh_ui_animation_easing_t
lh_ui_animation_get_easing(const lh_ui_animation_t *self);

/** @brief Set the easing curve without validating the track. */
void
lh_ui_animation_set_easing(lh_ui_animation_t *self, lh_ui_animation_easing_t easing);

/** @brief Whether updates can still change this animation. */
lh_bool_t
lh_ui_animation_is_running(const lh_ui_animation_t *self);

/** @brief Set the running flag without changing the rest of the track. */
void
lh_ui_animation_set_running(lh_ui_animation_t *self, lh_bool_t running);

/** @brief Initialize an inactive animation at value zero. */
void
lh_ui_animation_init(lh_ui_animation_t *self);

/** @brief Stop without calling the value callback; retain the current value. */
void
lh_ui_animation_stop(lh_ui_animation_t *self);

/**
 * @brief Start or replace a scalar animation.
 *
 * For a nonzero duration, the callback immediately receives @p from, then
 * receives changed values as time advances. A zero duration applies @p to
 * immediately. Invalid easing values leave the animation unchanged.
 *
 * @return ::lh_bool_true when the request was accepted.
 */
lh_bool_t
lh_ui_animation_try_start(lh_ui_animation_t *self, lh_u16_t from, lh_u16_t to, lh_u16_t duration,
                          lh_u32_t now, lh_ui_animation_easing_t easing,
                          lh_ui_animation_value_changed_cb changed, void *context);

/**
 * @brief Advance using the same monotonic tick domain passed to start.
 * @return ::lh_bool_true while the animation remains active after this update.
 */
lh_bool_t
lh_ui_animation_update(lh_ui_animation_t *self, lh_u32_t now);

LH_COMPILER_EXTERN_C_END

#endif
