# Mega Drive engine

Status: design — the plan of slices (2026-12-07). This page is the cartridge side of
[drawing.md](drawing.md): what turns LH's display list into a picture on a Sega Mega Drive, in
what order the remaining work is done, and how each step is measured.

Q1 is answered (owner, 2026-12-07): **only the map path stays**. Slices S1 and S2 are done — the
pixel path is out of the tree and the map backend's chain is under test. S3 is measured: the
label was inside its one-frame budget all along. Q2–Q5 are answered (owner, 2026-12-07, section 5):
the wait for a blank is not a root, and not the index or Q5 — the upload must know which blank it
is in, a transfer must fit in the lines that blank has left, and the play must be started so that
it ends inside one (section 6, S3b).

## 1. What this page decides, and what it does not

Decided here:

- the order of the remaining Mega Drive work, as slices with a checkpoint each;
- what each slice changes, where, and how it is measured;
- which questions are the owner's to answer before a slice can start.

Already decided in `drawing.md`, not reopened here:

- the chain — entities → canvas → display list → damage journal → machine → backend contract →
  target → present (section 2);
- the chunk header, the primitives, integer-only commands, the palette living in the converter,
  the piece size being a parameter (sections 3, 4 and 6b);
- **nothing of the Mega Drive lives in LH**: the tile layout, CRAM, the VDP and the DMA are the
  backend's, outside `lh/core`, filling LH's contracts (section 10, step 6b).

Out of scope: entities, styles and themes (`drawing.md`, items 9 and 10) — they stand above the
core and are not blocked by this page.

## 2. The room, measured

| Fact | Number | Where it comes from |
|---|---|---|
| CPU | 68000 at 7.6 MHz, big-endian, no FPU | `drawing.md` section 9 |
| RAM / VRAM | 64 KB / 64 KB, no frame buffer | section 9 |
| Code | cartridge ROM, up to 4 MB | section 9 |
| DMA into VRAM per vertical blank | 7168 bytes fit, 7680 do not (H40, NTSC) | `bench/megadrive/dma.c`; `drawing.md` step 6b.1 |
| A full screen of 4-bit tiles | 1120 tiles, 35 KB → five blanks of upload | step 6b.1 |
| A scanline | 488 cycles (H40, NTSC) | step 8 |
| A one-pixel fill through the clipping path | ~3700 cycles | step 6b.2 |
| A fill of the cards scene, before the root fixes | ~10 100 cycles, of which the cells ~1750 | step 8 |
| Recording a fill and replaying it piece by piece | ~3227 cycles a fill, ~30% of a map-path frame | step 8 |
| A frame of the cards scene, all of its memory from one heap | 5,824 bytes of the 64 KB of RAM | `bench/megadrive/heap.c` (S7) |
| The stack that frame takes | 1,172 bytes below the top of RAM; 6,854 bytes free above `.bss` | `bench/megadrive/heap.c` (S7) |

The lesson the numbers repeat: **on the 68000 a call costs more than its pixels.** Any plan that
turns one fill into several calls loses, and lowering the fixed price of a call helps every path,
small pieces most.

## 3. What is in the tree today

The backend, `src/lh/os/system/megadrive/` — code only, no SGDK:

| Entity | Does | File |
|---|---|---|
| `vdp` | the VDP's ports: status, HV counter, registers, command and data writes, DMA to VRAM, and the beam's line in the frame from the HV counter | `vdp.h` |
| `cram` | writes a line of colours into CRAM | `cram.h` |
| `color` | an LH colour to a CRAM word | `color.h` |
| `frame` | the frame counter, kept by the vblank vector | `frame.h` |
| `screen` | the screen's cells (40 x 28), a plane's map (64 x 32), and filling a plane's map with one tile | `screen.h` |
| `tiles` | the 4-bit tile: its size, its packed size and the byte a solid tile is made of | `tiles.h` |
| `tileset` | the 16 solid tiles of a CRAM line and the tile index of each colour | `tileset.h` |
| `upload` | the DMA in vertical blank, within the blank's budget — every upload to VRAM goes through it | `upload.h` |
| `draw/map` | the backend: a fill is a rectangle of cells naming solid tiles, a flush is one 4 KB DMA | `draw/map.h` |
| `frame/host` | the chain a frame goes through, owned — the map backend, the tables of its slots, the palette, the converter and the machine — and the flush that sends the map | `frame/host.h` |

The build is one preset — `cmake --preset megadrive` (`m68k-elf`, Release,
`LH_LIBRARY_OPTION_OS=OFF`, `ATOMIC=CRITICAL`, `REAL=NONE`, `LH_PLATFORM=megadrive`) — and
`lh_megadrive_add_rom(name)` in `cmake/platform/megadrive/`: `crt0.s` (vectors, SEGA header,
reset, the vblank counter), `rom.ld` (4 MB of ROM, 64 KB of RAM), `memory.c` (the C library's
`mem*` delegating to `lh_memory_std_*`).

The stands, `bench/megadrive/` — eleven ROMs whose results are `volatile` globals read by gdb
(`gdb-multiarch … -ex "target remote | blastem <x>.bin -D" -x <x>.gdb`, break at `_halt`):

| Stand | Measures |
|---|---|
| `dma.c` | how many bytes fit one vertical blank |
| `compare.c` | the frame host over three lists (cards, the same scene on the grid, one changed label), the map read back from VRAM and checked against frozen expected cells |
| `label.c` | one changed label by phase: frames and scanlines for the play and the flush |
| `fidelity.c` | the full frame off the grid: the picture the list asks for against the map the backend left, cell by cell |
| `exact.c` · `exact_fast.c` | what exact edges would cost, written straightforwardly and written for speed — S4's record |
| `scroll.c` | the cards scene scrolled by 8 pixels: the journal the scroll leaves, what a scrolled frame costs over it and over the whole screen, and what the same scroll costs by copy — the rows moved and only the new strip drawn |
| `heap.c` | one frame of the cards scene with every buffer taken from one `lh_memory_heap_t`: what each item takes, what the recording allocates, and what is left of the machine's 64 KB |
| `probe.c` | the list's shape and the cost of each brick in cycles, measured inside one active-display window and without the frame counter |
| `ports.c` | the port half of the chain against a real VDP: CRAM, the tileset, a transfer of three budgets, `screen_fill`, a map flush — each read back from the chip |
| `blend.c` | a 110 x 96 target in Work RAM: opaque pattern fill, span blend, pixel blend, a whole play |
| `beam.c` · `scene.c` · `cards_expected.{h,c}` | not ROMs of their own: the beam positioning, the scene and the frozen cards expectation the stands link |

The tests: `lh_test_megadrive` (`test/CMakeLists.txt`, 63 tests) covers the tile, the CRAM colours
and the byte address of a colour, the tileset, the upload's budget fields, the blank its bytes belong
to, the lines a blank has left and `reserve`, the VDP's status bits and command builders, the beam's
line from the HV counter, the map backend's cells, its cell-aligned damage and flush size, and the
frame host. What
it cannot reach, the comment above the
target now says: `frame.c` writes the 68000's status register in assembly and does not compile on a
host, and the port functions of `cram.c`, `screen.c`, `upload.c`, `vdp.c` and `draw/map.c` only mean
something against the chip — they are checked in the emulator by `ports.c`.

## 4. Where it stands against the budgets

The budgets (`drawing.md` section 9): a changed label within **one** frame, the first full frame
within **ten**.

| Scene | Pixel path (history) | Map path, piece 320 x 224 (history) | Map path, measured now | Cells that differ |
|---|---|---|---|---|
| cards, full frame | 17 frames | 5 frames | 4 frames | 462 of 1120 |
| cards on the 8-pixel grid, full frame | 14 frames | 5 frames | 3 frames | 0 of 1120 |
| one changed label | 2 frames | 2 frames | 1 frame | 0 |
| cards scrolled by 8 pixels | — | — | 4 frames | 376 of 1120 |
| cards scrolled by 8 pixels, by copy | — | — | 1 frame (144 lines) | 0 of 1120 |

The full frame is inside its budget on the map path, and so is the label: it costs one frame. The
map path's price is fidelity off the grid (a rectangle is rounded out to whole cells) and a
whole-map DMA for a small change. The pixel column is history since S1; the map columns are the
only numbers that matter. The 462 cells are the contract since S4 was closed (2026-12-07), not a
defect: the backend rounds a rectangle out to whole cells, a caller may rely on it, and exact edges
off the grid are not planned.

The 320 x 224 column was measured with a piece as large as the screen (`drawing.md` step 6b.3),
before the stands' frame-counter read was corrected in S3: every `frames_*` in it is one frame and
262 lines high, and it has not been measured again. The "measured now" column is the stands as
they have been since S3b — no piece at all, the frame entering the map backend directly — and gives
4 / 3 / 1 frames, five runs identical, 0 cells differing on the grid and on the label. The full
frame has six frames of room against its budget of ten.

What the label used to pay was not a frame but a wait: its play crossed a blank start and the flush
waited for the next blank. S3b removed it — the flush runs in the blank the play ended in — and the
label now costs 85 lines instead of 282.

A scroll is the third scene (`drawing.md` section 9), measured by `scroll.c` on 2026-12-08: it costs
a whole frame, 4 frames / 1,031 lines, and damage buys nothing on it. The union of the old ink and
the new ink of the twelve moved chunks merges into four rectangles over 1,053 of 1,120 cells — more
than half the screen — so the journal of `drawing.md` section 4 turns it into one rectangle for the
whole frame before the machine ever sees it. The same scroll done by copy — the map's rows moved one
cell row down and only the strip the scroll exposes played — costs 1 frame / 144 lines and reaches the
same picture cell for cell, after the root memory kernel's backward word path was measured and
fixed. The slice is S6 below.

The two-backends debt of `docs/cleanup.md` is paid: the pixel path is cut. `lh/core/draw/occlusion.h`
still has no host path in LH, so no frame of the engine goes through it.

## 5. The questions that are the owner's

No slice below starts before its question is answered.

**Q1 — Which backend survives? Answered 2026-12-07 (owner): the map path.** Cut by S1.

What the answer cost, and what it settled:

- the picture off the 8-pixel grid is no longer exact by construction — the 462 cells of the
  cards scene are the map path's own problem (S4), not a difference between two paths;
- a changed label sends the whole map, so the label budget (S3) is the map path's 4 KB DMA plus
  the play, and nothing else;
- the stands lost their second path: `cards.c` is deleted, and `compare.c` checks the map against
  frozen expected cells instead of against the pixel path.

**Q2 — Where does a frame enter the backend? Answered 2026-12-07 (owner): straight into the map
backend.** The composition is the one `draw/map.h` already documents — `machine -> converter
(palette: colour -> index) -> this backend` — and nothing in `lh/core` or in the Mega Drive backend
has to change for it. The recorder of ready fills and the piece player are the stands' choice, not
the tree's: no source under `src/lh/os/system/megadrive` reads `lh_draw_pieces_*`; the readers are
`bench/megadrive/{compare,probe,label}.c` and the core tests. What it takes out of the probe's
window of 42,859 cycles: the piece player whole — 11,318 cycles, 24 lines — and the push of three
fills into the array, 3 × 1,142 = 3,426 cycles. The cells phase stops being a phase: the map
backend draws its cells inside the play. One condition: the backend has no `begin` slot (`draw/map.h`
fills one slot), so it does not know the damage and its round-out to whole cells can leave the
frame's region; S3b gives it a `begin` that keeps the cell-aligned damage.

**Q3 — Do pieces stay? Answered 2026-12-07 (owner): in the core, out of the map path.** Pieces
exist for a backend that keeps a piece — memory, the processor's cache, threads. The map backend
keeps the whole map in RAM and sends it in one DMA, so pieces do not apply to it, and after Q2 the
stands stop using them too. `lh_draw_pieces_*` and its tests stay: a general mechanism, not a debt.
`LH_MEGADRIVE_PIECE_WIDTH` / `_HEIGHT` (`cmake/platform/megadrive/megadrive.cmake`) lost their last
reader and went in S3b.

**Q4 — Which budget first, and which scene next? Answered 2026-12-07 (owner): no budget is
violated, so fidelity next — and the scrolled list after it.** The label costs 1 frame against a
budget of 1, the full frame 7 against 10; the only wrong thing is the picture, 462 of 1120 cells
(S4). The label's wait is a price, not a budget breach, and S3b removes it cheaply, so S3b goes
first and S4 follows; S4 may also go first, S3b does not depend on it. The next bench scene is
`drawing.md` section 9's list scrolled by 8 pixels (S6): the scene where damage and "what changed"
become real, and it needs no new primitive. Rounded corners and text need primitives in
`lh/core/draw` and are not this page's work.

**Q5 — A damage-driven upload of the map. Answered 2026-12-07 (owner): yes, after S4 — and not for
the wait.** The wait does not need it (S3b). What it buys: slack — 16 bytes instead of 4096 is a
tenth of a line instead of 22, so a flush may start anywhere in a blank instead of no later than
line 18; and budget — a small run fits in a blank whose budget is half used, where a second 4 KB
run does not. What it costs: the map backend keeps a journal of the cells it writes, and `flush`
sends ranges (VRAM address = plane + 2 × cell, one run per contiguous stretch of a row). It does
not touch the record and cells phases, which are 74 lines against a 16-line budget.

**Q6 — Does a stand's arena grow into the room its measured stack leaves? Open.** `heap.c` (S7)
measures its own stack: the deepest word it writes lies 1,172 bytes below the top of RAM and 6,854
bytes above `.bss`. The arena could therefore be 63,686 bytes (62.2 KB) with 512 bytes still between
`.bss` and that word, against the 57,344 it is today. Nothing in the tree needs the larger arena —
the frame takes 5,824 bytes and a whole screen of tiles fits in what is free — so it stays where it
is until a stand asks for the room.

## 6. The slices

Each slice is a checkpoint: it builds, its tests pass, it is measured before and after, and the
numbers go into `drawing.md` and `CHANGELOG.md`.

### S0 — The decisions of section 5

No code. Q1–Q5 are answered (2026-12-07); their answers fixed which of S2–S7 apply and in which
order.

### S1 — Cut the pixel path — done 2026-12-07

Goal: one drawing backend in the tree, and the two-backends debt of `docs/cleanup.md` paid.

What went:

| Went | Why |
|---|---|
| `draw.h`, `draw.c`, `draw/fields.h` | the pixel backend itself; its only callers were `cards.c` and `compare.c` |
| `screen`: `get_tile_index`, `get_tile_address`, `map` | called by `draw.c` and the stands only; the map path uses the constants and `screen_fill` |
| `tiles`: everything but `TILE_SIZE`, `TILE_PACKED_SIZE` and `get_pair`, and with them `tiles/fields.h` and `tiles/order.h` | `draw/map.c` and `tileset.c` keep those three alive; the buffer, its fills, offsets and orders had no caller left |
| `bench/megadrive/cards.c` and `cards.gdb`, its ROM target, and `test/.../screen.cpp` plus the trimmed parts of `tiles.cpp` | their subject was the pixel path |

What stays: `upload`, `tileset`, `cram`, `color`, `frame`, `vdp`, `draw/map`, the three survivors
of `tiles`, and the portable `lh/core/draw/pieces.h` — the map stand plays through it.

The picture check: `compare.c` plays the same three lists as before — same machine, same
recorder of ready fills, same piece player, same map flush, same VRAM read-back — and compares
the 1120 cells of the screen against three frozen `const lh_u16_t[1120]` tables
(`expected_cards`, `expected_grid`, `expected_label`). The tables were generated once on the host
by this very backend, so they are data and not a second implementation of the cell logic. The
check is stronger than before for the label phase, which used to compare only the label region.

Verified: host build clean, `ctest` 31 of 31, `lh_test_megadrive` among them; the Mega Drive ROMs
link in WSL (`dma`, `compare`, `blend`); `clang-format --dry-run -Werror` clean on every changed
file.

**Measured in BlastEm 1.0.0** (H40, NTSC, the stand's 320 x 8 piece, five runs on 2026-12-07):
`frames_cards_map` 8, `frames_grid_map` 8, `frames_label_map` 2, and `cells_differing_cards` /
`_grid` / `_label` all 0 — the frozen expectation is what the map path draws on the 68000. Those
three frame counts were read inside the frame counter's lag window and are one frame high each;
S3 corrected the read, and the same stands now give 7 / 7 / 1. The comment in `compare.c` claimed
5 / 5 / 2 frames: that is what a piece as large as the screen measured in `drawing.md` step 6b.3,
not what this stand's piece gives, and the comment now carries the measured numbers.

Left over: the throwaway generator of the tables (`build-test/gen_expected_cells.c`) is untracked
in a build directory — whether it is kept as a tool or only its provenance comment stays is the
owner's call.

### S2 — The backend under test — done 2026-12-07

Goal: every public function of the map backend's chain has a test, and whatever cannot run on the
host says so instead of being silently absent.

The arithmetic was split out of the port functions as public bricks, and the port writes got a
stand of their own:

| Brick | File | What it took out |
|---|---|---|
| `lh_os_system_megadrive_upload_get_part` | `upload.h` | the `min(bytes, blank run)` cut inside `upload_send` |
| `lh_os_system_megadrive_upload_has_room` | `upload.h` | the "does it still fit in this blank" test inside `upload_reserve` — and it cannot overflow, where `used + bytes <= budget` could |
| `lh_os_system_megadrive_draw_map_get_flush_bytes` | `draw/map.h` | `cell_count * 2` inside `draw_map_flush` |
| `lh_os_system_megadrive_cram_get_address` | `cram.h` | `index * 2` inside `cram_write_colors` |
| `lh_os_system_megadrive_vdp_get_cram_read_command` | `vdp.h` | new: the read side of the CRAM command, what reads back the colours that were written |

`tileset` needed no split — `build` and `get_tile_index` were already tested, and `tileset_send`
is pure delegation.

Host tests, `lh_test_megadrive` from 15 to 26 tests: `vdp.cpp` (new — the status bits and the
command builders), `cram.cpp` (new), `upload.cpp` (the parts a transfer is cut into, what a blank
has left, an over-budget blank has room for nothing), `draw_map.cpp` (a flush is two bytes a cell).
`cram.c` joined the test target, and the comment above the target now states what is absent and
why.

The emulator stand `bench/megadrive/ports.c` (`ports.gdb`, its own ROM) does what only means
something against the chip: writes a CRAM line and three colours at an index that is not zero,
sends the tileset, sends a 20 000-byte transfer (three budgets), fills a plane through the data
port, draws a rectangle and flushes the map — each read back from the VDP and counted. That covers
`cram_write_colors`, `tileset_send`, `upload_reserve` / `upload_send`, `screen_fill`,
`draw_map_flush` and the VDP's own reads, writes and DMA.

Verified: host `ctest` 31 of 31; the four ROMs link; `clang-format --dry-run -Werror` clean on
every changed file. `compare`, five runs in BlastEm 1.0.0: `frames_cards_map` 8,
`frames_grid_map` 8, `frames_label_map` 2, `cells_differing_*` 0 — unchanged from S1, and one
frame high each for the reason S3 found; with a settled read the same stands give 7 / 7 / 1.
`ports`, five runs: every differing count 0, `upload_frames` 3, `flush_bytes` 4096, identical in
all five.

Still without a test of its own: `frame.c`. Its two functions are a read of the counter the
startup's vertical blank handler keeps, and a write of the 68000's status register in assembly —
the file does not compile on a host. Every stand counts frames through the former.

Not run: `check-layout.py`, `check-includes.py`, `check-decls.py`, `check-extern-c.py` and
`check-levels.py` live in the Authum repository and are not in this workspace.

### S3 — The label inside one frame

Goal: a changed label costs one frame, not two.

**The goal was already met before the slice began, and the slice spent itself finding that out.**
The "two frames" was the stands' frame counter, not the engine. The counter is kept by the
level-6 interrupt (`crt0.s`, `_vblank`), and the status flag rises before the 68000 takes the
interrupt, so a counter read in that window is one frame behind the beam. `elapsed_scanlines`
(`label.c`) computes `f1 * 262 + phase(hv1) - (f0 * 262 + phase(hv0))`, so a stale `f0` adds
exactly 262 lines and one frame to every figure taken from it. That inflated the flush (284
instead of 22) and the record phase (311 instead of 49) alike, and the whole plan of this slice
was built on the second of those numbers.

What was fixed: `bench/megadrive/compare.c` and `bench/megadrive/label.c` now take every counter
read two lines into the blank (`wait_blank_settled`, HV counter only), so the interrupt has run.
The price is two lines of the blank's 38: a play measured there starts two lines in, and `lines_*`
counts from there. `bench/megadrive/probe.c` was corrected as well — its windows now start at the
first line of the active display (`wait_active_start`), it calibrates its own harness
(`cycles_per_call` 132), and each copy measurement carries its own wrap flag.

Honest numbers, BlastEm 1.0.0, H40 NTSC, a 320 x 8 piece, five runs identical in every stand:

| phase | frames | lines |
|---|---|---|
| grid scene, whole play (control) | 7 | 1853 |
| **label, whole play** | **1** | **282** |
| machine → converter → recorder of ready fills | 0 | 49 |
| piece player → map cells | 0 | 25 |
| flush (whole-map DMA and any wait) | 1 | 204 |
| flush called inside a blank | 0 | 22 |
| flush called from the first line of active display | 1 | 245 |

Three fills are recorded and 8 cells change. `compare`: `frames_cards_map` 7,
`frames_grid_map` 7, `frames_label_map` 1, `cells_differing_cards` / `_grid` / `_label` all 0.
`ports`: every differing count 0, `upload_frames` 3, `flush_bytes` 4096.

What the numbers say:

- **The label is inside its budget.** 282 lines and one blank start crossed. What it still pays
  is not a frame but a wait: record and cells take 74 lines and the blank lasts 38, so the flush
  waits about 182 lines for the next one.
- **The flush is sound.** Called inside a blank it goes at once — 0 frames, 22 lines, five runs.
  `upload_reserve` goes inside the scanline it waited for; the 284-line figure was the counter.
- **The record phase is 49 lines, not 311**, and 46% of it is the walk over chunk headers and their
  ink tests.

The root that was fixed, and what it was worth:

`lh_memory_std_copy_words` peeled with `(d | s) & (w - 1)` — "both are word-aligned". When the
two sides' alignments differ, stepping them together keeps them apart, so the peel never ended
early and the whole copy ran one byte at a time with the test repeated per byte. The same defect
was in `lh_memory_std_rcopy_bytes`, `_compare_bytes`, `_rcompare_bytes` and `_xor_bytes`. On the
cartridge `memcpy` **is** `lh_memory_std_copy_words` (`cmake/platform/megadrive/memory.c:100`), so
every compiler-emitted struct copy paid it. `copy_words` now tests `(d ^ s) & (w - 1)` and hands
a mismatched pair to a new public brick, `lh_memory_std_copy_mismatched`
(`include/lh/core/memory/std.h`), which walks two bytes at a time while the parities agree and one
byte at a time when they do not; it is `LH_ATTRIBUTE_NO_INLINE` so `copy_words` stays small enough
to inline. `copy_bytes`'s non-x86 branch now delegates to `copy_words` instead of duplicating the
tiers. Measured (probe, harness 132): a 20-byte copy with the source two bytes off a word boundary
1603 → **1153** cycles; `lh_array_push_back` of one fill 1967 → **1274**. The one-byte-off case is
1759 cycles — its window used to wrap, because the repetitions were calibrated for the aligned
path, which is about three times cheaper; it is a real number now. **The label did not move**: the
record window went 62 → 63 lines and the whole play stayed at 281. Tests: two new GoogleTests in
`test/src/lh/core/memory/std.cpp` (every size against every mismatched offset pair, and that
`copy_words` hands over only mismatched pairs); `lh_test_memory` 319 tests, `ctest` 31 of 31. The
new test caught a real bug in the first version of the fix — the odd-byte peel was not guarded by
`n > 0`, so a zero-length copy wrote a byte.

What `upload_reserve` requires, and the target it sets:

At the moment of the call: the beam in the vertical blank — asked of the HV counter, see below — and
`used + bytes <= budget`. It does **not** require the DMA to fit in what is left of the blank —
`has_room` compares against a whole blank's budget (7168 bytes), and `used` is reset only when
`reserve` itself waits. Measured in `dma.c`: a 4096-byte run takes about 20 of the blank's 38 lines,
so it overruns the blank when it starts later than blank line 18, and `reserve` does not prevent
it. The play starts at blank line 2, so the flush must start by line 18: **record + cells ≤ 16
lines**. Today they are 49 + 25 = 74 lines in the stand's own metric, and 87 lines / 42,859 cycles
in the probe's single window — a gap of 58 to 71 lines, a 78 to 82% cut.

A second blocker stands beside it: the upload's budget does not belong to the blank the beam is
in. `used` is reset only when `reserve` itself waits, so the label stand's grid play leaves `used`
at 4096 of 7168 and `has_room(4096)` is false in the label play whatever the beam does — the
label's flush would wait a frame even if record and cells ended inside the blank. The beam
predicate below does not change that. It does make the other half answerable: `get_vblank_phase`
says how far into the blank the beam is, so an upload could refuse a run that cannot finish before
the blank ends. That is a behaviour change, and it is the owner's call.

The blank is read from the beam, not from the status flag:

Status bit 3 is the latched vertical-interrupt flag: the VDP sets it when the blank starts and
**clears it when the status register is read**. It is a latch for the interrupt, not a level that
says where the beam is. Everything in the backend asked it the beam question anyway —
`lh_os_system_megadrive_vdp_is_vblank`, `wait_vblank_start`, `upload_reserve`, and the stands'
`wait_vblank_end` — so on real hardware any earlier read of the status port made `upload_reserve`
believe the beam had left the blank and wait a whole frame, and the stands' wait for "the first line
of the active display" returned at once. BlastEm keeps the bit set across reads, which is why every
measurement here looked right.

The beam's position now has a read-safe home in `vdp.h`, as pure functions of an HV word:
`lh_os_system_megadrive_vdp_get_beam_line` (the beam's line, 0..261, undoing the V counter's jump
from `0xEA` back to `0xE5`), `lh_os_system_megadrive_vdp_is_beam_in_vblank` and
`lh_os_system_megadrive_vdp_get_vblank_phase`, with the geometry constants
`LH_OS_SYSTEM_MEGADRIVE_VDP_LINES_PER_FRAME` (262), `_VBLANK_START_LINE` (224) and `_VBLANK_LINES`
(38). `upload_reserve` and `wait_vblank_start` ask the beam; the stands' waits and `dma.c`'s fit
test go through the same bricks. The old names said something false and are renamed:
`LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_VBLANK` → `LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_VINT`, and
`lh_os_system_megadrive_vdp_is_vblank` → `lh_os_system_megadrive_vdp_is_vint_flag_set`.

A limit of the new bricks, found while testing them: the V counter **repeats**. `0x00..0xEA` is 235
lines and `0xE5..0xFF` is 27, so `0xE5..0xEA` occur twice per frame, at lines 229..234 and again at
235..240, and one HV word cannot tell the two passes apart. The tree keeps the formula that picks
the later pass, so no number moved: a sample in the first pass reads six lines late, and the line
never reads 229..234. Both passes are inside the blank, so `is_beam_in_vblank` is exact; only
`get_vblank_phase` can step backwards five lines at the `0xEA` → `0xE5` jump, which the stands'
`wrapped_*` flags inherit.

What the change costs in the emulator: nothing in the picture and nothing in a whole play.
`compare` and `ports` are unchanged; `label`'s whole-play figures are unchanged (grid 7 / 1853,
label 1 / 282, record 0 / 49, flush 1 / 204) and two sub-window line counts moved by one
(`lines_label_cells` 26 → 25, `lines_flush_wait` 246 → 245); `probe`'s window totals are unchanged
and its per-brick cycle figures are 1 to 6% higher, because the windows now start a few cycles
later — a temporary experiment that put the probe's own wait back on the status port restored the
old figures exactly.

Where the record phase goes (probe, one active-display window, 30,153 cycles = 63 lines). Every row
is a figure the stand printed, less the 132-cycle harness; the command read is derived from the
whole-list walk, which reads 13 headers and 49 commands in 58,408 cycles:

| part | cycles | share |
|---|---|---|
| 13 chunk headers (851 − 132 each) | 9,347 | 31% |
| 13 ink tests (469 − 132 each) | 4,381 | 15% |
| 5 command reads (≈834 each, derived) | 4,170 | 14% |
| 5 commands measured and cut (`try_run_command`, 1,178 − 132 each) | 5,230 | 17% |
| 3 fills converted and pushed (1,789 − 132 each) | 4,971 | 16% |
| not attributed: machine loop, reader init, chunk skip, `begin` / `end` | ≈2,054 | 7% |

The 13 headers and their ink tests are 46% of the phase, and 11 of those 13 chunks are never
drawn: the label's damage (80, 72, 64, 8) meets 2 chunks and 5 commands of a 793-byte list of 13
chunks and 49 commands. The bricks themselves are honest — the 68000 code of
`lh_draw_reader_try_read_chunk` has no division, no 64-bit arithmetic and no un-folded getter
chain (851 cycles for a 12-byte header, 132 of them the harness), and `lh_math_rect_intersects`
is 40 instructions, 469 cycles measured. The cost is structural: the list format has no index, so a
chunk that will be skipped still costs its header.

What would actually reach the target is therefore not a root, and not the three decisions this
slice first assumed. The budget of "record + cells ≤ 16 lines" was derived from where the stands
start the play — blank line 2. But the play writes only RAM: nothing touches VRAM before the
flush. A play may start in the active display and end inside a blank, so its length is not what
decides the wait. What decides it:

- **the upload must know which blank it is in.** `used` is reset only when `reserve` itself waits
  (`upload.c`), so after the grid play `has_room(4096)` is false whatever the beam does, and the
  label's flush waits a frame even from inside a blank;
- **a transfer must fit in the lines the blank has left.** `upload.h` already promises that "a run
  that fits in what is left of the blank goes at once"; `reserve` asks only whether the beam is in
  a blank and whether the budget has room. The rule is `bytes × 38 ≤ lines_left × budget`: 4096 ×
  38 / 7168 = 21.7, the 22 lines the stand measures for a flush inside a blank;
- **the play is started so that the flush has the blank it needs.** S3b measured it: the label play
  takes 57 lines and starts at line 163 of the frame, so it ends two lines before the blank starts;
  the flush is called there, waits for the blank's first line and runs its 22 lines in it. That is
  82 lines and one blank start crossed, instead of 282 lines and two. Zero frames is not reachable
  at this length: the frame counter counts blank starts, and the blank the flush needs begins after
  the play.

An index of chunks and Q5 are not needed for any of that. The index shortens a play — 11 of 13
chunks cost 11,616 cycles to be skipped — which matters when a play no longer fits in a frame, the
full frame, and is measured after Q2. Q5 gives the slack that makes the start point unimportant.

Open and unverified:

- The blank is read from the beam now, so the upload no longer depends on a flag that hardware
  clears. What is still unverifiable without a console: that status bit 3 really is cleared by a
  read of the status port — the documented reason for the change, which BlastEm does not do — and
  that the HV predicate and the flag agree at the blank's edges on a real VDP.
- `get_beam_line` is not injective over a frame (the V counter repeats `0xE5..0xEA`), so a
  sub-window figure whose endpoint lands in the first pass can be wrong by up to six lines, and
  the stands' `wrapped_*` flags inherit that.
- Whether a transfer must fit in what is left of the blank is decided and built (S3b): the bricks
  make it computable, and `upload_reserve` asks it.
- That a play may run in the active display follows from the code — nothing writes VRAM before the
  flush — and S3b measured it: the label play runs from line 163 to line 220, inside the active
  display, and the flush that follows it goes in the blank after it.

Done when `frames_label_map` is 1 in five runs with no differing cell — **met**, and met by the
measurement being corrected rather than by the engine being changed. Removing the wait itself is
not this slice's lever; it is S3b.

Verified: host `ctest` 31 of 31; the six ROMs link; `clang-format --dry-run -Werror` clean on
every changed file; five runs each of `label`, `compare`, `ports` and `probe`, identical in every
run; no `blastem` or `gdb-multiarch` process left.

### S3b — The flush goes in the blank the play ends in — done 2026-12-07

Goal: a changed label costs no frame: the flush runs in the blank the play ended in.

Three things, in this order:

1. **The upload knows its blank.** `used` belongs to the blank the beam is in. A blank's identity
   is the frame counter read once the blank has run two lines — the counter lags a frame inside the
   first cycles of a blank, the root S3 already fixed in the stands — and a blank that is not the
   one counted starts at `used = 0`. Tests: a fresh blank takes a whole budget, the same blank does
   not take it twice.
2. **A transfer fits in the lines that are left.** `reserve` refuses a run that cannot end before
   the blank does, by `bytes × 38 ≤ lines_left × budget`, and waits for the next blank instead.
   `get_vblank_phase` and `get_beam_line` can step back five lines at the V counter's repeat, so
   "lines left" needs a monotone source: the largest phase seen since the blank started, or a
   margin of five lines. With the margin a 4 KB flush must start no later than blank line 11.
3. **The stands start the play so that the flush has the blank it needs**, and — Q2 — enter the map
   backend directly: `machine -> converter -> map backend`, with a `begin` slot that keeps the
   cell-aligned damage. The recorder of fills and the piece player left the map path, and
   `LH_MEGADRIVE_PIECE_WIDTH` / `_HEIGHT` went with them.

Done when the flush no longer waits a frame for its blank and no cell differs, in five runs, with
the play and the flush measured apart — **met**. `frames_label_map` is 1, not the 0 this slice
first wrote down: the frame counter counts blank starts, and the blank the flush needs begins after
the play, so one step of the counter is the floor at this length and zero frames is not reachable.
What the slice took out is the wait: 282 → 82 lines for the play and the flush together, 204 → 25
lines for the flush alone. Cutting a transfer by the lines a blank has left (2026-12-07,
`lh_os_system_megadrive_upload_get_blank_run`) took three lines back — 85 and 28 — and the frame
counter still says one frame.

Measured in BlastEm, five runs each, identical within every stand. `label`: the grid control 3
frames / 769 lines; the label 1 / 85, of which the play 0 / 57 and the flush 1 / 28;
`label_start_line` 163, `flush_start_phase` 260, `cells_changed_label` 8; a flush called two lines
into a blank 0 / 25, the same flush after a read of the status port and of the budget 0 / 25, a
flush called from the first line of the active display 1 / 245. `compare`: 4 / 3 / 1 frames, every
`cells_differing_*` 0. `ports`: every differing count 0, `upload_frames` 4, `flush_bytes` 4096.
`probe`: the list is 793 bytes, 13 chunks and 49 commands, of which the label's damage draws 2
chunks and 5 commands.

The flush figures were 82 / 25 and 23 / 24 until the transfer was cut by the lines a blank has left
(2026-12-07): the run of a blank is computed once a part, and that costs three lines of a flush
whose start sits two lines before the blank. The three lines are the price of the cut; a
formulation that asked the rule of the lines first lost the frame (2 frames / 344 lines), because
the rule's overflow check divides by the budget.

What the measurement says about the length of a play — the slice's real finding:

- **A play's length is a property of the compilation, not only of the list.** The same play of the
  same list over the same damage takes 57 lines in `label.c` and 71 in `probe.c`. Not the beam: 71
  from the first line of the active display, 77 from line 163. Not the state of the map: 71 after a
  play of the whole scene, 71 after the tileset is sent. Not the form of the call: 71 through a
  `volatile` pointer and 71 called directly. The compiler: in `label.elf` the whole chain is inlined
  into `lh_draw_machine_play`, 1,604 bytes, and `try_run_command`, `try_run_chunk`,
  `reader_try_read_chunk`, `reader_try_read_command`, `math_rect_intersects` and `try_play` have no
  symbol at all; in `probe.elf` they are separate functions, because the stand measures them
  through `volatile` pointers and takes their addresses. The difference is 6,840 cycles, 14 lines.
- **`LABEL_PLAY_LINES 72U` is the stand's own number, not a bound.** It is 57 plus a 15-line slack.
  A composition compiled the way `probe.c` is would play 71 to 77 lines, with a slack of one line or
  none, and `reserve` could refuse its flush and lose the frame.
- **A play that crosses the start of a blank pays for the level-6 interrupt**: 71 lines from the
  first line of the active display, 77 from line 163, where the play runs 16 lines into the blank.
- **A wrapped window can read as a short one.** `probe.c` reported `cycles_per_run_command` = 349
  with `wrapped_run_command` = 0: 32 repetitions of a step that costs about 4,350 cycles need 285
  lines, and a window is the 224 lines of the active display, so the block ran past a whole frame.
  The `wrapped_*` flags compared the phase alone, which is ahead again after a whole frame. The
  stand now asks `window_wrapped` — the phase falling back, or a whole frame elapsed — and repeats
  the command step 8 times: 4,356 cycles, no wrap.
- **The per-brick figures move with the build.** Between two builds of the same tree, differing
  only in the stand's wrap detector, `cycles_per_header` went 851 → 823 and `cycles_per_map_fill`
  2,178 → 2,201. They are a property of the compilation as much as of the brick, and every change
  to the code asks for a new measurement.

Open: the frame host will need a bound for a play's length, not a measurement — two stands already
disagree by 14 lines about the same play; the five-line margin of "lines left" is not checked on
hardware.

### S4 — The full frame off the grid — closed 2026-12-07

Goal: the cards scene draws the cells it should, or the difference is accepted and written down
as the backend's limit.

**Owner's decision (2026-12-07): the rounded-out edges are the contract.** The limits `draw/map.h`
states stay as they are, and a caller may rely on them: a list on the 8-pixel grid is drawn exactly,
a list off it is drawn a whole cell wider. The 462 cells of the cards scene are the map path's
answer, not a defect, and `bench/megadrive/compare.c`'s `expected_cards` — generated by the backend
itself, so it already holds the rounded picture — is what the backend promises. The three
measurements below are why: exact edges cost 368 frames written straightforwardly and 54 frames
written for speed, against 4 today and a budget of ten.

This is where the 462 cells live. The hybrid of 2026-12-04 was tried and rolled back
(`drawing.md` step 6b.2): it kept pixels for the cells an edge crosses and colour for the rest,
and lost — 22 frames against 17, because 216 DMAs replaced 40. Whatever is tried here is
measured against that, and against the map path's 5 frames.

**Step 1 — what exact edges would cost — measured 2026-12-07.** `bench/megadrive/fidelity.c`
plays the cards scene the way `compare.c` does and counts, cell by cell, the picture the list asks
for — the fills read from the stored list by the reader and placed by the state, the two bricks the
machine itself uses — against the map the backend really left. Five runs, 42 counters, identical to
the unit; every number below was also re-derived from the stand's own dumps.

- **Coverage.** Of the 1,120 cells, 658 are one solid colour and 462 are more than one; none is left
  uncovered. The map the backend left differs from the picture in the same 462 cells, counted from
  the other side.
- **Tiles.** Exactness needs 83 different 8 x 8 pictures, 76 of them not solid: 47 with two colours,
  23 with three, 6 with four. Those 76 serve all 462 cells; 36 are needed by exactly one cell and 61
  by three or fewer.
- **Upload.** A blank offers 33 lines once the five-line margin is off, which is a run of 6,224
  bytes. The 76 tiles are 2,432 bytes — 13 lines, one blank, and they still go at once from any line
  up to 20 of a blank. Together with the plane's map (4,096 bytes today) a frame would send 6,528
  bytes, which needs 35 lines: more than a blank has, so it is two runs and two blanks. The upload
  cuts a transfer by that run (`lh_os_system_megadrive_upload_get_blank_run`) — until 2026-12-07 it
  cut by the budget alone, which would have sent the 6,528 bytes as one run.
- **The pairs do not help.** A pair — a colour and the part of a cell it covers — costs 81 tiles
  instead of 76 and still leaves 63 of the 462 cells undrawn (57 need two pairs, 6 need three),
  because a cell names one tile.
- **Today.** The same scene costs 3 frames / 821 lines for the play and 1 frame / 210 lines for the
  flush: 4 frames / 1,031 lines together — the split the tree reads since the scroll stand changed
  the recorder (S6, 2026-12-08). It read 820 / 211 after the frame host and the shared bench
  sources, 816 / 215 before them, and neither the frame nor the total ever moved.

So the send fits the budget of ten frames: the tiles take one blank, and one more if they go in the
same frame as the map. **What is not measured is the play** — choosing the tile of a cell and
building 76 tiles in RAM. That work decides whether the six frames of room against the budget are
enough, and it is step 2.

**Step 2 — what the play would cost — measured 2026-12-07, re-measured 2026-12-08.**
`bench/megadrive/exact.c` does in RAM, for every one of the 1,120 cells, the work an exact-edge play
would have to do — the pieces of the cell, its 8 x 8 picture, the tile the cell names, the tiles
that are not solid built into a buffer — and measures the four phases apart, the way `probe.c`
measures the bricks of a play. Five runs, 68 counters, identical to the unit; the sums were
re-derived from the stand's own log.

| | today | with exact edges |
|---|---|---|
| play | 3 frames / 818 lines | 366 frames / 95,906 lines |
| flush | 1 frame / 213 lines | 2 frames / 493 lines |
| frame | 4 frames / 1,031 lines | **368 frames / 96,399 lines** |

The flush side is what step 1 predicted: the tiles and the map together take two blanks. The play
is not: 46.8 million cycles, 85.8 % of it in collecting the pieces of a cell and painting its
picture, 13.3 % in looking the picture up, 0.6 % in building the 76 tiles and 0.4 % in writing the
map cells. The count of the scene agrees with step 1 to the unit — 658 solid cells, 462 mixed, 76
tiles, 2,432 bytes, and the 76 tiles serve exactly the 462 cells. The four phases add up to 46,802,564
cycles and one reading around the whole loop gives 46,258,008, 1.16 % apart. The figures are the
stand's of 2026-12-08, after the frame host and the shared bench sources: the frames and the lines
of the table did not move, and the cycle totals of 2026-12-07 were 46,470,868 and 46,258,496.

**The number is an upper bound of this implementation, not a floor.** The paint loop calls the
pieces' accessors once a pixel, every cell scans all 49 fills for the ones that touch it, and the
look-up is a linear search that compares 64 bytes a picture. A play that fits the six frames of room
would have to bring 41,788 cycles a cell down to about 685 — sixty times less — which means
hoisting the bounds, walking the fills once instead of once a cell, and telling pictures apart by a
key instead of by their bytes. None of that is measured here, and the stand does not say it cannot
be done: it says the straightforward way is two orders of magnitude over the budget.

**Step 3 — what a play written for speed would cost — measured 2026-12-07, re-measured 2026-12-08.**
`bench/megadrive/exact_fast.c` does the same work as `exact.c` with the four things a competent
implementation would do otherwise: the fills are walked once for the scene and their pieces appended
to the cells they touch, the insets are read once a piece, the pictures are told apart by a key folded
from the cell's pieces (a 256-slot open-addressed table, 386 confirms, none wrong), and a solid cell
names the tileset's tile without a picture. Five runs, 84 counters, identical to the unit; the sums
were re-derived from the stand's own log.

| | today | `exact.c` | `exact_fast.c` |
|---|---|---|---|
| play | 3 frames / 818 lines | 366 / 95,906 | **52 / 13,613** |
| flush | 1 / 213 | 2 / 493 | 2 / 518 |
| frame | 4 / 1,031 | 368 / 96,399 | **54 / 14,131** |

The work the play adds is 6,006,448 cycles — 12,308 lines, about 47 frames — against the six frames
of room, about 767,000 cycles: **7.8 times over**, 5,362 cycles a cell where about 685 are available.
The four optimizations bought 7.8× (46,802,564 → 6,006,448). The phases are the piece lists
(2,309,216 cycles, 38.4 %), collect and paint (2,198,560, 36.6 %), the look-up (1,056,160, 17.6 %),
the 76 tiles (295,792, 4.9 %) and the map cells (146,720, 2.4 %); one reading around the whole loop
gives 6,099,024, 1.54 % apart. RAM is not the limit: 30,082 bytes of the 64 KB, 21,890 without the
pictures. The figures are the stand's of 2026-12-08: the frames and the lines of the table did not
move, and the cycle totals of 2026-12-07 were 6,032,000 and 5,385 a cell.

Two further steps are estimated, not measured: hoisting the column insets out of the piece walk
(about 900,000 cycles) and trusting the key instead of painting and confirming (about 1,800,000).
Even with both, about 3.3 million cycles remain — four times the room. What is left is mostly calls:
the memory kernels are out-of-line on the 68000 (`lh_memory_std_set.isra.0`, 210 bytes), so a paint
pays a call a row.

So the slice's answer: exact edges do not fit the budget of ten frames in any of the three shapes
measured, and what is left is not a constant factor away from it.

Done when either 0 of 1120 cells differ from the expectation, or the owner accepts the
rounded-out edges and `draw/map.h`'s stated limits stay as the contract. **Closed 2026-12-07 on the
second half:** the limits are the contract, the 462 cells are the map path's answer, and
`fidelity.c`, `exact.c` and `exact_fast.c` stay in the tree as the record of why — a later slice
that wants exact edges starts from those three measurements, not from nothing.

### S5 — A host path for a frame — closed 2026-12-07

Goal: a frame is played by an LH brick, not by a bench.

**What the slice built.** `lh/os/system/megadrive/frame/host.h`: one entity that owns the chain a
frame goes through — the map backend, the table of its slots, the palette, the converter, the
table of the converter's slots and the machine — and the flush that sends the plane's map to VRAM.
`init` takes only what the host does not own (the plane's map in RAM, the cell count, the plane
address, the tileset, the palette's colours and the DMA budget), so the six objects a stand wired
by hand became one. The API is two halves: `try_play` / `play` run the machine and touch no port,
so they mean something on any machine; `flush`, `try_frame` and `frame` send the map by DMA in
vertical blank. What a frame uploaded is asked of the bricks the host owns — `get_flush_bytes`,
and `get_map` for the upload's `used`, `blank` and `get_latest_phase`. The host keeps no state of
its own and reads the frame counter nowhere: a blank's identity needs that blank to have run
`LH_OS_SYSTEM_MEGADRIVE_FRAME_SETTLED_PHASE` lines, which is the caller's timing, not the host's.

**Tests.** `test/src/lh/os/system/megadrive/frame_host.cpp`, 15 cases on the host
(`lh_test_megadrive` 48 → 63): a list drawn through the host puts the tiles of its colours in the
cells its fills cover; a rectangle off the grid is rounded out — the S4 contract, asserted as the
contract; the map starts as the backdrop with nothing sent; a play over a region changes only the
cells inside it; a fill that misses the damage draws nothing; a colour of the palette becomes its
own index and a colour outside it the nearest one, a colour that is not mostly opaque is not
drawn; an empty list draws nothing; a broken list stops and keeps what it drew, and `play` dies
on it; `get_flush_bytes` is two bytes a cell; the getters hand out the owned members and the
chain is wired inside the host; the upload holds its budget; two hosts with different palettes
draw different indices from one list. The port half is not called there: it is the map backend's
flush and only means something against the VDP.

**Measured 2026-12-07.** The stands that play a frame through the machine call the host —
`compare.c`, `label.c`, `fidelity.c` — five runs each in BlastEm 1.0.0, one stand at a time:

- `compare` — the whole log identical to the log before the conversion: 4 / 3 / 1 frames, every
  `cells_differing_*` 0, `label_start_line` 163, `flush_start_phase` 258;
- `label` — the whole log identical: the grid control 3 / 769, the label 1 / 85 (the play 0 / 57,
  the flush 1 / 28), the other phases 0 / 25 and 1 / 245, 8 cells changed;
- `fidelity` — 40 of the 42 counters and all seven memory dumps identical; `lines_cards_play`
  816 → 821 and `lines_cards_flush` 215 → 210, while `frames_cards_*` stayed 3 / 1 / 4 and
  `lines_cards_map` stayed 1031. A control run of the stands before the conversion, in the same
  tree, printed 816 / 215 again, so the conversion moved the split and nothing else. The ±5 is
  the reading and not the work: the phase of a blank is not monotone — the V counter repeats
  `0xE5..0xEA`, so the phase steps back five lines at that jump (`vdp.c`, `upload.h`) — and the
  HV read between the play and the flush fell on the other side of the step. Five lines of extra
  work would have moved the sum. **Accepted by the owner 2026-12-07** as an artifact of the
  measurement. Re-read 2026-12-08, after the stands' helpers moved (below): the same two
  counters read 820 / 211 — the split again, one line the other way — with the frames and the
  frame's 1031 lines again unmoved, and 821 / 210 once the scroll stand changed the recorder (S6).

**The stands' shared helpers (2026-12-08).** The beam positioning — `wait_vblank_end`,
`wait_beam_line`, `play_start_line`, `elapsed_scanlines` — and the scene — the rectangles,
`record_cards`, `record_grid`, `set_up_screen` — moved out of the stands into two bench sources
that every ROM links: `bench/megadrive/beam.{h,c}` and `bench/megadrive/scene.{h,c}`. Seven
stands call them now — `compare`, `label`, `fidelity`, `probe`, `exact`, `exact_fast`, `blend`.
Measured against a fresh baseline on the same tree, five runs each, one stand at a time:

- `compare` (12 of 12 counters), `label` (19 of 19) and `blend` (9 of 9) — identical;
- `fidelity` — 40 of the 42 counters and all seven dumps identical, with `lines_cards_play`
  821 → 820 and `lines_cards_flush` 210 → 211 while the frames stayed 3 / 1 / 4 and
  `lines_cards_map` stayed 1031;
- `probe` — 9 cycle counters moved, by −730 … +2 cycles and at most −4.9 %; every line figure
  (71, 77, 545, 281, 217) is where it was;
- `exact` — 28 timing-derived counters (`cycles_exact_work` 46,470,868 → 46,802,564,
  `cycles_cell_average` 41,491 → 41,788) and `exact_fast` — 22 (`cycles_exact_work`
  6,032,000 → 6,006,448, `cycles_cell_average` 5,385 → 5,362); in both, every frame and line
  figure of the play and of the flushes stayed where it was.

Nothing in the picture, the frames or the lines moved; what moved is the cost of the same work,
now measured through a stand that calls the helper instead of carrying a copy of it. The cycle
figures of S4 above are the re-measured ones.

**Left open.** `ports.c` keeps a `set_up_screen` of its own: it writes only the VDP's registers
and shares nothing with the scene. `probe.c` keeps `record_grid_one_chunk`, which records the
whole grid scene as one chunk and is not the scene's recorder. The exact-edge stands `exact.c`
and `exact_fast.c` each still carry the picture's internals — the fill collection, the piece
walk, the key table, the snapshot and the read-back — and `fidelity.c` carries its own
`collect_fills` and `paint_picture`; they stay in the tree as S4's record, and the debt is
written down in `docs/cleanup.md`. `lh/core/draw/occlusion.h` is not in the host's chain: the
map path writes cells, and pieces are out of it since Q3.

Done when the stands call the brick and the numbers are the same or better. **Met:** frames,
picture and the whole cost of a frame are the same; the only difference is the play/flush split
of `fidelity`, above — and it is still the only difference after the helpers moved.

### S6 — The second bench scene: a list scrolled by 8 pixels — measured 2026-12-08

Goal: the third scene of `drawing.md` section 9 has a stand on the 68000, so that scrolling — the
case where damage and "what changed" matter — is measured and not guessed.

It needs the damage journal and the entity tree of `drawing.md` item 9 to be more than a bench
scene; until then it is a stand over a recorded list, as the cards scene is.

**What the slice built.** `bench/megadrive/scroll.c` and `scroll.gdb`, a ROM of its own, playing
through the frame host. Two lists are recorded by the scene entity's own recorder: the cards scene
as it stands, and the same scene recorded with a translate of 8 pixels around the cards — the cards'
own chunks unchanged, the ink measured by the canvas with the translate applied, which is what makes
the machine's skip test right for the moved picture. `lh_megadrive_bench_scene_record_cards` gained
a `shift` parameter for it, the way `bench/src/lh/core/draw/frame.cpp` records its scroll; with `0`
the list is byte for byte what it was, and `compare`, `label` and `fidelity` were re-run to prove
it — `compare` and `label` identical to their logs before the change, `fidelity` identical in 40 of
42 counters and all seven dumps, with the play/flush split one line the other way (`lines_cards_play`
820 → 821, `lines_cards_flush` 211 → 210, frames and 1031 unmoved). Eight pixels is one row of the
map's 8 x 8 cells, so the scrolled picture is the un-scrolled picture moved down one cell row.

**The journal the stand computes.** There is no journal brick in the core, so the stand takes the
ink of every chunk that draws from the two lists with the reader: a chunk whose ink is the same in
both did not move (the background), a chunk whose ink differs contributes the union of its old and
its new ink, and rectangles that share area merge the way a journal merges them. Measured: 12 chunks
moved, the union merges into **4 rectangles** — the four card columns — covering **1,053 of 1,120
cells, more than half the screen**, so `drawing.md` section 4 would turn the journal into one
rectangle for the whole frame. The machine takes one damage rectangle per play, so what one play
can do is the single rectangle that bounds the union: 306 x 218 at (8, 8).

**Measured in BlastEm 1.0.0, five runs, identical to the unit.**

| Frame | Play | Flush | Together |
|---|---|---|---|
| un-scrolled, whole screen | 3 frames / 834 lines | 1 / 197 | 4 / 1,031 |
| scrolled, union damage | 3 / 846 | 1 / 185 | 4 / 1,031 |
| scrolled, whole screen (control) | 3 / 849 | 1 / 182 | 4 / 1,031 |

The picture is checked every time: `cells_differing_scroll` 376 — how many of the 1,120 cells the
scroll changes — checked independently against `compare.c`'s frozen `expected_cards`, whose vertical
transitions count to 376 with row 0 all backdrop, so the scrolled picture is the plain picture moved
down one cell row and nothing else; `cells_differing_damage` 0 — the play over the union damage left
the same map as the play over the whole screen; `flush_bytes` 4096.

**What it says.** A scroll of this scene costs a whole frame: 4 frames / 1,031 lines, inside the
ten frames a full frame may take and far outside the one frame a changed label may take. Damage
buys nothing here — 846 lines against 849 for the whole screen, and the totals are identical,
because the flush waits for the next blank and the total is quantized to it. The reason is the
journal: more than half the screen changes, so it collapses to the whole frame before the machine
ever sees it. What would make a scroll cheap is not damage but the tools `drawing.md` section 4
lists — "scroll by copy", the old pixels moved and only the new strip drawn — and, for the flush,
Q5's damage-driven upload; neither is in the tree, and neither is added without a measurement that
asks for it.

**The scroll by copy (measured 2026-12-08, the second measurement of the slice).** A scroll of this
scene costs a whole frame when it is played again, so the same picture was reached the way
`drawing.md` section 4 names "scroll by copy": the plane's map's rows are moved one cell row down
inside the map the host draws into — one call of `lh_memory_std_move`, 3,968 bytes, the cells taken
through the map backend's own getters — then `list_scrolled` is played over the damage of the strip
the scroll exposes (row 0 of the cells: 320 x 8 at (0, 0)), and the whole map is flushed as every
frame does. The stand measures the frame twice: once to check it and to learn how long its copy and
its play take, once from the start line that puts the end of the two inside the blank its flush goes
at once in — line 47 when the frame was first measured, line 107 after the root memory kernel's
backward word path was fixed (below).

**Measured in BlastEm 1.0.0, five runs, identical to the unit.**

| Frame | Copy | Play | Flush | Together |
|---|---|---|---|---|
| un-scrolled, whole screen | — | 3 frames / 835 lines | 1 / 196 | 4 / 1,031 |
| scrolled, union damage | — | 3 / 846 | 1 / 185 | 4 / 1,031 |
| scrolled, whole screen (control) | — | 3 / 849 | 1 / 182 | 4 / 1,031 |
| **scrolled by copy** | 0 frames / 66 lines | 1 / 53 | 0 / 25 | **1 / 144** |

The picture is checked the way the other frames check theirs, and it holds: `cells_differing_copy`
0 — the map read back from VRAM after the copy frame against the full play of the scrolled list — and
`cells_written_outside_strip` 0, the strip's play wrote no cell it was not given. `copy_bytes` 3,968;
`flush_bytes_copy` 4,096.

The plain frame's play/flush split reads 835 / 196 where it read 834 / 197 before the copy frame was
added; its total, 4 / 1,031, and both scrolled frames did not move. The cause is the stand's own
shape, not the tree: `measure_frame` took the step parameter, and a second call site of the play and
flush bricks moves all three frames further (836 / 195, 845 / 186, 849 / 182), so the stand keeps
exactly one. It is the same artifact the `fidelity` split shows, and it is in `docs/cleanup.md`.

**What the copy says.**

- The same picture costs **1 frame / 144 lines** by copy against 4 frames / 1,031 lines played again
  — seven times less, and inside the one frame a changed label may take. A scroll of this scene is
  cheap when the old cells are moved instead of redrawn.
- The play of the strip is cheap because the machine clips **per command**, not per chunk:
  `lh_draw_machine_try_run_command` intersects the placed rectangle with the damage and hands the
  intersection to the backend (`src/lh/core/draw/machine.c:94-101`), and a chunk whose ink misses
  the damage runs only its state commands (`machine.c:117-139`). Measured: 0 cells written outside
  the strip.
- The flush goes at once — 0 frames / 25 lines — because the copy and the play end inside the blank.
  With the play ending at line 227 the flush is refused and the frame costs 279 and 280 lines
  instead: where a frame ends decides whether it costs a frame.
- The move is still the frame's biggest part: 3,968 bytes in 66 lines, 60 bytes a line, against the
  DMA's 4,096 bytes in 25 lines, 164 bytes a line. It was 125 lines until the root memory kernel's
  backward word path was measured and fixed — the next section; what is left is the loop the
  compiler makes of a descending walk, not a path the tree can choose.
- A damage-driven upload (Q5) would save almost nothing on this scroll: a copy writes 4,048 of the
  map's 4,096 bytes — the 31 rows it moves and the strip's 40 cells. What the numbers point at is
  the plane's own vertical scroll — nothing moved, and only the strip's 80 bytes uploaded: about the
  53 lines of the play plus a small upload instead of 144. It is not in the tree.

**The root kernel's backward word path (measured and fixed 2026-12-08, the third measurement of the
slice).** The copy frame's move was 125 of its 204 lines — 3,968 bytes, 992 machine words, about 61
cycles a word. The rules put that question to the root and not to the caller: `scroll.c` calls
`lh_memory_std_move` and carries no loop of its own. `bench/megadrive/probe.c` now measures the
kernel's move at that shape and at its mirror, and the disassembly of the 68000 code answered what
the loop costs: the backward word body of `lh_memory_std_rcopy_bytes` was index-based, so every
load/store pair asked for `(d8,An,Xn)` on both sides — the 68000's most expensive address mode, twice
— and the loop re-materialised `w - 1` and compared it for every word.

| Body of the backward word tier | Cycles | A word |
|---|---|---|
| indexed, one word a step (was) | 60,934 | 61.4 |
| pointers, one word a step | 46,848 | 47.2 |
| pointers, four words a step | 34,908 | 35.2 |
| **pointers, eight words a step (is)** | **31,868** | **32.1** |
| pointers, sixteen words a step (measured, dropped) | 30,359 | 30.6 |

`probe`'s new counters, five runs identical, none wrapped: `cycles_move_backward` 60,934 → 31,868;
`cycles_move_forward` 36,843 → 36,135, the forward body already walking pointers, the 1.9 % being
code layout; `cycles_move_backward_small` 8,172 → 4,580. The copy frame follows — copy 125 → 66
lines, play 53 and flush 25 unmoved, **whole 204 → 144 lines**, `cells_differing_copy` still 0.
Nothing else moved in any of the nine stands, and the host suite is 31 of 31.

Two things the fix does not reach, both in `docs/cleanup.md`: the same index-based shape is still in
the 2-byte tier and the byte tail of the brick it became, and in `lh_memory_std_compare_bytes`,
`lh_memory_std_rcompare_bytes` and `lh_memory_std_xor_bytes`; and the branch that was changed lives
in the non-x86 half of the file, so no host test compiled it when it was measured — the kernel was
verified against `memmove` in a throwaway harness, not by the tree's own tests. The second has since
been closed: the word tier is the public brick `lh_memory_std_rcopy_words`
(`include/lh/core/memory/std.h`, defined in `src/lh/core/memory/std/words.h`), the host suite
compiles it and checks it against `std::memmove` in three GoogleTests, and the non-x86 branch of
`lh_memory_std_rcopy_bytes` is one call of it. All 67 of `probe`'s counters read exactly what they
read before, five runs.

**Open.** The root kernel's move is answered: what the copy frame costs now is 144 lines, and the
next thing the numbers point at is the plane's own vertical scroll, which is the owner's call and is
not in the tree. The journal is stand code (`merge_touching` in `scroll.c`) until the core has a
journal brick. `scroll.c` carries its own `read_back_map`, `snapshot_cells` and
`count_cells_differing`, the same bricks `compare.c` and `label.c` carry in their own ROMs
(`docs/cleanup.md`).

Done when the third scene has a stand on the 68000 and the cost of a scroll is measured rather than
guessed. **Met 2026-12-08**, and the cost of the same scroll by copy with it; what the two
measurements ask for is the owner's decision above.

### S7 — The frame on `lh_memory_heap_t` — measured 2026-12-08

Goal: what a whole frame costs when its memory comes from a static buffer.

**What the slice built.** `bench/megadrive/heap.c` and `heap.gdb`, a ROM of its own: one frame of
the cards scene played through the frame host with **every buffer a frame needs taken from one
`lh_memory_heap_t` over one static arena** — the plane's map cells, the tileset's buffer, the frame
host itself and the display list's array. The list is recorded into an array that starts empty, so
the canvas's growth is part of the measurement; the stands that reserve 1,024 bytes up front hide
it. The frozen cards expectation moved out of `compare.c` into
`bench/megadrive/cards_expected.{h,c}`, which both stands link — a second copy would be a second
expectation to keep in step — and `compare` prints exactly what it printed before.

**The room.**

| | Bytes |
|---|---|
| the machine's RAM | 65,536 |
| the arena (the stand's only static buffer) | 57,344 |
| heap `total_size` | 57,328 |
| heap `used_size` once the frame is set up | **5,824** |
| heap `free_size` once the frame is set up | **51,504** |
| the plane's map cells | 4,104 (payload 4,096) |
| the tileset buffer | 520 (payload 512) |
| the frame host | 392 (payload 382) |
| the commands' array | 808 (payload 800) |
| what the heap charges for the four | 34 |
| the stand's statics outside the arena | 166 |
| the room above `.bss` (the linker does not size a stack) | 8,026 |
| the stack the stand painted | 6,676 |
| the depth it really went to, from the top of the painted range | 76 |
| the painted room it never touched | 6,600 |
| the deepest word it wrote, below the top of RAM | 1,172 |
| the room between `.bss` and that word | 6,854 |
| ROM `.text` | 31,956 |

A 64 KB arena **does not link**: the linker refuses it — `.bss` will not fit in region `ram`,
overflowed by 166 bytes, the stand's statics outside the arena — so the arena is 56 KB and the stack
keeps what is above `.bss`.

**The stack.** The linker does not size a stack: `crt0.s` starts it at the top of RAM
(`0x01000000`) and it grows down, so the room above `.bss` was an assumption the arena's size was
chosen against. `heap.c` now measures it: `paint_stack` paints 6,676 bytes of the free stack with a
pattern before anything else runs on it, and `read_stack_low_water` reads it back at the very end —
the deepest word the stand wrote lies 76 bytes below the top of the painted range, and 6,600 bytes
of the paint were never touched. With the linker map (`.bss` ends at `0x00FFE0A6`) that puts the
deepest word at `0x00FFFB6C`: **1,172 bytes below the top of RAM, 6,854 bytes above `.bss`**. The
arena could therefore grow by those 6,854 bytes less a margin — 63,686 bytes (62.2 KB) with 512
bytes left between `.bss` and the deepest word — and `ARENA_BYTES` stays 57,344: the room is
measured now, and growing the arena is the owner's call (section 5). The depth is the depth of this
stand's own path; a deeper path must be measured again.

**The recording.** 1 allocation and 6 reallocations; the list ends at 793 bytes in a capacity of 800
— the same 793 bytes `scroll.c` reports for the cards list.

**The frame and the picture.** Measured in BlastEm 1.0.0, five runs identical to the unit: play 3
frames / 813 lines, flush 1 / 218, **together 4 frames / 1,031 lines** — the total `fidelity`
measures for the same frame, with a play/flush split that differs by 8 lines. `cells_differing` 0 of
1,120, the map read back from VRAM against the shared frozen expectation.

**What it says.** A frame of this scene costs **5,824 bytes of heap — 8.9 % of the machine's 64 KB**
— and the heap charges 34 bytes for holding the four blocks. What is left in the arena, 51,504
bytes, holds **1,609 tiles of 32 bytes** against the 1,120 tiles (35,840 bytes) a full screen of
4-bit tiles needs: the frame's memory and a whole screen of tiles fit inside 64 KB with 15,664
bytes to spare in the arena, on top of the 6,854 bytes between `.bss` and the deepest word of a
measured stack. What limits a real screen on this path is not the RAM but the upload — a full
screen of tiles is five blanks of DMA.

**Open.** The arena stays at 56 KB although the measured stack would let it grow to 63,686 bytes;
growing it is not taken here. The 8-line play/flush split against `fidelity` was not investigated;
the total is identical. `compare.c` still carries the two tables only it checks (the grid scene and
the changed label).

Done when a frame of the cards scene is measured on the heap inside 64 KB and the room left for a
real screen is a number rather than a guess. **Met 2026-12-08.**

## 7. How every slice is measured

- BlastEm 1.0.0, H40, NTSC. Frames from the vblank counter, scanlines from the HV phase
  (488 cycles a line); a brick's cycles through a `volatile` pointer to the function, so the
  optimizer cannot fold the repeats away.
- Five runs per number. Frames alone are quantized by the blank, so scanlines are reported with
  them.
- The picture is checked every time: `compare.c` against its frozen expected cells, `blend.c` by
  pixel mismatches. A faster frame that draws something else is not a result.
- A speed tool is added only when a measurement asks for it, with the numbers before and after
  (`drawing.md` section 4).
- The root is fixed, not the caller: a local copy of a kernel "because it is faster here" is not
  allowed (`AGENTS.md`, section 0).
- A stand's run is over when the last value is in its log, not when gdb exits: BlastEm answers
  gdb's kill with a modal "vKill is not implemented" dialog and neither process dies, so the run
  is stopped by killing both (`build-megadrive/run-stand-5.sh` does it).

## 8. What this page does not do

- No Mega Drive code in `lh/core`, and no SGDK.
- No float in a command or in the backend.
- No new primitive and no change of scheme without a measurement that asks for it.
- No commit until the owner asks.
