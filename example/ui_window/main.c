#include <lh/core/memory/allocator/initializer.h>
#include <lh/core/runtime/allocator.h>
#include <lh/core/draw/machine.h>
#include <lh/core/draw/target/backend.h>
#include <lh/os/app.h>
#include <lh/os/app/backend/system.h>
#include <lh/os/window/backend/system.h>
#include <lh/ui/scene.h>

#include <stdio.h>
#include <stdlib.h>

#define LH_UI_WINDOW_WIDTH 480U
#define LH_UI_WINDOW_HEIGHT 320U

typedef struct ui_window_state ui_window_state_t;

struct ui_window_state
{
    lh_os_app_t *app;
    lh_os_window_t *window;
    lh_ui_scene_t scene;
    lh_ui_button_t buttons[3];
    lh_ui_button_t *button_ptrs[3];
    lh_input_recognizer_t recognizer;
    lh_array_t list;
    lh_draw_canvas_t canvas;
    lh_draw_target_t target;
    lh_draw_backend_t backend;
    lh_draw_machine_t machine;
    lh_os_window_surface_t surface;
    lh_byte_t *pixels;
    lh_u32_t frames;
    lh_u32_t frame_limit;
    lh_u32_t activations;
    const char *dump_path;
};

lh_math_rect_t
ui_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t width, lh_math_scalar_t height)
{
    lh_math_rect_t result;
    lh_math_rect_init(&result, x, y, width, height);
    return result;
}

lh_void
ui_activate(lh_ui_button_t *button, lh_u32_t count, lh_ptr context)
{
    ui_window_state_t *state = (ui_window_state_t *)context;
    (void)button;
    (void)count;
    state->activations++;
    printf("lh ui: button activated (%u)\n", state->activations);
}

lh_void
ui_paint(ui_window_state_t *state)
{
    lh_math_rect_t background = ui_rect(0, 0, LH_UI_WINDOW_WIDTH, LH_UI_WINDOW_HEIGHT);
    lh_array_clear(&state->list);
    lh_draw_canvas_init(&state->canvas, &state->list);
    lh_draw_canvas_begin_chunk(&state->canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_fill_rect(&state->canvas, &background, 0x101820FFU);
    lh_draw_canvas_end_chunk(&state->canvas);
    lh_ui_scene_paint(&state->scene, &state->canvas);
    lh_draw_machine_play(&state->machine, (const lh_byte_t *)lh_array_get_begin(&state->list),
                         lh_array_get_size(&state->list), &background);
    if (state->window != lh_null)
    {
        lh_os_window_present(state->window, &state->surface, lh_null);
    }
}

lh_void
ui_write_ppm(ui_window_state_t *state)
{
    FILE *file;
    const lh_byte_t *row;
    if (state->dump_path == lh_null)
    {
        return;
    }
    file = fopen(state->dump_path, "wb");
    if (file == lh_null)
    {
        return;
    }
    fprintf(file, "P6\n%u %u\n255\n", LH_UI_WINDOW_WIDTH, LH_UI_WINDOW_HEIGHT);
    for (lh_u32_t y = 0U; y < LH_UI_WINDOW_HEIGHT; ++y)
    {
        row = state->pixels + y * LH_UI_WINDOW_WIDTH * 4U;
        for (lh_u32_t x = 0U; x < LH_UI_WINDOW_WIDTH; ++x)
        {
            fwrite(row + x * 4U, 1U, 3U, file);
        }
    }
    fclose(file);
}

lh_void
ui_on_input(lh_self_ptr context, const lh_input_event_ptr event)
{
    ui_window_state_t *state = (ui_window_state_t *)context;
    lh_math_rect_t damage;
    if (lh_ui_scene_try_handle(&state->scene, event, &damage))
    {
        ui_paint(state);
    }
}

lh_void
ui_on_tick(lh_os_window_t *window, lh_ptr context)
{
    ui_window_state_t *state = (ui_window_state_t *)context;
    (void)window;
    ui_paint(state);
    state->frames++;
    if (state->frame_limit != 0U && state->frames >= state->frame_limit)
    {
        ui_write_ppm(state);
        lh_os_app_quit(state->app);
    }
}

lh_void
ui_on_close(lh_os_window_t *window, lh_os_window_close_reason_t reason, lh_ptr context)
{
    (void)window;
    (void)reason;
    lh_os_app_quit(((ui_window_state_t *)context)->app);
}

lh_void
ui_init(ui_window_state_t *state, lh_os_app_t *app, lh_os_window_t *window)
{
    lh_math_rect_t rect;
    state->app = app;
    state->window = window;
    rect = ui_rect(24, 120, 128, 64);
    lh_ui_button_init(&state->buttons[0], &rect, 0x3A6EA5FFU, 0x4A7EB5FFU, 0x2E5F8AFFU);
    rect = ui_rect(176, 120, 128, 64);
    lh_ui_button_init(&state->buttons[1], &rect, 0x3A6EA5FFU, 0x4A7EB5FFU, 0x2E5F8AFFU);
    rect = ui_rect(328, 120, 128, 64);
    lh_ui_button_init(&state->buttons[2], &rect, 0x3A6EA5FFU, 0x4A7EB5FFU, 0x2E5F8AFFU);
    for (lh_u32_t i = 0U; i < 3U; ++i)
    {
        state->button_ptrs[i] = &state->buttons[i];
        lh_ui_button_set_activate(state->button_ptrs[i], ui_activate, state);
    }
    lh_ui_scene_init(&state->scene, state->button_ptrs, 3U);
    lh_input_recognizer_init(&state->recognizer, lh_null);
    lh_array_init(&state->list, 1U);
    state->pixels = (lh_byte_t *)malloc(LH_UI_WINDOW_WIDTH * LH_UI_WINDOW_HEIGHT * 4U);
    lh_draw_target_init(&state->target, state->pixels, LH_UI_WINDOW_WIDTH, LH_UI_WINDOW_HEIGHT,
                        LH_UI_WINDOW_WIDTH * 4U);
    lh_draw_target_backend_init(&state->backend);
    lh_draw_machine_init(&state->machine, &state->backend, &state->target);
    lh_os_window_surface_init(&state->surface, state->pixels, LH_UI_WINDOW_WIDTH,
                              LH_UI_WINDOW_HEIGHT, LH_UI_WINDOW_WIDTH * 4U);
    lh_draw_canvas_init(&state->canvas, &state->list);
}

static lh_ptr
ui_window_alloc(lh_self_ptr self, lh_usize_t size)
{
    (void)self;
    return malloc(size);
}

static lh_void
ui_window_dealloc(lh_self_ptr self, lh_ptr ptr)
{
    (void)self;
    free(ptr);
}

static lh_ptr
ui_window_realloc(lh_self_ptr self, lh_ptr ptr, lh_usize_t old_size, lh_usize_t new_size)
{
    (void)self;
    (void)old_size;
    return realloc(ptr, new_size);
}

static const lh_memory_allocator_t ui_window_allocator =
    lh_memory_allocator_initializer_with_realloc(ui_window_alloc, ui_window_dealloc,
                                                 ui_window_realloc);

int
main(void)
{
    lh_os_app_t app;
    lh_memory_allocator_assign(lh_runtime_allocator_get_mut(), &ui_window_allocator);
    lh_os_window_t window;
    lh_os_app_backend_t app_backend;
    lh_os_window_backend_t window_backend;
    ui_window_state_t state = {0};
    const char *frames = getenv("LH_UI_WINDOW_FRAMES");
    state.frame_limit = frames == lh_null ? 0U : (lh_u32_t)strtoul(frames, lh_null, 10);
    state.dump_path = getenv("LH_UI_WINDOW_DUMP");
    if (state.frame_limit != 0U)
    {
        state.app = lh_null;
        state.window = lh_null;
        ui_init(&state, lh_null, lh_null);
        for (lh_u32_t i = 0U; i < state.frame_limit; ++i)
        {
            ui_paint(&state);
        }
        ui_write_ppm(&state);
        lh_array_deinit(&state.list);
        free(state.pixels);
        return 0;
    }
    lh_os_app_backend_system_init(&app_backend);
    lh_os_window_backend_system_init(&window_backend);
    lh_os_app_init(&app);
    lh_os_app_install_backend(&app, &app_backend, lh_null);
    lh_os_app_install_window_backend(&app, &window_backend, lh_null);
    lh_os_window_init(&window);
    ui_init(&state, &app, &window);
    if (state.frame_limit != 0U)
    {
        state.window = lh_null;
        for (lh_u32_t i = 0U; i < state.frame_limit; ++i)
        {
            ui_paint(&state);
        }
        ui_write_ppm(&state);
        lh_array_deinit(&state.list);
        free(state.pixels);
        return 0;
    }
    lh_os_window_set_on_input(&window, ui_on_input, &state);
    lh_os_window_set_recognizer(&window, &state.recognizer);
    lh_os_window_set_on_tick(&window, ui_on_tick, &state, 16U);
    lh_os_window_set_on_close(&window, ui_on_close, &state);
    if (!lh_os_window_open(&app, &window, "lh ui", LH_UI_WINDOW_WIDTH, LH_UI_WINDOW_HEIGHT))
    {
        return 1;
    }
    lh_os_app_run(&app);
    lh_os_window_deinit(&window);
    lh_os_app_deinit(&app);
    lh_array_deinit(&state.list);
    free(state.pixels);
    return 0;
}
