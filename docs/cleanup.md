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

`tools/check_includes.py` reports the 28 redundant includes in the code that
came over from `nn` (2026-12-04): `src/lh/core/csv/reader.c`,
`src/lh/core/xpt*.c` and `src/lh/core/xlsx/*.c`, and three headers beside them
(`include/lh/core/xlsx.h`, `include/lh/core/xpt.h`,
`include/lh/core/xlsx/strings.h`).
They break the rule that a file includes an entity once, when one of its
includes already pulls a header in. The tool removes them in one command
(`--fix`), and they are left as they are until that code is finished moving
into lh, so that the diff of the move stays the diff of the move. The tool
does not know which files are nn-origin; run it on paths or review before
`--fix`, because a repo-wide `--fix` would also remove those 28 lines.

## Include check on the whole tree (2026-12-13)

`tools/check_includes.py` is in-repo now (no external checker): it scans
`include/` and `src/` and reports 135 redundant includes in 82 files. Of
these, 28 are the nn-origin duplicates above (16 files: 13 `.c` + 3 headers);
35 are inside `#if`, 28 are reachable only through an include inside `#if`,
and 20 are the own header of a `.c` (all left in place). `--fix` would remove
52 safe lines (28 nn + 24 outside nn) and leave 83; a repo-wide run is
intentionally not done before the nn migration. The tool treats `#if`
conservatively and recognizes include guards by suffix; it reports but does
not remove those categories.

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

## The exact-edge stands each carry the picture internals

`collect_fills`, `piece_key`, `collect_pieces` and `paint_picture` are written out
three times — in `bench/megadrive/exact.c`, `exact_fast.c` and `fidelity.c` — and
`ports.c` keeps a `set_up_screen` of its own that writes only the VDP's registers,
while `probe.c` keeps `record_grid_one_chunk`, which records the whole grid scene
as one chunk. The rules ask for one implementation of a thing and not one per
caller, so what a stand repeats is a local copy of a kernel, and each copy is
compiled into its own ROM.

What the shared bench sources took out (2026-12-08, S5): the scene and the beam
helpers are one entity each, `bench/megadrive/scene.{h,c}` and
`bench/megadrive/beam.{h,c}`, which every converted ROM links — the geometry, the
two recorders, the screen set-up, `wait_vblank_end`, `wait_beam_line`,
`play_start_line` and `elapsed_scanlines`. Seven stands call them: `compare`,
`label`, `fidelity`, `probe`, `exact`, `exact_fast` and `blend`. The frame host
(2026-12-07) had taken the chain a frame goes through out of the stands' hands
before that.

The debt ends when an exact-edge backend needs the picture of a cell — the same
condition as the entry below: the three copies of the picture internals then move
into one bench source beside the packing and the fold.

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

## Each stand carries its own map read-back and cell counting

`read_back_map` (`compare.c`, `scroll.c`), `snapshot_cells` (`label.c`,
`scroll.c`) and the counting of differing cells (`count_differing` in
`compare.c`, `count_cells_changed` in `label.c`, `count_cells_differing` in
`scroll.c`) are written out once per ROM. They are the same bricks —
`lh_os_system_megadrive_vdp_get_vram_read_command` with `read_data` and
`lh_bit_pack_be16` for the read-back, `lh_os_system_megadrive_draw_map_get_cell`
for the cells — and each copy is compiled into its own ROM. The beam and scene
helpers moved into one bench source on 2026-12-08 (S5); these did not, because
every stand snapshots into an array of its own and compares against an
expectation of its own.

The debt ends when the read-back and the counting become one bench entity beside
`beam.c` and `scene.c` — it takes the caller's snapshot and expectation, and
every ROM links it.

## The damage journal of `drawing.md` section 4 is stand code

`bench/megadrive/scroll.c` (S6, 2026-12-08) computes the damage journal itself:
`merge_touching` merges the rectangles that share area, and the stand decides
that a journal over more than half the screen becomes one rectangle for the
whole frame. `drawing.md` puts the journal in the core, where it owns no
memory; a stand that carries the mechanism measures a mechanism the tree does
not have, and what it measured — 1,053 of 1,120 cells for a scroll of 8 pixels —
is a property of the journal's rule and not of the stand.

The debt ends when the core has the journal brick, with its own header,
implementation and test, and the stand calls it instead of merging rectangles
itself.

## A stand's measured scanlines move with the stand's own shape

`bench/megadrive/scroll.c` (S6, 2026-12-08) keeps exactly one call site of
`lh_os_system_megadrive_frame_host_play` and `..._flush`: `measure_frame` takes
a step callback (`lh_megadrive_bench_frame_step_fn`) for what a frame does
before it plays, so the copy frame moves the map's rows inside the same
function that plays and flushes. A second call site moves the measured
scanlines of every frame — 836 / 195, 845 / 186 and 849 / 182 instead of
835 / 196, 846 / 185 and 849 / 182 — because link-time optimization stops
inlining the bricks into one place, while the frames and the totals do not
move. The step parameter alone moved the plain frame's split one line,
834 / 197 → 835 / 196, the way `fidelity`'s split moves.

The debt ends when a frame's measurement no longer depends on how the stand
around it is shaped — every frame of a stand measured by one call site by
construction, or a measurement that reads what it measures without the
inlining of the bricks into it. Until then a stand that adds a frame re-reads
the frames it already had, which is what the slice did.

## The 68000's slow address modes are still paid for in the other memory kernels

The backward word tier of `lh_memory_std_rcopy_bytes` — the brick `lh_memory_std_rcopy_words` since
the same day — walked `dst + n` / `src + n`, which asks a 68000 for `(d8,An,Xn)` on both sides of
every load / store pair; walking pointers instead, eight words a step, took it from 61.4 to 32.1
cycles a word (S6, 2026-12-08). The same shape is still in that brick's 2-byte tier and byte tail,
and in `lh_memory_std_compare_bytes`, `lh_memory_std_rcompare_bytes` and `lh_memory_std_xor_bytes`.

The debt ends when those loops are measured the same way — `bench/megadrive/probe.c` already
measures the move at the scroll's shape — and walked the same way, with the numbers in each
kernel's own documentation.

## A bench window that runs past a whole frame reads as a short one

`window_wrapped` in `bench/megadrive/probe.c` catches a window that left the active display (the V
phase falling back) and one that ran a whole frame or more (`frame_wrapped`, from
`elapsed_lines`). A window that ran slightly more than one frame ends with the phase *ahead* of
where it started, so neither test fires: a 512-byte block at sixteen repetitions ran about 271 lines
and reported `wrapped = 0` with a nonsense 271 cycles a call (S6, 2026-12-08). The repetitions were
lowered until the block cannot leave the window.

What the second test is, on the code as it stands: `elapsed_lines` answers `p1 - p0` when the phase
did not fall back and `LINES_PER_FRAME - p0 + p1` when it did, so it can never answer more than
`LINES_PER_FRAME - 1` = 261, and `frame_wrapped` asks for `>= 262` — false by construction, not by
measurement. Its one reader, `wrapped_play_window_label_line`, prints 0 over a 77-line window, and
`elapsed_cycles`, the figure a wrapped window reports, is built on the same bounded count: a window
of 271 lines still reads as 9.

The fix cannot be made where the hole is. Six forms of it were tried in `probe.c`'s window blocks
and every one moved the stand's measured cycles — `cycles_per_call` 133 → 156 and
`cycles_move_forward` 36,135 → 36,862 in one of them — while the stand's baseline is the numbers
`megadrive.md` S4 and S6 quote. `probe.c` is left as it was.

The debt ends when a window's length is told against something that cannot wrap — the frame counter
at both ends, the pair `lh_megadrive_bench_beam_elapsed_scanlines` (`bench/megadrive/beam.c`) already
turns into scanlines — and every stand that measures through a window takes it from that one entity,
with `probe`'s baseline re-shot once if the windows themselves have to change.

## Line endings: LF per `.gitattributes` (2026-12-13, staged)

`git ls-files --eol` showed 49 tracked text files with CRLF: 48 had CRLF in the index and a final bare CR,
and one (`float.h`) had LF in the index but CRLF in the worktree. All 49 are now `i/lf w/lf`.
`.gitattributes` pins `text eol=lf` for `*.c`, `*.h`, `*.cpp` and `*.hpp`; `core.autocrlf` is false
locally, so the attributes are the contract. No mass rewrite: the normalization commit will contain
`.gitattributes` and 48 files, the 49th already being LF in the index. The debt ends when the commit
lands and a fresh checkout stays LF.
