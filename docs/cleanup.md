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
undocumented declarations (209 in 97 headers on the day of the move); its
sources hold `static` functions (179 lines with `static`), and fields are
touched outside their level-1 accessors. Its tests leave fields of the painter
and class tables unset (`-Wmissing-field-initializers`) and are named
`<area>_<what>` rather than after the brick.

**The plan.** Bring it to the rules a step at a time, every step checked
against the nesgfx NES images (the same bytes, or a measured difference):
documentation next, then the statics and the accessors.

## The NES code placement in lh/ui

**The debt.** 16 files of `lh/ui` carry `LH_UI_CODE_*` placement hooks
(`lh/ui/code.h`) and `#if LH_UI_CODE_BANKED` branches: nesgfx puts parts of the
interface in MMC3 banks and calls them through a bank switch. Without a
placement header the hooks are empty and the branches are off, but the portable
code still has a configuration `#if` that is about one cartridge.

**The plan.** Replace the branches with a contract the host fills (where a call
runs, as a slot), so the portable code has no `#if` for it, then delete the
hooks.
