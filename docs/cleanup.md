# Cleanup — the debt of lh

What the rules of `AGENTS.md` ask for that the code does not yet do, and what
the owner has decided to do about it. A debt ends here when it is paid, and
the entry is removed with it.

## `lh/core/csv`, `lh/core/xpt`, `lh/core/zip`, `lh/core/xlsx` have no user in lh

The rules say lh itself is the first user of every brick. These four came over
from `nn` on 2026-12-04: they are built, registered and tested, and nothing in
lh calls them yet — the pipeline that reads these formats still lives in `nn`,
with its own copies of the same readers. The debt ends when that pipeline moves
into lh and reads through these bricks.

## An empty view kills two memory kernels

`lh_str_view_empty()` and `lh_memory_view_init_empty()` hand out a view whose
data is null and whose size is zero, and the kernels behind two core calls
assert their pointers before they look at the size: `lh_memory_std_compare`,
behind `lh_str_view_equals`, and `lh_memory_std_find`, behind
`lh_memory_view_find` (`src/lh/core/memory/std.c`). Measured on 2026-12-04
against `build/liblh.a`: comparing two empty views, and searching an empty
haystack, both end the process (0xC0000005) instead of answering. `lh/core/xpt`
refuses such a view before it reaches them (`lh_xpt_try_read_layout`) and
compares names by length first (`lh_xpt_variable_has_name`), which is a
workaround and not a fix: the kernels still say an empty view is not a value.
The debt ends when both kernels answer for an empty view.

## The power of two of a real number sits in `lh/core/xpt`

`lh_xpt_scale_pow2` (`lh/core/xpt/scale.h`) is what `lh_xpt_ibm_get_value`
scales an IBM float by, because `lh/core/math` has no kernel for a power of two
of `lh_real_t`. A brick that exists and is not used where it applies is a defect
of the code that bypasses it, so the kernel belongs in `lh/core/math` and xpt
should call it there.

## `lh/core/zip/local.h` and `lh/core/zip/central.h` have no test of their own

Every brick has its own GoogleTest. Both record readers are covered from
`test/src/lh/core/zip.cpp`, because they need the same archive builder. The debt
ends when that builder becomes a shared test helper and each reader gets its own
file.

## The Mega Drive has two drawing backends, and only one of them can be

`src/lh/os/system/megadrive/draw.h` draws the screen cell by cell, into 35 KB
of tiles; `src/lh/os/system/megadrive/draw/map.h` draws it into a plane's map,
4 KB of cells naming solid tiles. Both are in the tree since 2026-12-04, both
are measured (`docs/design/drawing.md`, section 10, step 6b.3), and a
cartridge may use either — but not both: the picture's tiles and the tileset's
tiles both want the first tiles of VRAM, and the map can only name one of them.
The rules say there are no parallel implementations; the two share their root
(the `upload` brick, the DMA in vertical blank) and the pixel path is the one to
be cut, but which of them a cartridge uses is the owner's decision. The debt
ends when the map path is the only one in the tree, or when the pixel path is
the only one.

## The draw machine copies a rectangle field by field, past the setters

`lh_draw_machine_try_play` (`src/lh/core/draw/machine.c`) writes the damage
rectangle with `*lh_draw_machine_get_damage_mut(self) = *damage;` — a copy of
the whole struct, which the rules forbid ("no raw fields": a struct's fields
are touched only through its own getters and setters, and a level-2 value is
composed, not copied). It is also what made the Mega Drive build ask for a
`memcpy` it had no way to provide: the compiler turns such a copy into a call
to `memcpy`, and a freestanding cartridge has no C library behind it (the
platform now provides one, `cmake/platform/megadrive/memory.c`). The debt ends
when the machine sets the damage through a setter of its own.

## `lh/core/csv`, `lh/core/xpt` and `lh/core/xlsx` include headers twice

`python tools/check-includes.py` reports 28 redundant includes in the code that
came over from `nn` (2026-12-04): `src/lh/core/csv/reader.c`,
`src/lh/core/xpt*.c` and `src/lh/core/xlsx/*.c`, and four headers beside them.
They break the rule that a file includes an entity once, when one of its
includes already pulls a header in. The tool removes them in one command
(`--fix`), and they are left as they are until that code is finished moving
into lh, so that the diff of the move stays the diff of the move.
