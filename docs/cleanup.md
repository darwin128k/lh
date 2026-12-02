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
on 2026-12-02), and fields are touched outside their level-1 accessors (the
place state of a linear layout and the scene's own fields among them). The
`static` functions are paid (2026-12-02): all 80 are public, documented bricks
or gone; the 26 `static` lines left are file-local data. Its tests leave fields of the painter
and class tables unset (`-Wmissing-field-initializers`) and are named
`<area>_<what>` rather than after the brick.

**The plan.** Bring it to the rules a step at a time, every step checked by
`lh_test_ui`, `example/ui_window.c` and the painter bench
(`bench/src/lh/ui/painter/soft.cpp`); nesgfx is frozen and no longer a check:
the accessors next, then the documentation.
