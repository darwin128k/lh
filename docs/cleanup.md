# Cleanup — the debt of lh

What the rules of `AGENTS.md` ask for that the code does not yet do, and what
the owner has decided to do about it. A debt ends here when it is paid, and
the entry is removed with it.

## `lh/core/zip` and `lh/core/xlsx` have no user in lh

The rules say lh itself is the first user of every brick. Four came over from
`nn` on 2026-12-04. The `nn` pipeline now lives in its own project and takes
lh as a dependency (`lib/lh`, a git submodule pinned at `84bdf08a`, as `eva`
does): its XPORT, CSV and JSON readers went through `lh/core/xpt`,
`lh/core/csv` and `lh/core/web/json` on 2026-12-05, and its ZIP and XLSX tools
(`zip_list.c`, `zip_extract.c`, `xlsx_rows.c`) through `lh/core/zip`,
`lh/core/web/xml` and `lh/core/xlsx` on 2026-12-06 and 2026-12-07 — but those
callers are outside lh. Its BIFF8 `.xls` reader was never ported. The debt ends
when a caller inside lh reads ZIP and XLSX through the bricks — or when the
rule is changed to accept an external project as the first user.

## Include check on the whole tree (2026-12-26)

`tools/check_includes.py` is in-repo now (no external checker): after removing
the 28 `nn`-origin duplicate includes across 16 `csv`/`xpt`/`xlsx` files (all
three test suites green), it scans 1753 files and reports 95 redundant includes
in 61 files. Of these, 34 are inside `#if`, 29 are reachable only through an
include inside `#if`, and 21 are the own header of a `.c` (all left in place).
The remaining flagged lines are `lh/config/require.h` in OS umbrella headers
(needed before the bottom umbrella includes) and two lines in
`src/lh/os/system/apple/shared*.c`. The tool treats `#if` conservatively and
recognizes include guards by suffix; it reports but does not remove those
categories.

## `lh_draw_color_mix_channel` has no caller in lh

The rules say lh itself is the first user of every brick. Since 2026-12-04
`lh_draw_color_blend_over` mixes the four channels of a colour in one 64-bit
word, and the single-channel mix is what its test compares the result with —
nothing in lh calls it any more. Correct straight-alpha compositing now uses
the general weighted-channel brick for non-opaque destinations; the original
channel mix delegates to it. The original mix remains the public opaque-target
convenience form.

## Files are not ordered by level

The rules say a header and its `.c` file are ordered by level, level 1 first,
and `python tools/order-levels.py <file.c> <file.h> <prefix>` sorts them; it
was done for `lh_memory_view_*`, `lh_memory_bounds_*` and `lh_memory_typed_*`.
On 2026-12-04 `python tools/check-levels.py <file> <prefix> --order` reported
places in 98 files of `src/lh` and `include/lh` — the files whose own path
names their prefix, 1418 of them (`src/lh/core/array.c` 6, `src/lh/core/date.c`
6, `src/lh/os/net/socket.c` 8, `src/lh/core/compress/deflate.c` 13 and so on):
what it flags is the order in the file, not the levels. Nine files of the web
parsers also report a cycle in the call graph, which no order removes. The debt
ends when `order-levels.py` has sorted the files that report places.

## Line endings: LF per `.gitattributes` (2026-12-13, staged)

`git ls-files --eol` showed 49 tracked text files with CRLF: 48 had CRLF in the index and a final bare CR,
and one (`float.h`) had LF in the index but CRLF in the worktree. All 49 are now `i/lf w/lf`.
`.gitattributes` pins `text eol=lf` for `*.c`, `*.h`, `*.cpp` and `*.hpp`; `core.autocrlf` is false
locally, so the attributes are the contract. No mass rewrite: the normalization commit will contain
`.gitattributes` and 48 files, the 49th already being LF in the index. The debt ends when the commit
lands and a fresh checkout stays LF.
