# Cleanup — the debt of lh

What the rules of `AGENTS.md` ask for that the code does not yet do, and what
the owner has decided to do about it. A debt ends here when it is paid, and
the entry is removed with it.

## lh/ui came from nesgfx and does not follow the rules yet

**The debt.** `lh/ui` was moved from nesgfx (`ng/ui`) on 2026-12-02 as it was,
renamed and nothing else, so the NES images built from it stayed the same to the
byte. The mechanical part is paid (2026-12-02, the NES images still the same to
the byte): it is formatted with lh's `.clang-format`, the include, layout and
`extern "C"` checkers report 0, its function types are written the lh way
(`typedef R(name_fn)(...)`) inside their blocks, and its tests include the
headers without wrapping them. What is left: `scripts/audit_headers.py` finds
undocumented declarations (209 in 97 headers on the day of the move, 232 in 111
on 2026-12-02). The `static` functions are paid (2026-12-02): all 80 are public,
documented bricks or gone; the 26 `static` lines left are file-local data. The
raw fields are paid (2026-12-02). `check-fields.py` found 902 accesses outside
level-1 accessors, and the 17 it still finds sit inside level-1 accessors named
apart from their field. For example, `lh_ui_object_get_class` serves
`object_class`, `lh_ui_scroll_view_get_offset` serves `scroll_offset`, and
`lh_ui_painter_ops_get_image_size` serves a field that is itself named
`get_image_size`. They follow the rule in substance.

`lh/ui/image_resource.h` (`lh_ui_image_resource_t`) is used by nothing in the
tree and has neither accessors nor a `fields.h`; it stays until the owner
decides whether to keep it. Its tests leave fields of the painter and class
tables unset (`-Wmissing-field-initializers`) and are named `<area>_<what>`
rather than after the brick.

**Every widget paints its own box.** The shadow, background, border and padding
of an object come from its style, but each widget's paint callback read and drew
them itself, each its own way: only the button drew the border, only the button,
the panel and the window the shadow (the panel through fields of its own beside
the style's), and seven files took the padding off by hand. `lh/ui/box.h`
(2026-12-02) paints the box once, from the style, the content inside the border
and the padding as in CSS; the button, the label and the check box paint through
it (`lh_ui_box_try_paint_object`), the same to the byte where no border is set,
the label and the check box now drawing their style's border too. The slider
paints through it as well, its track and thumb boxes of their own styles, and so
does the progress bar, and the panel, whose second shadow of its own is gone.
The window is gone as a type (2026-12-03): it is composed of bricks (layouts
that paint their box, `lh/ui/drag/handle.h`, `lh/ui/resize/grip.h`, a button for
closing), and the dialog and the window stack take any object: a window inside
a window is drawn by the engine, a window of the application is the system's.
`lh_ui_rect_t` is gone
(2026-12-03): lh/ui uses `lh_math_rect_t` (origin + size, `int`). Left from its
16-bit days: about 150 casts to `lh_s16_t` / `lh_u16_t` and clamps to
`LH_S16_T_MIN .. MAX` in 19 files of lh/ui, harmless but no longer needed; they
go file by file. A backend of `lh_os_window_backend_t` that draws windows inside
another (for an application of several windows on a screen with no window
system) waits for a need. `src/lh/os/window.c` has MSVC C4114 warnings (`const`
twice through `lh_input_event_cptr`). The input field, the text block and the
keyboard (its keys a part with a style of their own) paint through the box too
(2026-12-03). Then the image view, the nine-slice and the canvas, one at a time; then the scene paints every object's box itself
and a widget draws only its content.

**The plan.** Bring it to the rules a step at a time, every step checked by
`lh_test_ui`, `example/ui_window.c` and the painter bench
(`bench/src/lh/ui/painter/soft.cpp`); nesgfx is frozen and no longer a check:
the documentation next.
