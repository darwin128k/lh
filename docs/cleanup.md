# Cleanup — the debt of lh

What the rules of `AGENTS.md` ask for that the code does not yet do, and what
the owner has decided to do about it. A debt ends here when it is paid, and
the entry is removed with it.

## `lh/core/zip` and `lh/core/xlsx` have no user in lh

The rules say lh itself is the first user of every brick. Four came over from
`nn` on 2026-12-04. The `nn` pipeline now lives in its own project and takes
lh as a dependency (`lib/lh`, as `eva` does): its XPORT, CSV and JSON readers
went through `lh/core/xpt`, `lh/core/csv` and `lh/core/web/json` on 2026-12-05,
but those callers are outside lh. The other two bricks still have no user at
all: `nn`'s ZIP and XLSX tools (`zip_*.c`, `xlsx_rows.c`) carry their own
readers, and its BIFF8 `.xls` reader was never ported. The debt ends when a
caller inside lh reads ZIP and XLSX through the bricks — or when the rule is
changed to accept an external project as the first user.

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
when the machine sets the damage through a setter of its own;
`lh_math_rect_copy` (2026-12-05) is the rectangle's brick for the copy itself.

## `lh/core/csv`, `lh/core/xpt` and `lh/core/xlsx` include headers twice

`python tools/check-includes.py` reports 28 redundant includes in the code that
came over from `nn` (2026-12-04): `src/lh/core/csv/reader.c`,
`src/lh/core/xpt*.c` and `src/lh/core/xlsx/*.c`, and four headers beside them.
They break the rule that a file includes an entity once, when one of its
includes already pulls a header in. The tool removes them in one command
(`--fix`), and they are left as they are until that code is finished moving
into lh, so that the diff of the move stays the diff of the move.

## `lh_draw_color_mix_channel` has no caller in lh

The rules say lh itself is the first user of every brick. Since 2026-12-04
`lh_draw_color_blend_over` mixes the four channels of a colour in one 64-bit
word, and the single-channel mix is what its test compares the result with —
nothing in lh calls it any more. The debt ends when a format that mixes one
channel at a time uses it, or when it is removed.

## `lh/core/draw/occlusion.h` is wired by the bench only

The brick plays an array of fills on a backend without the pixels later opaque
fills cover, and the bench (`bench/src/lh/core/draw/frame.cpp`) is what plays
it today. The composition it was made for — machine → fill backend → fills →
occlusion → backend — has no host path in lh yet, so no frame of the engine
goes through it. The debt ends when the piece player or a host of its own
plays the fills through it.

## The speed fixes of 2026-12-04 and the translucent span have no timing on the 68000

`lh_memory_set_pattern`'s repeated-word path, `lh_draw_color_blend_over`'s four
lanes, the word-wide `lh/core/bit/endian.h` and `lh_draw_span_blend` were
measured on the i7-3770K; the 68000 is big-endian (the pack/unpack words are not
reversed there) and takes no unaligned word access (the loads and stores of
`lh/core/memory/word.h` become byte accesses), so each has a different code path
there. Since 2026-12-04 the Mega Drive stand (`bench/megadrive/compare.c`,
BlastEm 1.0.0) plays the cards scene through the first and the third, and the two
roots found on it — the array's push and the map cell's store — are measured
there too (`docs/design/drawing.md`, section 10, item 8).

What has run on a 68000 since 2026-12-05: the GoogleTest suites `lh_test_bit`
and `lh_test_draw` under `cmake --preset m68k-qemu` (m68k-linux-gnu 11.4,
qemu-m68k-static) — big-endian, 32-bit, `lh_draw_span_blend` on its scalar
path. All pass, the span against the single-colour blend for every alpha, every
width, every offset inside a 16-byte block and every value a lane can take.

What has not run: a translucent fill through the Mega Drive stand (it has no
translucent fill, so the blend has no cycle count on the 68000), and the
cartridge build itself (`LH_BUILD_TESTS=OFF`). The debt ends when the stand
plays a translucent fill and measures it.

## Two real-number tests do not hold on the 68000

`ctest --preset m68k-qemu` passes 231 of the 233 tests of `lh_test_math` and
fails two: `math_view.vector_dot_and_length_are_the_hand_written_sums_bit_for_bit`
(a dot product one unit in the last place away from the hand-written sum) and
`math_mat4_bricks.from_quat_is_the_textbook_matrix_exactly` (`3.9e-08` against
`5.96e-08`). Both compare a real result with a hand-written one bit for bit; on
this target the sums come out differently, and why was not looked into. The
drawing code has nothing to do with either. The debt ends when the two
expectations are written for what the target really computes, or allow the last
place.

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
