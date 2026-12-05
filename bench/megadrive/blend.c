/**
 * @file blend.c
 * @brief Mega Drive (68000) stand measuring translucent target fills:
 *        `lh_memory_set_pattern` (opaque), `lh_draw_span_blend` (translucent),
 *        pixel-by-pixel `lh_draw_color_blend_over`, and `lh_draw_machine_play`
 *        through `lh_draw_target_backend_t`.
 *
 * Uses a 110 x 96 packed-RGBA target (42,240 bytes, matching the 110 x 96
 * translucent fill benchmark measured on x86) inside Mega Drive Work RAM.
 * Results remain in volatile globals (`frames_*`, `lines_*`, `mismatches`) for
 * `blend.gdb` under BlastEm.
 */

#include <lh/core/array.h>
#include <lh/core/draw/canvas.h>
#include <lh/core/draw/color.h>
#include <lh/core/draw/machine.h>
#include <lh/core/draw/target.h>
#include <lh/core/draw/target/backend.h>
#include <lh/core/memory/heap.h>
#include <lh/os/system/megadrive/frame.h>
#include <lh/os/system/megadrive/vdp.h>

#define TARGET_WIDTH 110
#define TARGET_HEIGHT 96
#define TARGET_STRIDE (TARGET_WIDTH * LH_DRAW_COLOR_PACKED_SIZE)
#define TARGET_BYTES (TARGET_STRIDE * TARGET_HEIGHT)
#define RUNS 5
#define ARENA_BYTES 2048U

/* NTSC active display is 224 lines (0x00..0xDF) followed by vertical blank
   (0xE0..0xFF, 0x00..0x05 — 262 total lines per frame). */
#define NTSC_LINES 262U

lh_byte_t target_pixels[TARGET_BYTES];
lh_byte_t heap_buffer[ARENA_BYTES];

volatile lh_u32_t frames_opaque;
volatile lh_u32_t lines_opaque;
volatile lh_u32_t frames_translucent;
volatile lh_u32_t lines_translucent;
volatile lh_u32_t frames_pixel;
volatile lh_u32_t lines_pixel;
volatile lh_u32_t frames_machine_translucent;
volatile lh_u32_t lines_machine_translucent;
volatile lh_u32_t mismatches;

/* Mode 5, 320x224, display on and vertical blank interrupt enabled so
   lh_os_system_megadrive_frame_get_count() advances once per NTSC frame. */
const lh_u8_t vdp_registers[] = {0x04, 0x74, 0x30, 0x3C, 0x07, 0x6C, 0x00, 0x00, 0x00, 0x00,
                                 0xFF, 0x00, 0x81, 0x3F, 0x00, 0x02, 0x01, 0x00, 0x00};

lh_void
set_up_vdp(lh_void)
{
    (lh_void) lh_os_system_megadrive_vdp_get_status();
    for (lh_u8_t i = 0U; i < sizeof(vdp_registers); ++i)
    {
        lh_os_system_megadrive_vdp_set_register(i, vdp_registers[i]);
    }
    lh_os_system_megadrive_frame_enable();
}

lh_u32_t
hv_to_phase(lh_u16_t hv)
{
    /* V counter runs 0x00..0xEA (235 lines), then jumps to 0xE5..0xFF (27 lines)
       for 262 lines total. VBlank IRQ increments frame_count at V = 0xE0 (line 224),
       so measuring phase from line 224 makes (frame_count * 262 + phase) monotonic. */
    const lh_u32_t v = lh_cast_static(lh_u32_t, hv >> 8);
    const lh_u32_t linear = (v >= 0xE5U) ? (v - 0xE5U + 235U) : v;
    if (linear >= 224U)
    {
        return linear - 224U;
    }
    return linear + (NTSC_LINES - 224U);
}

lh_u32_t
wait_frame_tick(lh_void)
{
    const lh_u32_t f = lh_os_system_megadrive_frame_get_count();
    while (lh_os_system_megadrive_frame_get_count() == f)
    {
    }
    return lh_os_system_megadrive_frame_get_count();
}

lh_u32_t
elapsed_scanlines(lh_u32_t f0, lh_u16_t hv0, lh_u32_t f1, lh_u16_t hv1)
{
    const lh_u32_t t0 = f0 * NTSC_LINES + hv_to_phase(hv0);
    const lh_u32_t t1 = f1 * NTSC_LINES + hv_to_phase(hv1);
    return t1 - t0;
}

lh_void
blend_pixel_by_pixel(lh_draw_target_t *target, lh_u32_t color)
{
    const lh_math_size_t *size = lh_draw_target_get_size(target);
    const lh_math_scalar_t w = lh_math_size_get_width(size);
    const lh_math_scalar_t h = lh_math_size_get_height(size);
    for (lh_math_scalar_t y = 0; y < h; ++y)
    {
        lh_byte_t *row = lh_draw_target_get_pixel_mut(target, 0, y);
        for (lh_math_scalar_t x = 0; x < w; ++x)
        {
            const lh_u32_t dst = lh_draw_color_unpack(row);
            lh_draw_color_pack(lh_draw_color_blend_over(dst, color), row);
            row = lh_ptr_add_by_offset(lh_byte_t, row, LH_DRAW_COLOR_PACKED_SIZE);
        }
    }
}

int
main(lh_void)
{
    set_up_vdp();

    lh_draw_target_t target;
    lh_draw_target_init(&target, target_pixels, TARGET_WIDTH, TARGET_HEIGHT, TARGET_STRIDE);

    lh_math_rect_t rect;
    lh_math_rect_init(&rect, 0, 0, TARGET_WIDTH, TARGET_HEIGHT);

    const lh_u32_t bg = 0x204080FFU;
    const lh_u32_t tint = 0xC0402080U;

    /* 1. Opaque fill via lh_memory_set_pattern (ceiling on target fill). */
    lh_u32_t f0 = wait_frame_tick();
    lh_u16_t hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
    for (int i = 0; i < RUNS; ++i)
    {
        lh_draw_target_fill_rect(&target, &rect, bg);
    }
    lh_u16_t hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
    lh_u32_t f1 = lh_os_system_megadrive_frame_get_count();
    frames_opaque = f1 - f0;
    lines_opaque = elapsed_scanlines(f0, hv0, f1, hv1);

    /* 2. Translucent fill via lh_draw_span_blend. */
    f0 = wait_frame_tick();
    hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
    for (int i = 0; i < RUNS; ++i)
    {
        lh_draw_target_fill_rect(&target, &rect, tint);
    }
    hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
    f1 = lh_os_system_megadrive_frame_get_count();
    frames_translucent = f1 - f0;
    lines_translucent = elapsed_scanlines(f0, hv0, f1, hv1);

    /* Verify span blend result matches scalar pixel blend exactly. */
    const lh_u32_t span_first = lh_draw_color_unpack(target_pixels);
    lh_draw_target_fill_rect(&target, &rect, bg);
    const lh_u32_t ref_once = lh_draw_color_blend_over(bg, tint);
    lh_u32_t ref_five = bg;
    for (int i = 0; i < RUNS; ++i)
    {
        ref_five = lh_draw_color_blend_over(ref_five, tint);
    }
    (lh_void) ref_once;
    if (span_first != ref_five)
    {
        mismatches = 1U;
    }

    /* 3. Same translucent fill pixel-by-pixel via lh_draw_color_blend_over. */
    f0 = wait_frame_tick();
    hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
    for (int i = 0; i < RUNS; ++i)
    {
        blend_pixel_by_pixel(&target, tint);
    }
    hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
    f1 = lh_os_system_megadrive_frame_get_count();
    frames_pixel = f1 - f0;
    lines_pixel = elapsed_scanlines(f0, hv0, f1, hv1);

    /* 4. Translucent fill played from a display list over lh_memory_heap_t +
       lh_draw_machine_play + lh_draw_target_backend_t. */
    lh_memory_heap_t heap;
    lh_memory_heap_init(&heap, heap_buffer, sizeof(heap_buffer));
    lh_memory_allocator_t allocator;
    lh_memory_heap_init_allocator(&heap, &allocator);

    lh_array_t list;
    lh_array_init_by(&list, 1U, &allocator);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &list);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_fill_rect(&canvas, &rect, bg);
    lh_draw_canvas_fill_rect(&canvas, &rect, tint);
    lh_draw_canvas_end_chunk(&canvas);

    lh_draw_backend_t target_backend;
    lh_draw_target_backend_init(&target_backend);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &target_backend, &target);

    f0 = wait_frame_tick();
    hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
    for (int i = 0; i < RUNS; ++i)
    {
        lh_draw_machine_play(&machine, lh_array_get_begin(&list), lh_array_get_size(&list), &rect);
    }
    hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
    f1 = lh_os_system_megadrive_frame_get_count();
    frames_machine_translucent = f1 - f0;
    lines_machine_translucent = elapsed_scanlines(f0, hv0, f1, hv1);

    lh_array_deinit(&list);
    return 0;
}
