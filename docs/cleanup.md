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
raw fields are mostly paid (2026-12-02): `check-fields.py` found 902 accesses
outside level-1 accessors and finds 76 now. Two kinds are left:

- **A field whose level-1 name is taken by a composite.** `lh_ui_label_set_text`,
  `lh_ui_slider_set_value`, `lh_ui_object_set_style`, `lh_ui_window_set_title`,
  `lh_ui_style_get_padding_top` and their kin are named like level-1 accessors,
  but they validate, invalidate, take two fields at once or resolve a style
  through its parents. The `*_init` functions and the style's own `get_*` /
  `set_*` therefore still write those fields directly. Calling the composite
  there instead changes what the code does: it invalidates a half-built object,
  or it reads the resolved value where the code wants its own. Paying this
  means renaming the composites (for example `lh_ui_label_set_text` to a verb
  that says it invalidates) so the level-1 name is free. That changes the
  public API, so it is the owner's decision.
- **A level-1 accessor named apart from its field.** For example
  `lh_ui_object_get_class` for `object_class`, `lh_ui_scroll_view_get_offset`
  for `scroll_offset`, `lh_ui_linear_layout_set_gap_value` for `gap`,
  `lh_ui_painter_ops_get_image_size` for `get_image_size`. The checker counts
  these, though they follow the rule in substance.

`lh/ui/image_resource.h` (`lh_ui_image_resource_t`) is used by nothing in the
tree and has neither accessors nor a `fields.h`; it stays until the owner
decides whether to keep it. Its tests leave fields of the painter and class
tables unset (`-Wmissing-field-initializers`) and are named `<area>_<what>`
rather than after the brick.

**The plan.** Bring it to the rules a step at a time, every step checked by
`lh_test_ui`, `example/ui_window.c` and the painter bench
(`bench/src/lh/ui/painter/soft.cpp`); nesgfx is frozen and no longer a check:
the names taken by composites next (with the owner), then the documentation.
