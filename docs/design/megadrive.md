# Mega Drive engine

Status: design — the plan of slices (2026-12-07). This page is the cartridge side of
[drawing.md](drawing.md): what turns LH's display list into a picture on a Sega Mega Drive, in
what order the remaining work is done, and how each step is measured.

Q1 is answered (owner, 2026-12-07): **only the map path stays**. Slices S1 and S2 are done — the
pixel path is out of the tree and the map backend's chain is under test. S3 is measured: the
label was inside its one-frame budget all along, and what remains is the wait for a blank, which
is three decisions rather than a root (section 6, S3).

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

The build is one preset — `cmake --preset megadrive` (`m68k-elf`, Release,
`LH_LIBRARY_OPTION_OS=OFF`, `ATOMIC=CRITICAL`, `REAL=NONE`, `LH_PLATFORM=megadrive`) — and
`lh_megadrive_add_rom(name)` in `cmake/platform/megadrive/`: `crt0.s` (vectors, SEGA header,
reset, the vblank counter), `rom.ld` (4 MB of ROM, 64 KB of RAM), `memory.c` (the C library's
`mem*` delegating to `lh_memory_std_*`). The piece size is a CMake option,
`LH_MEGADRIVE_PIECE_WIDTH` / `_HEIGHT`, 320 x 8 by default, a multiple of 8; no backend source
reads it, only `compare.c` does.

The stands, `bench/megadrive/` — six ROMs whose results are `volatile` globals read by gdb
(`gdb-multiarch … -ex "target remote | blastem <x>.bin -D" -x <x>.gdb`, break at `_halt`):

| Stand | Measures |
|---|---|
| `dma.c` | how many bytes fit one vertical blank |
| `compare.c` | the map backend alone: three lists (cards, the same scene on the grid, one changed label), the map read back from VRAM and checked against frozen expected cells |
| `blend.c` | a 110 x 96 target in Work RAM: opaque pattern fill, span blend, pixel blend, a whole play |
| `ports.c` | the port half of the chain against a real VDP: CRAM, the tileset, a transfer of three budgets, `screen_fill`, a map flush — each read back from the chip |
| `label.c` | one changed label by phase: frames and scanlines for the record, the cells and the flush |
| `probe.c` | the list's shape and the cost of each brick in cycles, measured inside one active-display window and without the frame counter |

The tests: `lh_test_megadrive` (`test/CMakeLists.txt:571`, 30 tests) covers the tile, the CRAM colours
and the byte address of a colour, the tileset, the upload's budget fields and the parts it
cuts a transfer into, the VDP's status bits and command builders, the beam's line from the HV
counter, and the map backend's cells and flush size. What it cannot reach, the comment above the
target now says: `frame.c` writes the 68000's status register in assembly and does not compile on a
host, and the port functions of `cram.c`, `screen.c`, `upload.c`, `vdp.c` and `draw/map.c` only mean
something against the chip — they are checked in the emulator by `ports.c`.

## 4. Where it stands against the budgets

The budgets (`drawing.md` section 9): a changed label within **one** frame, the first full frame
within **ten**.

| Scene | Pixel path (history) | Map path, piece 320 x 224 | Map path, the stand's 320 x 8 | Cells that differ |
|---|---|---|---|---|
| cards, full frame | 17 frames | 5 frames | 7 frames | 462 of 1120 |
| cards on the 8-pixel grid, full frame | 14 frames | 5 frames | 7 frames | 0 of 1120 |
| one changed label | 2 frames | 2 frames | 1 frame | 0 |

The full frame is inside its budget on the map path, and so is the label: it costs one frame. The
map path's price is fidelity off the grid (a rectangle is rounded out to whole cells) and a
whole-map DMA for a small change. The pixel column is history since S1; the map columns are the
only numbers that matter.

The 320 x 224 column was measured with a piece as large as the screen (`drawing.md` step 6b.3),
before the stands' frame-counter read was corrected in S3: every `frames_*` in it is one frame and
262 lines high, and it has not been measured again. The stand's own piece (320 x 8), measured with
a settled read, gives 7 / 7 / 1 frames, five runs identical, 0 cells differing.

What the label still pays is not a frame but a wait: its play crosses a blank start, so the flush
waits for the next blank. S3 says what removing that wait would take.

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

**Q2 — Where does a frame enter the backend?** Today the machine plays the list into a recorder
of ready fills and a piece player replays them piece by piece — ~3227 cycles a fill, ~30% of a
map-path frame. Playing the list straight into the map backend takes that out. The entry point is
the host's choice, and S1 deliberately left the stand's mechanism as it was.

**Q3 — Do pieces stay?** The piece size is a parameter no backend source reads, and the only
reader left is `compare.c`. On the map path a flush is one 4 KB DMA of the whole map, and a piece
is a part of a screen uploaded on its own. With the pixel path cut, the question is whether the
map path ever uploads a part of the map — and that is Q5.

**Q4 — Which budget first, and which scene next?** The label (2 → 1 frame) or the full frame's
fidelity off the grid; and the next bench scene of `drawing.md` section 9 (a list scrolled by 8
pixels) or rounded corners and text — the last two need primitives in `lh/core/draw` and are
not this page's work.

**Q5 — A damage-driven upload of the map.** It cuts the 4 KB DMA down to the damaged cells: a
label is 8 cells — 16 bytes instead of 4096, and a tenth of a line instead of 22. S3 measured what
that buys. It takes the DMA out of the blank's budget, and it removes a second blocker: a small
upload still fits in a blank whose budget is already half used, where a second 4 KB run does not.
It does not touch the record and cells phases, which are 74 lines against a 16-line budget.

## 6. The slices

Each slice is a checkpoint: it builds, its tests pass, it is measured before and after, and the
numbers go into `drawing.md` and `CHANGELOG.md`.

### S0 — The decisions of section 5

No code. Q1 is answered; Q2–Q5 are open, and their answers fix which of S2–S7 apply and in
which order.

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
| `lh_os_system_megadrive_upload_get_part` | `upload.h` | the `min(bytes, budget)` cut inside `upload_send` |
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

What would actually reach the target is therefore not a root but three decisions:

- **an index of chunks in the list format**, so the machine does not read 11 headers to skip them;
- **Q5**, uploading only the damaged cells — 16 bytes instead of 4096, which takes the DMA out of
  the blank's budget and removes the stale-budget blocker;
- **how an upload identifies the blank it is in**, which the stale `used` needs.

Open and unverified:

- The blank is read from the beam now, so the upload no longer depends on a flag that hardware
  clears. What is still unverifiable without a console: that status bit 3 really is cleared by a
  read of the status port — the documented reason for the change, which BlastEm does not do — and
  that the HV predicate and the flag agree at the blank's edges on a real VDP.
- `get_beam_line` is not injective over a frame (the V counter repeats `0xE5..0xEA`), so a
  sub-window figure whose endpoint lands in the first pass can be wrong by up to six lines, and
  the stands' `wrapped_*` flags inherit that.
- Whether a transfer must fit in what is left of the blank is still undecided. The bricks make it
  answerable; `upload_reserve` still asks only whether the beam is in a blank and whether the
  budget has room.

Done when `frames_label_map` is 1 in five runs with no differing cell — **met**, and met by the
measurement being corrected rather than by the engine being changed. Removing the wait itself is
not this slice's lever; it is the three decisions above.

Verified: host `ctest` 31 of 31; the six ROMs link; `clang-format --dry-run -Werror` clean on
every changed file; five runs each of `label`, `compare`, `ports` and `probe`, identical in every
run; no `blastem` or `gdb-multiarch` process left.

### S4 — The full frame off the grid

Goal: the cards scene draws the cells it should, or the difference is accepted and written down
as the backend's limit.

This is where the 462 cells live. The hybrid of 2026-12-04 was tried and rolled back
(`drawing.md` step 6b.2): it kept pixels for the cells an edge crosses and colour for the rest,
and lost — 22 frames against 17, because 216 DMAs replaced 40. Whatever is tried here is
measured against that, and against the map path's 5 frames.

Done when either 0 of 1120 cells differ from the expectation, or the owner accepts the
rounded-out edges and `draw/map.h`'s stated limits stay as the contract.

### S5 — A host path for a frame

Goal: a frame is played by an LH brick, not by a bench.

Today the stands own the sequence — begin, play, flush, wait for the blank — and `occlusion.h`
has no host path because of it. The slice is the frame host: one public entity that owns the
backend, the converter and the flush, plays a list into a damaged region and reports what it
uploaded. The stands then measure the brick instead of re-implementing the sequence.

Done when the stands call the brick and the numbers are the same or better.

### S6 — The second bench scene: a list scrolled by 8 pixels

Goal: the third scene of `drawing.md` section 9 has a stand on the 68000, so that scrolling — the
case where damage and "what changed" matter — is measured and not guessed.

It needs the damage journal and the entity tree of `drawing.md` item 9 to be more than a bench
scene; until then it is a stand over a recorded list, as the cards scene is.

### S7 — The frame on `lh_memory_heap_t`

Goal: what a whole frame costs when its memory comes from a static buffer.

`lh_memory_heap_t` is in the tree (2026-12-05) and `blend.c` already plays a frame over it. The
slice measures a frame of the cards scene on the heap inside 64 KB of RAM: what the commands'
array, the fills and the tile buffer take, and what is left for the picture. It answers whether
the room of section 2 is enough for a real screen — the question the proving ground exists for.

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
