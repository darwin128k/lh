/**
 * @file frame.h
 * @brief Zero-allocation UI frame runner: ::lh_ui_frame_t.
 *
 * Ties together the OS-free UI tree (::lh_ui_widget_t), damage tracking
 * (::lh_draw_damage_t), scratch display-list memory (::lh_memory_arena_t),
 * and the draw backend (::lh_draw_backend_t) into a deterministic
 * `arrange` -> `try_handle` -> `try_render` loop with zero heap allocations.
 */

#ifndef LH_UI_FRAME_H
#define LH_UI_FRAME_H

#include <lh/core/draw/backend.h>
#include <lh/core/draw/damage.h>
#include <lh/core/memory/arena.h>
#include <lh/ui/frame/fields.h>
#include <lh/ui/widget.h>

/** @copybrief lh_ui_frame */
typedef struct lh_ui_frame lh_ui_frame_t;

/**
 * @struct lh_ui_frame
 * @brief Non-owning frame coordinator over root widget, arena, damage, and backend.
 */
struct lh_ui_frame
{
    /** Members: ::lh_ui_frame_fields. */
    lh_ui_frame_fields(lh_ui_widget_t, lh_memory_arena_t, lh_memory_allocator_t, lh_draw_damage_t,
                       lh_draw_backend_t, lh_draw_mask_t, lh_ptr, lh_u32_t, lh_usize_t);
};

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Non-owning root widget of @p self. */
lh_ui_widget_t *
lh_ui_frame_get_root(const lh_ui_frame_t *self);

/** @brief Replace the root widget of @p self. */
lh_void
lh_ui_frame_set_root(lh_ui_frame_t *self, lh_ui_widget_t *root);

/** @brief Background clear colour (`0xRRGGBBAA`, `0` disables clearing). */
lh_u32_t
lh_ui_frame_get_clear_color(const lh_ui_frame_t *self);

/** @brief Set background clear colour (`0xRRGGBBAA`, `0` disables clearing). */
lh_void
lh_ui_frame_set_clear_color(lh_ui_frame_t *self, lh_u32_t color);

/** @brief Optional glyph/coverage mask table used by `blit_mask` commands. */
lh_void
lh_ui_frame_set_masks(lh_ui_frame_t *self, const lh_draw_mask_t *masks, lh_usize_t mask_count);

/** @brief Size in bytes of the display list recorded in the last rendered frame. */
lh_usize_t
lh_ui_frame_get_last_list_bytes(const lh_ui_frame_t *self);

/**
 * @brief Initialize @p self over caller-owned @p root, @p arena, @p damage,
 *        @p backend, and @p backend_context.
 */
lh_void
lh_ui_frame_init(lh_ui_frame_t *self, lh_ui_widget_t *root, lh_memory_arena_t *arena,
                 lh_draw_damage_t *damage, const lh_draw_backend_t *backend,
                 lh_ptr backend_context);

/** @brief Mark the entire frame bounds as damaged. */
lh_void
lh_ui_frame_invalidate_all(lh_ui_frame_t *self);

/** @brief Add @p rect to the damage journal. */
lh_void
lh_ui_frame_invalidate(lh_ui_frame_t *self, const lh_math_rect_t *rect);

/**
 * @brief Resize frame bounds to @p bounds, arrange @p root, and mark the whole
 *        frame damaged.
 */
lh_void
lh_ui_frame_arrange(lh_ui_frame_t *self, const lh_math_rect_t *bounds);

/**
 * @brief Route @p event to @p root; when the root reports a visual change,
 *        record its bounds in the damage journal and return ::lh_bool_true.
 */
lh_bool_t
lh_ui_frame_try_handle(lh_ui_frame_t *self, const lh_input_event_t *event);

/**
 * @brief Replay damaged regions into the backend using @p arena with zero heap
 *        allocations.
 *
 * @return ::lh_bool_false when the damage journal is empty (nothing drawn) or
 *         when recording/playback fails; ::lh_bool_true when a frame was played
 *         and the damage journal was cleared.
 */
lh_bool_t
lh_ui_frame_try_render(lh_ui_frame_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_FRAME_H */
