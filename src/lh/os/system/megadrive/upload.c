/**
 * @file upload.c
 * @brief An upload to the Mega Drive's video RAM by DMA in vertical blank.
 */

#include <lh/os/system/megadrive/upload.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/size/limits.h>
#include <lh/core/util/interval.h>
#include <lh/os/system/megadrive/frame.h>
#include <lh/os/system/megadrive/vdp.h>

lh_usize_t
lh_os_system_megadrive_upload_get_budget(const lh_os_system_megadrive_upload_t *self)
{
    lh_assert_runtime_ref(self);
    return self->budget;
}

lh_void
lh_os_system_megadrive_upload_set_budget(lh_os_system_megadrive_upload_t *self, lh_usize_t budget)
{
    lh_assert_runtime_ref(self);
    self->budget = budget;
}

lh_usize_t
lh_os_system_megadrive_upload_get_used(const lh_os_system_megadrive_upload_t *self)
{
    lh_assert_runtime_ref(self);
    return self->used;
}

lh_void
lh_os_system_megadrive_upload_set_used(lh_os_system_megadrive_upload_t *self, lh_usize_t used)
{
    lh_assert_runtime_ref(self);
    self->used = used;
}

lh_u32_t
lh_os_system_megadrive_upload_get_blank(const lh_os_system_megadrive_upload_t *self)
{
    lh_assert_runtime_ref(self);
    return self->blank;
}

lh_void
lh_os_system_megadrive_upload_set_blank(lh_os_system_megadrive_upload_t *self, lh_u32_t blank)
{
    lh_assert_runtime_ref(self);
    self->blank = blank;
}

lh_void
lh_os_system_megadrive_upload_init(lh_os_system_megadrive_upload_t *self, lh_usize_t budget)
{
    lh_os_system_megadrive_upload_set_budget(self, budget);
    lh_os_system_megadrive_upload_set_used(self, 0U);
    lh_os_system_megadrive_upload_set_blank(self, LH_OS_SYSTEM_MEGADRIVE_UPLOAD_BLANK_NONE);
}

lh_usize_t
lh_os_system_megadrive_upload_get_blank_run(const lh_os_system_megadrive_upload_t *self)
{
    const lh_usize_t lines =
        lh_cast_static(lh_usize_t, lh_os_system_megadrive_upload_get_lines_left(0U));
    const lh_usize_t budget = lh_os_system_megadrive_upload_get_budget(self);
    /* The product is asked with the lines as the multiplier: the overflow
       check divides by its second operand, and 33 lines are a constant where
       the budget is not — a software division on the 68000. */
    if (lh_interval_closed_is_mul_overflow(budget, lines, 0, LH_USIZE_T_MAX))
    {
        return 0U;
    }
    return lh_math_div(lh_math_mul(lines, budget), LH_OS_SYSTEM_MEGADRIVE_VDP_VBLANK_LINES);
}

lh_usize_t
lh_os_system_megadrive_upload_get_part(const lh_os_system_megadrive_upload_t *self,
                                       lh_usize_t bytes)
{
    return lh_math_min(bytes, lh_os_system_megadrive_upload_get_blank_run(self));
}

lh_bool_t
lh_os_system_megadrive_upload_has_room(const lh_os_system_megadrive_upload_t *self,
                                       lh_usize_t bytes)
{
    const lh_usize_t budget = lh_os_system_megadrive_upload_get_budget(self);
    const lh_usize_t used = lh_os_system_megadrive_upload_get_used(self);
    return lh_math_le(used, budget) && lh_math_le(bytes, budget - used);
}

lh_u32_t
lh_os_system_megadrive_upload_get_lines_left(lh_u32_t phase)
{
    const lh_u32_t kept = LH_OS_SYSTEM_MEGADRIVE_UPLOAD_LINES_MARGIN;
    const lh_u32_t lines = LH_OS_SYSTEM_MEGADRIVE_VDP_VBLANK_LINES;
    if (lh_math_ge(phase, lines - kept))
    {
        return 0U;
    }
    return lines - kept - phase;
}

lh_bool_t
lh_os_system_megadrive_upload_has_room_in_lines(const lh_os_system_megadrive_upload_t *self,
                                                lh_usize_t bytes, lh_u32_t lines_left)
{
    const lh_usize_t budget = lh_os_system_megadrive_upload_get_budget(self);
    const lh_usize_t lines = lh_cast_static(lh_usize_t, lines_left);
    if (lh_interval_closed_is_mul_overflow(bytes, LH_OS_SYSTEM_MEGADRIVE_VDP_VBLANK_LINES, 0,
                                           LH_USIZE_T_MAX) ||
        lh_interval_closed_is_mul_overflow(lines, budget, 0, LH_USIZE_T_MAX))
    {
        return lh_bool_false;
    }
    return lh_math_le(lh_math_mul(bytes, LH_OS_SYSTEM_MEGADRIVE_VDP_VBLANK_LINES),
                      lh_math_mul(lines, budget));
}

lh_bool_t
lh_os_system_megadrive_upload_try_get_latest_phase(const lh_os_system_megadrive_upload_t *self,
                                                   lh_usize_t bytes, lh_u32_t *out)
{
    for (lh_u32_t phase = LH_OS_SYSTEM_MEGADRIVE_VDP_VBLANK_LINES; phase > 0U; --phase)
    {
        const lh_u32_t lines_left = lh_os_system_megadrive_upload_get_lines_left(phase - 1U);
        if (lh_os_system_megadrive_upload_has_room_in_lines(self, bytes, lines_left))
        {
            *out = phase - 1U;
            return lh_bool_true;
        }
    }
    return lh_bool_false;
}

lh_u32_t
lh_os_system_megadrive_upload_get_latest_phase(const lh_os_system_megadrive_upload_t *self,
                                               lh_usize_t bytes)
{
    lh_u32_t phase = 0U;
    lh_runtime_check_ifn(lh_os_system_megadrive_upload_try_get_latest_phase(self, bytes, &phase),
                         lh_runtime_error_code_out_of_range,
                         "the run does not fit in what is left of a vertical blank");
    return phase;
}

lh_void
lh_os_system_megadrive_upload_reserve(lh_os_system_megadrive_upload_t *self, lh_usize_t bytes)
{
    /* A blank the upload waits for takes the run at its first line, so the run
       has to fit in what a blank has left there. */
    lh_runtime_check_ifn(lh_math_le(bytes, lh_os_system_megadrive_upload_get_blank_run(self)),
                         lh_runtime_error_code_out_of_range,
                         "the run does not fit in what is left of a vertical blank");

    /* The blank the upload waits for when it does not send at once. */
    lh_u32_t next = 0U;
    if (lh_os_system_megadrive_vdp_is_beam_in_vblank(lh_os_system_megadrive_vdp_get_hv_counter()))
    {
        /* The counter is a blank's identity only once the blank has run long
           enough for the interrupt to have kept it. */
        lh_os_system_megadrive_vdp_wait_vblank_phase(LH_OS_SYSTEM_MEGADRIVE_FRAME_SETTLED_PHASE);
        const lh_u32_t blank = lh_os_system_megadrive_frame_get_count();
        if (lh_math_ne(blank, lh_os_system_megadrive_upload_get_blank(self)))
        {
            lh_os_system_megadrive_upload_set_used(self, 0U);
            lh_os_system_megadrive_upload_set_blank(self, blank);
        }
        const lh_u32_t lines_left = lh_os_system_megadrive_upload_get_lines_left(
            lh_os_system_megadrive_vdp_get_vblank_phase(
                lh_os_system_megadrive_vdp_get_hv_counter()));
        if (lh_os_system_megadrive_upload_has_room(self, bytes) &&
            lh_os_system_megadrive_upload_has_room_in_lines(self, bytes, lines_left))
        {
            lh_os_system_megadrive_upload_set_used(
                self, lh_os_system_megadrive_upload_get_used(self) + bytes);
            return;
        }
        next = blank + 1U;
    }
    else
    {
        /* In the active display the counter is the frame the beam is in, and
           the next blank starts the next one. */
        next = lh_os_system_megadrive_frame_get_count() + 1U;
    }
    lh_os_system_megadrive_vdp_wait_vblank_start();
    lh_os_system_megadrive_upload_set_blank(self, next);
    lh_os_system_megadrive_upload_set_used(self, bytes);
}

lh_void
lh_os_system_megadrive_upload_send(lh_os_system_megadrive_upload_t *self, const lh_byte_t *source,
                                   lh_usize_t address, lh_usize_t bytes)
{
    while (lh_math_is_positive(bytes))
    {
        const lh_usize_t part = lh_os_system_megadrive_upload_get_part(self, bytes);
        lh_os_system_megadrive_upload_reserve(self, part);
        lh_os_system_megadrive_vdp_dma_to_vram(source, lh_cast_static(lh_u16_t, address),
                                               lh_cast_static(lh_u16_t, part / 2U));
        source = lh_ptr_add_by_offset(const lh_byte_t, source, part);
        address += part;
        bytes -= part;
    }
}
