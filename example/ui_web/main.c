#include <lh/core/draw/target/backend.h>
#include <lh/core/font.h>
#include <lh/core/font/ttf.h>
#include <lh/core/key.h>
#include <lh/core/memory/std.h>
#include <lh/core/memory/allocator/initializer.h>
#include <lh/core/runtime/allocator.h>
#include <lh/core/str/ptr.h>
#include <lh/os/net.h>
#include <lh/os/rail/base.h>
#include <lh/os/web/app.h>
#include <lh/os/web/host.h>
#include <lh/rail/runtime/base.h>
#include <lh/ui/button.h>
#include <lh/ui/frame.h>
#include <lh/ui/grid.h>
#include <lh/ui/group.h>
#include <lh/ui/label.h>
#include <lh/ui/list.h>
#include <lh/ui/panel.h>
#include <lh/ui/progress.h>
#include <lh/ui/slider.h>
#include <lh/ui/textbox.h>
#include <lh/ui/toggle.h>

#include <stdio.h>
#include <stdlib.h>

#define LH_UI_WEB_WIDTH 480U
#define LH_UI_WEB_HEIGHT 320U
#define LH_UI_WEB_FRAME_CAP (128U * 1024U)

typedef struct ui_web_state ui_web_state_t;

static const lh_u8_t ui_font_5x7_rows[37][7] = {
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, /* ' ' */
    {0x70, 0x88, 0x98, 0xA8, 0xC8, 0x88, 0x70}, /* '0' */
    {0x20, 0x60, 0x20, 0x20, 0x20, 0x20, 0x70}, /* '1' */
    {0x70, 0x88, 0x08, 0x30, 0x40, 0x80, 0xF8}, /* '2' */
    {0xF8, 0x10, 0x20, 0x30, 0x08, 0x88, 0x70}, /* '3' */
    {0x10, 0x30, 0x50, 0x90, 0xF8, 0x10, 0x10}, /* '4' */
    {0xF8, 0x80, 0xF0, 0x08, 0x08, 0x88, 0x70}, /* '5' */
    {0x30, 0x40, 0x80, 0xF0, 0x88, 0x88, 0x70}, /* '6' */
    {0xF8, 0x08, 0x10, 0x20, 0x40, 0x40, 0x40}, /* '7' */
    {0x70, 0x88, 0x88, 0x70, 0x88, 0x88, 0x70}, /* '8' */
    {0x70, 0x88, 0x88, 0x78, 0x08, 0x10, 0x60}, /* '9' */
    {0x20, 0x50, 0x88, 0x88, 0xF8, 0x88, 0x88}, /* 'A' */
    {0xF0, 0x88, 0x88, 0xF0, 0x88, 0x88, 0xF0}, /* 'B' */
    {0x70, 0x88, 0x80, 0x80, 0x80, 0x88, 0x70}, /* 'C' */
    {0xE0, 0x90, 0x88, 0x88, 0x88, 0x90, 0xE0}, /* 'D' */
    {0xF8, 0x80, 0x80, 0xF0, 0x80, 0x80, 0xF8}, /* 'E' */
    {0xF8, 0x80, 0x80, 0xF0, 0x80, 0x80, 0x80}, /* 'F' */
    {0x70, 0x88, 0x80, 0xB8, 0x88, 0x88, 0x70}, /* 'G' */
    {0x88, 0x88, 0x88, 0xF8, 0x88, 0x88, 0x88}, /* 'H' */
    {0x70, 0x20, 0x20, 0x20, 0x20, 0x20, 0x70}, /* 'I' */
    {0x38, 0x10, 0x10, 0x10, 0x10, 0x90, 0x60}, /* 'J' */
    {0x88, 0x90, 0xA0, 0xC0, 0xA0, 0x90, 0x88}, /* 'K' */
    {0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0xF8}, /* 'L' */
    {0x88, 0xD8, 0xA8, 0xA8, 0x88, 0x88, 0x88}, /* 'M' */
    {0x88, 0xC8, 0xA8, 0x98, 0x88, 0x88, 0x88}, /* 'N' */
    {0x70, 0x88, 0x88, 0x88, 0x88, 0x88, 0x70}, /* 'O' */
    {0xF0, 0x88, 0x88, 0xF0, 0x80, 0x80, 0x80}, /* 'P' */
    {0x70, 0x88, 0x88, 0x88, 0xA8, 0x90, 0x68}, /* 'Q' */
    {0xF0, 0x88, 0x88, 0xF0, 0xA0, 0x90, 0x88}, /* 'R' */
    {0x70, 0x88, 0x80, 0x70, 0x08, 0x88, 0x70}, /* 'S' */
    {0xF8, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20}, /* 'T' */
    {0x88, 0x88, 0x88, 0x88, 0x88, 0x88, 0x70}, /* 'U' */
    {0x88, 0x88, 0x88, 0x88, 0x88, 0x50, 0x20}, /* 'V' */
    {0x88, 0x88, 0x88, 0xA8, 0xA8, 0xD8, 0x88}, /* 'W' */
    {0x88, 0x88, 0x50, 0x20, 0x50, 0x88, 0x88}, /* 'X' */
    {0x88, 0x88, 0x50, 0x20, 0x20, 0x20, 0x20}, /* 'Y' */
    {0xF8, 0x08, 0x10, 0x20, 0x40, 0x80, 0xF8}  /* 'Z' */
};

struct ui_web_state
{
    lh_ui_frame_t frame;
    lh_ui_widget_t root_widget;
    lh_ui_group_t group;
    lh_ui_layout_t root_layout;
    lh_ui_widget_t widgets[5];
    lh_ui_group_t header_group;
    lh_ui_layout_t header_layout;
    lh_ui_widget_t header_widgets[2];
    lh_ui_group_t btn_row_group;
    lh_ui_widget_t btn_row_widgets[4];
    lh_ui_group_t btn_grid_group;
    lh_ui_grid_t btn_grid;
    lh_ui_widget_t btn_grid_widgets[3];
    lh_ui_group_t mid_group;
    lh_ui_layout_t mid_layout;
    lh_ui_widget_t mid_widgets[2];
    lh_ui_label_t title_label;
    lh_ui_toggle_t toggle;
    lh_ui_button_t buttons[3];
    lh_ui_label_t button_labels[3];
    lh_ui_slider_t slider;
    lh_ui_progress_t progress;
    lh_ui_textbox_t textbox;
    lh_char_t text_buf[32];
    lh_ui_panel_t list_panel;
    lh_ui_widget_t list_child;
    lh_ui_list_t items_list;
    lh_str_view_t item_views[5];
    lh_font_t font;
    lh_font_range_t font_ranges[3];
    lh_font_glyph_t font_glyphs[37];
    lh_draw_mask_t font_masks[37];
    lh_byte_t font_pixels[37 * 140];
    lh_memory_arena_t font_arena;
    lh_byte_t font_arena_buf[128U * 1024U];
    lh_memory_arena_t arena;
    lh_byte_t arena_buf[4096];
    lh_draw_damage_t damage;
    lh_math_rect_t damage_rects[8];
    lh_draw_backend_t backend;
    char frame_text[LH_UI_WEB_FRAME_CAP];
    lh_usize_t frame_len;
    lh_bool_t frame_dirty;
    lh_u32_t activations;
    lh_os_web_app_t *app;
};

static const char ui_web_index_html[] =
    "<!doctype html><html><head><meta charset='utf-8'><title>LH Web Player</title>"
    "<style>body{background:#0b1016;color:#f0f4f8;font-family:monospace;display:flex;"
    "flex-direction:column;align-items:center;gap:12px;padding:24px;margin:0}"
    "canvas{border:1px solid #304050;cursor:pointer;outline:none}"
    "#info{font-size:13px;color:#9ab}</style></head><body>"
    "<canvas id='c' width='480' height='320' tabindex='0'></canvas>"
    "<div id='info'>connecting...</div>"
    "<script>"
    "const "
    "c=document.getElementById('c'),ctx=c.getContext('2d'),info=document.getElementById('info');"
    "const "
    "rgba=(u)=>'rgba('+((u>>>24)&255)+','+((u>>>16)&255)+','+((u>>>8)&255)+','+((u&255)/255)+')';"
    "const ws=new WebSocket('ws://'+location.host+'/ws');"
    "const sendSize=()=>{const w=Math.max(320,Math.min(960,window.innerWidth-48)),"
    "h=Math.max(240,Math.min(640,window.innerHeight-96));c.width=w;c.height=h;"
    "if(ws.readyState===1)ws.send('S '+w+' '+h);};"
    "ws.onopen=()=>{info.textContent='connected';sendSize();refreshState();};"
    "window.addEventListener('resize',sendSize);"
    "ws.onmessage=(ev)=>{for(const line of ev.data.split('\\n')){if(!line)continue;"
    "const p=line.split(' '),op=p[0];"
    "if(op==='R'){ctx.fillStyle=rgba(+p[5]);ctx.fillRect(+p[1],+p[2],+p[3],+p[4]);}"
    "else "
    "if(op==='O'){ctx.fillStyle=rgba(+p[6]);ctx.beginPath();ctx.roundRect(+p[1],+p[2],+p[3],+p[4],+"
    "p[5]);ctx.fill();}"
    "else "
    "if(op==='B'){ctx.strokeStyle=rgba(+p[6]);ctx.lineWidth=+p[5];ctx.strokeRect(+p[1]+(+p[5])/"
    "2,+p[2]+(+p[5])/2,+p[3]-(+p[5]),+p[4]-(+p[5]));}"
    "else if(op==='M'){const x=+p[1],y=+p[2],w=+p[3],h=+p[4],col=+p[5],hex=p[6];"
    "const r=(col>>>24)&255,g=(col>>>16)&255,b=(col>>>8)&255,a0=(col&255)/255;"
    "for(let j=0;j<h;j++)for(let i=0;i<w;i++){const v=parseInt(hex.substr((j*w+i)*2,2),16);"
    "if(v>0){ctx.fillStyle='rgba('+r+','+g+','+b+','+(a0*v/"
    "255)+')';ctx.fillRect(x+i,y+j,1,1);}}}}};"
    "async function refreshState(){try{const r=await fetch('/api/state');info.textContent=await "
    "r.text();}catch(e){}}"
    "const xy=(e)=>{const b=c.getBoundingClientRect();return "
    "[Math.round(e.clientX-b.left),Math.round(e.clientY-b.top)];};"
    "c.addEventListener('mousemove',e=>{const [x,y]=xy(e);ws.send('M '+x+' '+y);});"
    "c.addEventListener('mousedown',e=>{c.focus();const [x,y]=xy(e);ws.send('D '+x+' '+y);});"
    "c.addEventListener('mouseup',e=>{const [x,y]=xy(e);ws.send('U '+x+' '+y);ws.send('C '+x+' "
    "'+y);setTimeout(refreshState,30);});"
    "c.addEventListener('wheel',e=>{e.preventDefault();const [x,y]=xy(e);ws.send('W '+x+' '+y+' "
    "'+(e.deltaY<0?120:-120));});"
    "c.addEventListener('keydown',e=>{if(e.key.length===1&&!e.ctrlKey&&!e.metaKey){ws.send('T "
    "'+e.key.charCodeAt(0));}"
    "else{const "
    "map={Backspace:1,Delete:2,ArrowLeft:3,ArrowRight:4,ArrowUp:5,ArrowDown:6,Home:7,End:8,Enter:9}"
    ";"
    "if(map[e.key]){e.preventDefault();ws.send('K '+map[e.key]);}}setTimeout(refreshState,30);});"
    "</script></body></html>";

static lh_math_rect_t
ui_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, x, y, w, h);
    return r;
}

static lh_str_view_t
ui_view(const char *s)
{
    lh_str_view_t v;
    lh_str_view_init_by_size(&v, s, lh_str_ptr_len(s));
    return v;
}

static lh_void
web_append_fmt(ui_web_state_t *s, const char *fmt, ...)
{
    if (s->frame_len + 1U >= LH_UI_WEB_FRAME_CAP)
    {
        return;
    }
    va_list args;
    va_start(args, fmt);
    const int n =
        vsnprintf(s->frame_text + s->frame_len, LH_UI_WEB_FRAME_CAP - s->frame_len, fmt, args);
    va_end(args);
    if (n > 0)
    {
        const lh_usize_t add = lh_cast_static(lh_usize_t, n);
        s->frame_len = lh_math_min(LH_UI_WEB_FRAME_CAP - 1U, s->frame_len + add);
    }
}

static lh_void
web_backend_begin(lh_ptr context, const lh_math_rect_t *damage)
{
    ui_web_state_t *s = (ui_web_state_t *)context;
    (void)damage;
    s->frame_len = 0U;
    s->frame_text[0] = '\0';
}

static lh_void
web_backend_fill_rect(lh_ptr context, const lh_math_rect_t *rect, lh_u32_t color)
{
    ui_web_state_t *s = (ui_web_state_t *)context;
    web_append_fmt(s, "R %d %d %d %d %u\n", lh_math_rect_get_x(rect), lh_math_rect_get_y(rect),
                   lh_math_rect_get_width(rect), lh_math_rect_get_height(rect), color);
}

static lh_void
web_backend_fill_round(lh_ptr context, const lh_math_rect_t *rect, const lh_math_rect_t *clip,
                       lh_u16_t radius, lh_u32_t color)
{
    ui_web_state_t *s = (ui_web_state_t *)context;
    (void)clip;
    web_append_fmt(s, "O %d %d %d %d %u %u\n", lh_math_rect_get_x(rect), lh_math_rect_get_y(rect),
                   lh_math_rect_get_width(rect), lh_math_rect_get_height(rect), radius, color);
}

static lh_void
web_backend_border(lh_ptr context, const lh_math_rect_t *rect, const lh_math_rect_t *clip,
                   lh_u16_t thickness, lh_u32_t color)
{
    ui_web_state_t *s = (ui_web_state_t *)context;
    (void)clip;
    web_append_fmt(s, "B %d %d %d %d %u %u\n", lh_math_rect_get_x(rect), lh_math_rect_get_y(rect),
                   lh_math_rect_get_width(rect), lh_math_rect_get_height(rect), thickness, color);
}

static lh_void
web_backend_blit_mask(lh_ptr context, const lh_draw_mask_t *mask, const lh_math_rect_t *src,
                      const lh_math_rect_t *dst, lh_u32_t color)
{
    ui_web_state_t *s = (ui_web_state_t *)context;
    const lh_math_scalar_t w = lh_math_rect_get_width(dst);
    const lh_math_scalar_t h = lh_math_rect_get_height(dst);
    const lh_byte_t *data = lh_draw_mask_get_pixels(mask);
    const lh_usize_t stride = lh_draw_mask_get_stride(mask);
    const lh_math_scalar_t sx0 = lh_math_rect_get_x(src);
    const lh_math_scalar_t sy0 = lh_math_rect_get_y(src);
    if (w <= 0 || h <= 0 || data == lh_null)
    {
        return;
    }
    web_append_fmt(s, "M %d %d %d %d %u ", lh_math_rect_get_x(dst), lh_math_rect_get_y(dst), w, h,
                   color);
    for (lh_math_scalar_t y = 0; y < h; ++y)
    {
        const lh_byte_t *row = data + lh_cast_static(lh_usize_t, sy0 + y) * stride;
        for (lh_math_scalar_t x = 0; x < w; ++x)
        {
            web_append_fmt(s, "%02X", row[sx0 + x]);
        }
    }
    web_append_fmt(s, "\n");
}

static lh_void
ui_activate(lh_ui_button_t *button, lh_u32_t count, lh_ptr context)
{
    ui_web_state_t *state = (ui_web_state_t *)context;
    (void)button;
    (void)count;
    state->activations++;
}

static lh_void
ui_on_slider_change(lh_ui_slider_t *slider, lh_s32_t value, lh_ptr context)
{
    ui_web_state_t *state = (ui_web_state_t *)context;
    (void)slider;
    lh_ui_progress_set_value(&state->progress, value);
}

static lh_void
ui_on_toggle_change(lh_ui_toggle_t *toggle, lh_bool_t checked, lh_ptr context)
{
    ui_web_state_t *state = (ui_web_state_t *)context;
    (void)toggle;
    lh_ui_panel_set_border(&state->list_panel, 2U, checked ? 0x3A8855FFU : 0x4A5B6DFFU);
}

static lh_bool_t
ui_try_init_ttf(ui_web_state_t *state)
{
    const char *env_path = getenv("LH_UI_FONT_PATH");
    const char *paths[4] = {
        env_path,
        "C:\\Windows\\Fonts\\segoeui.ttf",
        "C:\\Windows\\Fonts\\arial.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    };

    lh_byte_t *ttf_bytes = lh_null;
    lh_usize_t ttf_size = 0U;
    for (lh_usize_t i = 0U; i < 4U; ++i)
    {
        if (paths[i] == lh_null || paths[i][0] == '\0')
        {
            continue;
        }
        FILE *f = fopen(paths[i], "rb");
        if (f == lh_null)
        {
            continue;
        }
        if (fseek(f, 0, SEEK_END) == 0)
        {
            const long sz = ftell(f);
            if (sz > 0 && fseek(f, 0, SEEK_SET) == 0)
            {
                ttf_bytes = (lh_byte_t *)malloc(lh_cast_static(lh_usize_t, sz));
                if (ttf_bytes != lh_null)
                {
                    const lh_usize_t rd = fread(ttf_bytes, 1U, lh_cast_static(lh_usize_t, sz), f);
                    if (rd == lh_cast_static(lh_usize_t, sz))
                    {
                        ttf_size = rd;
                    }
                    else
                    {
                        free(ttf_bytes);
                        ttf_bytes = lh_null;
                    }
                }
            }
        }
        fclose(f);
        if (ttf_bytes != lh_null)
        {
            break;
        }
    }

    if (ttf_bytes == lh_null)
    {
        return lh_bool_false;
    }

    lh_font_ttf_t ttf;
    lh_bool_t ok = lh_font_ttf_try_init(&ttf, ttf_bytes, ttf_size);
    if (ok)
    {
        lh_font_range_t ranges[4];
        lh_font_range_init(&ranges[0], 0x0020U, 95U, 0U);
        lh_font_range_init(&ranges[1], 0x0401U, 1U, 0U);
        lh_font_range_init(&ranges[2], 0x0410U, 64U, 0U);
        lh_font_range_init(&ranges[3], 0x0451U, 1U, 0U);
        lh_memory_arena_init(&state->font_arena, state->font_arena_buf,
                             sizeof(state->font_arena_buf));
        lh_ptr scratch_buffer = malloc(48U * 1024U);
        if (lh_null_ne(scratch_buffer))
        {
            lh_memory_arena_t scratch;
            lh_memory_arena_init(&scratch, scratch_buffer, 48U * 1024U);
            ok = lh_font_ttf_try_build_font(&ttf, 16, ranges, 4U, &state->font_arena, &scratch,
                                            &state->font);
            free(scratch_buffer);
        }
        else
        {
            ok = lh_bool_false;
        }
    }
    free(ttf_bytes);
    return ok;
}

static lh_void
ui_init_font(ui_web_state_t *state)
{
    for (lh_usize_t g = 0U; g < 37U; ++g)
    {
        lh_byte_t *dst = state->font_pixels + g * 140U;
        for (lh_usize_t r = 0U; r < 14U; ++r)
        {
            const lh_usize_t sr = r / 2U;
            for (lh_usize_t c = 0U; c < 10U; ++c)
            {
                const lh_usize_t sc = c / 2U;
                const lh_bool_t center = (ui_font_5x7_rows[g][sr] & (0x80U >> sc)) != 0U;
                if (center)
                {
                    dst[r * 10U + c] = 255U;
                    continue;
                }
                const lh_usize_t n_sc = (c & 1U) ? (sc + 1U) : (sc > 0U ? sc - 1U : 0U);
                const lh_usize_t n_sr = (r & 1U) ? (sr + 1U) : (sr > 0U ? sr - 1U : 0U);
                const lh_bool_t hx =
                    (n_sc < 5U) && ((ui_font_5x7_rows[g][sr] & (0x80U >> n_sc)) != 0U);
                const lh_bool_t vy =
                    (n_sr < 7U) && ((ui_font_5x7_rows[g][n_sr] & (0x80U >> sc)) != 0U);
                dst[r * 10U + c] = (hx && vy) ? 140U : ((hx || vy) ? 40U : 0U);
            }
        }
        lh_draw_mask_init(&state->font_masks[g], g == 0U ? lh_null : dst, g == 0U ? 0U : 10U,
                          g == 0U ? 0U : 14U, g == 0U ? 0U : 10U);
        lh_font_glyph_init(&state->font_glyphs[g], 0, -14, 12U);
    }
    lh_font_range_init(&state->font_ranges[0], ' ', 1U, 0U);
    lh_font_range_init(&state->font_ranges[1], '0', 10U, 1U);
    lh_font_range_init(&state->font_ranges[2], 'A', 26U, 11U);
    lh_font_init(&state->font, state->font_ranges, 3U, state->font_glyphs, state->font_masks, 37U,
                 16, 20, 14);
}

static lh_void
ui_web_arrange(ui_web_state_t *state, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t bounds = ui_rect(0, 0, w, h);
    lh_ui_frame_arrange(&state->frame, &bounds);
    const lh_math_rect_t *row_rect = lh_ui_group_get_rect(&state->btn_row_group);
    lh_ui_widget_arrange(&state->btn_row_widgets[0], row_rect);
    for (lh_u32_t i = 0U; i < 3U; ++i)
    {
        lh_ui_label_set_rect(&state->button_labels[i], lh_ui_button_get_rect(&state->buttons[i]));
    }
    state->frame_dirty = lh_bool_true;
}

static lh_void
ui_web_state_init(ui_web_state_t *state)
{
    lh_math_rect_t rect;
    const lh_bool_t has_ttf = ui_try_init_ttf(state);
    if (!has_ttf)
    {
        ui_init_font(state);
    }

    rect = ui_rect(0, 0, 200, 24);
    lh_ui_label_init(&state->title_label, &rect, &state->font,
                     ui_view(has_ttf ? "LH Web Player (TTF)" : "LH WEB PLAYER"), 0xF0F4F8FFU);
    lh_ui_label_set_align(&state->title_label, lh_ui_align_start, lh_ui_align_center);

    rect = ui_rect(0, 0, 44, 22);
    lh_ui_toggle_init(&state->toggle, &rect, lh_bool_true);
    lh_ui_toggle_set_corner_radius(&state->toggle, 10U);
    lh_ui_toggle_set_on_change(&state->toggle, ui_on_toggle_change, state);

    lh_ui_widget_init(&state->header_widgets[0], lh_ui_label_get_widget_api(), &state->title_label);
    lh_ui_widget_set_flex(&state->header_widgets[0], 1U);
    lh_ui_widget_init(&state->header_widgets[1], lh_ui_toggle_get_widget_api(), &state->toggle);
    lh_ui_layout_init(&state->header_layout, lh_ui_layout_axis_horizontal, 0, 12, lh_bool_false);
    lh_ui_group_init(&state->header_group, state->header_widgets, 2U);
    lh_ui_group_set_layout(&state->header_group, &state->header_layout);

    const char *btn_texts_ascii[3] = {"PREV", "OK", "NEXT"};
    const char *btn_texts_ttf[3] = {"Назад", "OK", "Далее"};
    const char *const *btn_texts = has_ttf ? btn_texts_ttf : btn_texts_ascii;
    for (lh_u32_t i = 0U; i < 3U; ++i)
    {
        rect = ui_rect(0, 0, 100, 36);
        lh_ui_button_init(&state->buttons[i], &rect, 0x3A6EA5FFU, 0x4A7EB5FFU, 0x2E5F8AFFU);
        lh_ui_button_set_corner_radius(&state->buttons[i], 8U);
        lh_ui_button_set_activate(&state->buttons[i], ui_activate, state);
        lh_ui_widget_init(&state->btn_grid_widgets[i], lh_ui_button_get_widget_api(),
                          &state->buttons[i]);
        lh_ui_label_init(&state->button_labels[i], &rect, &state->font, ui_view(btn_texts[i]),
                         0xFFFFFFFFU);
        lh_ui_label_set_align(&state->button_labels[i], lh_ui_align_center, lh_ui_align_center);
    }
    lh_ui_grid_init(&state->btn_grid, 3U, 0, 16, 0, 36);
    lh_ui_group_init(&state->btn_grid_group, state->btn_grid_widgets, 3U);
    lh_ui_group_set_grid(&state->btn_grid_group, &state->btn_grid);

    lh_ui_widget_init(&state->btn_row_widgets[0], lh_ui_group_get_widget_api(),
                      &state->btn_grid_group);
    lh_ui_widget_init(&state->btn_row_widgets[1], lh_ui_label_get_widget_api(),
                      &state->button_labels[0]);
    lh_ui_widget_init(&state->btn_row_widgets[2], lh_ui_label_get_widget_api(),
                      &state->button_labels[1]);
    lh_ui_widget_init(&state->btn_row_widgets[3], lh_ui_label_get_widget_api(),
                      &state->button_labels[2]);
    lh_ui_group_init(&state->btn_row_group, state->btn_row_widgets, 4U);

    rect = ui_rect(0, 0, 160, 18);
    lh_ui_slider_init(&state->slider, &rect, 0, 100, 65);
    lh_ui_slider_set_on_change(&state->slider, ui_on_slider_change, state);

    rect = ui_rect(0, 0, 160, 14);
    lh_ui_progress_init(&state->progress, &rect, 0, 100, 65);
    lh_ui_progress_set_corner_radius(&state->progress, 4U);

    lh_ui_widget_init(&state->mid_widgets[0], lh_ui_slider_get_widget_api(), &state->slider);
    lh_ui_widget_set_flex(&state->mid_widgets[0], 1U);
    lh_ui_widget_init(&state->mid_widgets[1], lh_ui_progress_get_widget_api(), &state->progress);
    lh_ui_widget_set_flex(&state->mid_widgets[1], 1U);
    lh_ui_layout_init(&state->mid_layout, lh_ui_layout_axis_horizontal, 0, 16, lh_bool_true);
    lh_ui_group_init(&state->mid_group, state->mid_widgets, 2U);
    lh_ui_group_set_layout(&state->mid_group, &state->mid_layout);

    state->text_buf[0] = 'H';
    state->text_buf[1] = 'E';
    state->text_buf[2] = 'L';
    state->text_buf[3] = 'L';
    state->text_buf[4] = 'O';
    rect = ui_rect(0, 0, 200, 26);
    lh_ui_textbox_init(&state->textbox, &rect, state->text_buf, sizeof(state->text_buf), 5U,
                       &state->font);

    const char *item_texts_ascii[5] = {"ITEM 1", "ITEM 2", "ITEM 3", "ITEM 4", "ITEM 5"};
    const char *item_texts_ttf[5] = {"Пункт 1", "Пункт 2", "Пункт 3", "Пункт 4", "Пункт 5"};
    const char *const *item_texts = has_ttf ? item_texts_ttf : item_texts_ascii;
    for (lh_u32_t i = 0U; i < 5U; ++i)
    {
        state->item_views[i] = ui_view(item_texts[i]);
    }
    rect = ui_rect(0, 0, 200, 120);
    lh_ui_list_init(&state->items_list, &rect, state->item_views, 5U, 28);
    lh_ui_list_set_font(&state->items_list, &state->font);
    lh_ui_list_set_selected(&state->items_list, 0);

    lh_ui_widget_init(&state->list_child, lh_ui_list_get_widget_api(), &state->items_list);
    lh_ui_panel_init(&state->list_panel, &rect, 0x18222DFFU);
    lh_ui_panel_set_border(&state->list_panel, 2U, 0x3A8855FFU);
    lh_ui_panel_set_padding(&state->list_panel, 4);
    lh_ui_panel_set_child(&state->list_panel, &state->list_child);

    lh_ui_widget_init(&state->widgets[0], lh_ui_group_get_widget_api(), &state->header_group);
    lh_ui_widget_init(&state->widgets[1], lh_ui_group_get_widget_api(), &state->btn_row_group);
    lh_ui_widget_init(&state->widgets[2], lh_ui_group_get_widget_api(), &state->mid_group);
    lh_ui_widget_init(&state->widgets[3], lh_ui_textbox_get_widget_api(), &state->textbox);
    lh_ui_widget_init(&state->widgets[4], lh_ui_panel_get_widget_api(), &state->list_panel);
    lh_ui_widget_set_flex(&state->widgets[4], 1U);

    lh_ui_layout_init(&state->root_layout, lh_ui_layout_axis_vertical, 16, 10, lh_bool_true);
    lh_ui_group_init(&state->group, state->widgets, 5U);
    lh_ui_group_set_layout(&state->group, &state->root_layout);
    lh_ui_widget_init(&state->root_widget, lh_ui_group_get_widget_api(), &state->group);

    lh_math_rect_t full = ui_rect(0, 0, LH_UI_WEB_WIDTH, LH_UI_WEB_HEIGHT);
    lh_memory_arena_init(&state->arena, state->arena_buf, sizeof(state->arena_buf));
    lh_draw_damage_init(&state->damage, state->damage_rects, 8U, &full);

    lh_draw_backend_init(&state->backend);
    lh_draw_backend_set_begin(&state->backend, web_backend_begin);
    lh_draw_backend_set_fill_rect(&state->backend, web_backend_fill_rect);
    lh_draw_backend_set_fill_round(&state->backend, web_backend_fill_round);
    lh_draw_backend_set_border(&state->backend, web_backend_border);
    lh_draw_backend_set_blit_mask(&state->backend, web_backend_blit_mask);

    lh_ui_frame_init(&state->frame, &state->root_widget, &state->arena, &state->damage,
                     &state->backend, state);
    lh_ui_frame_set_clear_color(&state->frame, 0x101820FFU);
    lh_ui_frame_set_masks(&state->frame, lh_font_get_masks(&state->font),
                          lh_font_get_glyph_count(&state->font));
    ui_web_arrange(state, LH_UI_WEB_WIDTH, LH_UI_WEB_HEIGHT);
}

static lh_bool_t
route_index(lh_ptr ctx, const lh_http_request_t *request, const lh_http_header_t *headers,
            const lh_str_view_t *body, lh_os_net_socket_t *client)
{
    (void)ctx;
    (void)headers;
    (void)body;
    (void)lh_os_web_host_try_reply(client, request, 200U, "text/html; charset=utf-8",
                                   ui_web_index_html, sizeof(ui_web_index_html) - 1U);
    return lh_bool_true;
}

static lh_bool_t
route_state(lh_ptr ctx, const lh_http_request_t *request, const lh_http_header_t *headers,
            const lh_str_view_t *body, lh_os_net_socket_t *client)
{
    ui_web_state_t *s = (ui_web_state_t *)ctx;
    (void)headers;
    (void)body;
    char json[256];
    const lh_usize_t tlen = lh_ui_textbox_get_length(&s->textbox);
    const int n = snprintf(json, sizeof(json),
                           "{\"activations\":%u,\"toggle\":%d,\"slider\":%d,\"selected\":%d,"
                           "\"text\":\"%.*s\"}",
                           s->activations, lh_ui_toggle_is_checked(&s->toggle) ? 1 : 0,
                           lh_ui_slider_get_value(&s->slider),
                           lh_ui_list_get_selected(&s->items_list), (int)tlen, s->text_buf);
    if (n > 0)
    {
        (void)lh_os_web_host_try_reply(client, request, 200U, "application/json", json,
                                       lh_cast_static(lh_usize_t, n));
    }
    return lh_bool_true;
}

static lh_void
ws_frame(lh_ptr ctx, lh_bool_t restart, const lh_str_ptr *bytes, lh_usize_t *len)
{
    ui_web_state_t *s = (ui_web_state_t *)ctx;
    if (restart || s->frame_dirty)
    {
        lh_ui_frame_invalidate_all(&s->frame);
        (void)lh_ui_frame_try_render(&s->frame);
        s->frame_dirty = lh_bool_false;
    }
    *bytes = s->frame_text;
    *len = s->frame_len;
}

static lh_void
ws_message(lh_ptr ctx, const lh_str_ptr text, lh_usize_t len)
{
    ui_web_state_t *s = (ui_web_state_t *)ctx;
    if (len == 0U || text == lh_null)
    {
        return;
    }
    char buf[64];
    const lh_usize_t cp = lh_math_min(sizeof(buf) - 1U, len);
    lh_memory_std_copy(buf, text, cp);
    buf[cp] = '\0';

    lh_input_event_t ev;
    int a = 0;
    int b = 0;
    int c = 0;
    if (buf[0] == 'M' && sscanf(buf + 1, "%d %d", &a, &b) == 2)
    {
        lh_input_event_init_pointer(&ev, lh_input_kind_pointer_move, lh_input_device_kind_mouse, 0U,
                                    lh_input_button_none, lh_input_coord_from_int(a),
                                    lh_input_coord_from_int(b), 0U);
    }
    else if (buf[0] == 'D' && sscanf(buf + 1, "%d %d", &a, &b) == 2)
    {
        lh_input_event_init_pointer(&ev, lh_input_kind_pointer_down, lh_input_device_kind_mouse, 0U,
                                    lh_input_button_primary, lh_input_coord_from_int(a),
                                    lh_input_coord_from_int(b), 0U);
    }
    else if (buf[0] == 'U' && sscanf(buf + 1, "%d %d", &a, &b) == 2)
    {
        lh_input_event_init_pointer(&ev, lh_input_kind_pointer_up, lh_input_device_kind_mouse, 0U,
                                    lh_input_button_primary, lh_input_coord_from_int(a),
                                    lh_input_coord_from_int(b), 0U);
    }
    else if (buf[0] == 'C' && sscanf(buf + 1, "%d %d", &a, &b) == 2)
    {
        lh_input_event_init_pointer(&ev, lh_input_kind_click, lh_input_device_kind_mouse, 0U,
                                    lh_input_button_primary, lh_input_coord_from_int(a),
                                    lh_input_coord_from_int(b), 0U);
        lh_input_event_set_count(&ev, 1U);
    }
    else if (buf[0] == 'S' && sscanf(buf + 1, "%d %d", &a, &b) == 2)
    {
        if (a >= 240 && a <= 1280 && b >= 200 && b <= 960)
        {
            ui_web_arrange(s, lh_cast_static(lh_math_scalar_t, a),
                           lh_cast_static(lh_math_scalar_t, b));
            if (s->app != lh_null)
            {
                lh_os_web_app_bump(s->app);
            }
        }
        return;
    }
    else if (buf[0] == 'W' && sscanf(buf + 1, "%d %d %d", &a, &b, &c) == 3)
    {
        lh_input_event_init_wheel(&ev, lh_input_coord_from_int(a), lh_input_coord_from_int(b), 0, c,
                                  0U);
    }
    else if (buf[0] == 'T' && sscanf(buf + 1, "%d", &a) == 1)
    {
        lh_input_event_init_text(&ev, lh_cast_static(lh_u32_t, a), 0U);
    }
    else if (buf[0] == 'K' && sscanf(buf + 1, "%d", &a) == 1)
    {
        static const lh_key_t key_map[10] = {
            lh_key_other, lh_key_backspace, lh_key_delete, lh_key_left, lh_key_right,
            lh_key_up,    lh_key_down,      lh_key_home,   lh_key_end,  lh_key_enter};
        if (a <= 0 || a >= 10)
        {
            return;
        }
        lh_input_event_init_key(&ev, key_map[a], lh_bool_true, lh_bool_false, 0U, 0U);
    }
    else
    {
        return;
    }

    if (lh_ui_frame_try_handle(&s->frame, &ev))
    {
        s->frame_dirty = lh_bool_true;
        if (s->app != lh_null)
        {
            lh_os_web_app_bump(s->app);
        }
    }
}

static lh_ptr
web_alloc(lh_self_ptr self, lh_usize_t size)
{
    (void)self;
    return malloc(size);
}

static lh_void
web_dealloc(lh_self_ptr self, lh_ptr ptr)
{
    (void)self;
    free(ptr);
}

static lh_ptr
web_realloc(lh_self_ptr self, lh_ptr ptr, lh_usize_t old_size, lh_usize_t new_size)
{
    (void)self;
    (void)old_size;
    return realloc(ptr, new_size);
}

static const lh_memory_allocator_t web_allocator =
    lh_memory_allocator_initializer_with_realloc(web_alloc, web_dealloc, web_realloc);

int
main(void)
{
    lh_memory_allocator_assign(lh_runtime_allocator_get_mut(), &web_allocator);
    lh_rail_base_assign(lh_rail_runtime_base_get_mut(), lh_os_rail_base_get());
    if (!lh_os_net_init())
    {
        return 1;
    }

    ui_web_state_t *state = (ui_web_state_t *)calloc(1U, sizeof(ui_web_state_t));
    if (state == lh_null)
    {
        return 1;
    }
    ui_web_state_init(state);

    lh_os_web_app_route_t routes[2];
    lh_os_web_app_route_set_method(&routes[0], "GET");
    lh_os_web_app_route_set_method_len(&routes[0], 3U);
    lh_os_web_app_route_set_path(&routes[0], "/");
    lh_os_web_app_route_set_path_len(&routes[0], 1U);
    lh_os_web_app_route_set_handler(&routes[0], route_index);

    lh_os_web_app_route_set_method(&routes[1], "GET");
    lh_os_web_app_route_set_method_len(&routes[1], 3U);
    lh_os_web_app_route_set_path(&routes[1], "/api/state");
    lh_os_web_app_route_set_path_len(&routes[1], 10U);
    lh_os_web_app_route_set_handler(&routes[1], route_state);

    lh_os_web_app_t app;
    lh_os_web_app_init(&app, routes, 2U);
    lh_os_web_app_set_ctx(&app, state);
    lh_os_web_app_set_ws_path(&app, "/ws");
    lh_os_web_app_set_ws_path_len(&app, 3U);
    lh_os_web_app_set_frame_fn(&app, ws_frame);
    lh_os_web_app_set_message_fn(&app, ws_message);
    state->app = &app;
    lh_os_web_app_bump(&app);

    if (getenv("LH_UI_WEB_SMOKE") != lh_null)
    {
        const lh_str_ptr bytes = lh_null;
        lh_usize_t len = 0U;
        ws_frame(state, lh_bool_true, &bytes, &len);
        printf("LH_UI_WEB_SMOKE frame_len=%zu\n", len);
        free(state);
        return (len > 0U) ? 0 : 1;
    }

    printf("lh ui web player: http://127.0.0.1:8080/\n");
    fflush(stdout);
    if (!lh_os_web_host_run(&app, 8080U))
    {
        fprintf(stderr, "lh_os_web_host_run failed\n");
        free(state);
        return 1;
    }
    free(state);
    return 0;
}
