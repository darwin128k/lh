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
plays the fills through it. The frame host of `megadrive.md` S5 (2026-12-07)
does not change this: it plays a list through the machine into the map backend,
and `occlusion` is not in that chain.

## Two real-number tests do not hold on the 68000

`ctest --preset m68k-qemu` passes 231 of the 233 tests of `lh_test_math` and
fails two: `math_view.vector_dot_and_length_are_the_hand_written_sums_bit_for_bit`
(a dot product one unit in the last place away from the hand-written sum) and
`math_mat4_bricks.from_quat_is_the_textbook_matrix_exactly` (`3.9e-08` against
`5.96e-08`). On `m68k-linux-gnu-gcc`, `__HAVE_68881__ == 1` and
`__FLT_EVAL_METHOD__ == 2` evaluate `float` expressions in 80-bit FPU registers:
C11 (`-std=c11`) rounds `lh_math_view_dot`'s `sum` after each term while C++17
keeps the reference `x * z + y * x + z * y` unrounded until the end, and
`quat.c` keeps `j * j + k * k` unrounded while `mat4.cpp` rounded `xx`/`yy`/`zz`
in `float` locals first.

Both tests (`test/src/lh/core/math/view.cpp` and `test/src/lh/core/math/mat4.cpp`)
now keep exact bit-for-bit `EXPECT_EQ` when `FLT_EVAL_METHOD == 0` and use
`EXPECT_FLOAT_EQ` when `FLT_EVAL_METHOD != 0` (2026-12-05). The debt ends once
`ctest --preset m68k-qemu` runs on an environment with `qemu-m68k-static` and
`m68k-linux-gnu-g++` installed and confirms all 233 tests pass.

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

## The Mega Drive stands each carry the scene and the beam positioning

`bench/megadrive/label.c`, `compare.c`, `probe.c`, `fidelity.c`, `exact.c` and
`exact_fast.c` each record the cards scene themselves and each wait for the beam
their own way: `grid_card_rect`, `card_rect`, `title_rect`, `record_grid`,
`record_cards`, `set_up_screen`, `collect_fills`, `collect_pieces`,
`paint_picture`, `piece_key`, `wait_vblank_end`, `wait_beam_line`,
`play_start_line` and `elapsed_scanlines` are written out three to six times.
The rules ask for one implementation of a thing
and not one per caller, so what a stand repeats is a local copy of a kernel. Each
copy is compiled into its own ROM — which is why the same play measures 57 lines
in `label.c` and 71 in `probe.c` (`docs/design/megadrive.md`, S3b).

What the frame host took out (2026-12-07, S5): the chain a frame goes through is
no longer one of the things a stand wires by hand. `lh/os/system/megadrive/frame/host.h`
owns the map backend, the table of its slots, the palette, the converter, the
table of the converter's slots and the machine, and `compare.c`, `label.c` and
`fidelity.c` call it. What the stands still carry is the scene and the beam
positioning, and each ROM still compiles its own copy of both. `probe.c` was not
converted — it measures the bricks out of line, through `volatile` pointers —
and `exact.c` / `exact_fast.c` stay as S4's record.

The debt ends when the scene and the beam helpers move into one bench source that
every ROM links. Deferred by the owner on 2026-12-07: the stands' conversion to
the host had to be measured on its own, so that a change of numbers could be
attributed to it.

## `lh_os_system_megadrive_frame_get_count` is defined by a test

`frame.c` writes the 68000's status register in assembly and does not compile on
a host, and `upload.c` reads the frame counter twice to tell one blank from the
next (`upload_reserve`). `test/src/lh/os/system/megadrive/upload.cpp` therefore
defines the function itself, so that the upload's test links; nothing calls it,
because `reserve` waits for a blank at a port and no host test reaches it. A
test file that defines a library function is a workaround, not a design: the
upload asks the world a question the host cannot answer.

The debt ends when the upload takes the blank's identity from its caller instead
of reading a counter that has no host build, or when `frame.c` gets a host path.
The frame host of S5 (2026-12-07) reads the counter nowhere, so `frame.c` is
still absent from the test target and the test's definition is still the
upload's.

## A stand packs an 8 x 8 picture into a tile, and folds a key

`bench/megadrive/exact.c` writes a cell's 8 x 8 picture into the 32 bytes the VDP
reads — 8 rows of 4 bytes, two pixels of 4 bits each, the left pixel in the high
nibble — because `lh/os/system/megadrive/tiles.h` only packs two pixels of the
same index. `bench/megadrive/exact_fast.c` adds the fold of a cell's pieces into
a 16-bit key, because the hash LH ships (`lh_hash_fnv1a_32`) is byte-wise and a
word-wise fold is what a picture's key wants. The engine draws whole cells today,
so nothing in it asks for the picture of a cell, and a brick with no caller would
be a brick for its own sake.

The debt ends when an exact-edge backend needs the picture of a cell: the packing
then moves into `tiles.h` beside `lh_os_system_megadrive_tiles_get_pair`, the fold
into `lh/core/hash/` beside the byte-wise hash, and the stands call them.

## The memory kernels are out-of-line on the 68000

`bench/megadrive/exact_fast.elf` links `lh_memory_std_set.isra.0` (210 bytes),
`lh_memory_std_compare_bytes` (420) and `lh_memory_std_copy_words.isra.0` (140)
as separate functions, so a caller that sets a row of eight bytes, or compares
two pictures, pays a call and a full kernel where a handful of instructions
would do. The rules put the question to the root and not to the caller: what a
stand does with a small copy is what every caller of the kernel does.

The debt ends when the kernels have a small-size path, measured before and after
in `bench/` — with the reason and the numbers written into the kernel's own
documentation and `CHANGELOG.md`, as the rules ask of a root that could not cope.
