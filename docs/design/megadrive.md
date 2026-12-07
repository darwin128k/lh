# Mega Drive engine

Status: design — the plan of slices (2026-12-07). This page is the cartridge side of
[drawing.md](drawing.md): what turns LH's display list into a picture on a Sega Mega Drive, in
what order the remaining work is done, and how each step is measured.

Q1 is answered (owner, 2026-12-07): **only the map path stays**, and slices S1 and S2 are done —
the pixel path is out of the tree and the map backend's chain is under test.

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
| `vdp` | the VDP's ports: status, HV counter, registers, command and data writes, DMA to VRAM | `vdp.h` |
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

The stands, `bench/megadrive/` — four ROMs whose results are `volatile` globals read by gdb
(`gdb-multiarch … -ex "target remote | blastem <x>.bin -D" -x <x>.gdb`, break at `_halt`):

| Stand | Measures |
|---|---|
| `dma.c` | how many bytes fit one vertical blank |
| `compare.c` | the map backend alone: three lists (cards, the same scene on the grid, one changed label), the map read back from VRAM and checked against frozen expected cells |
| `blend.c` | a 110 x 96 target in Work RAM: opaque pattern fill, span blend, pixel blend, a whole play |
| `ports.c` | the port half of the chain against a real VDP: CRAM, the tileset, a transfer of three budgets, `screen_fill`, a map flush — each read back from the chip |

The tests: `lh_test_megadrive` (`test/CMakeLists.txt:571`, 26 tests) covers the tile, the CRAM
colours and the byte address of a colour, the tileset, the upload's budget fields and the parts it
cuts a transfer into, the VDP's status bits and command builders, and the map backend's cells and
flush size. What it cannot reach, the comment above the target now says: `frame.c` writes the
68000's status register in assembly and does not compile on a host, and the port functions of
`cram.c`, `screen.c`, `upload.c`, `vdp.c` and `draw/map.c` only mean something against the chip —
they are checked in the emulator by `ports.c`.

## 4. Where it stands against the budgets

The budgets (`drawing.md` section 9): a changed label within **one** frame, the first full frame
within **ten**.

| Scene | Pixel path (history) | Map path | Cells that differ |
|---|---|---|---|
| cards, full frame | 17 frames | 5 frames | 462 of 1120 |
| cards on the 8-pixel grid, full frame | 14 frames | 5 frames | 0 of 1120 |
| one changed label | 2 frames | 2 frames | 0 |

The full frame is inside its budget on the map path; the label is not — it costs two frames. The
map path's price is fidelity off the grid (a rectangle is rounded out to whole cells) and a
whole-map DMA for a small change. The pixel column is history since S1; the map column is the
only number that matters.

The map column was measured with a piece as large as the screen (320 x 224). The stand's own
piece (320 x 8) costs more: 8 frames for the cards scene and for the same scene on the grid, 2 for
a changed label, five runs, 0 cells differing (S1).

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

**Q5 — A damage-driven upload of the map.** It cuts the 4 KB DMA down to the damaged cells. The
measured expectation is fewer bytes per blank, not fewer frames. The owner's call when the label
slice gets there.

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
`_grid` / `_label` all 0 — the frozen expectation is what the map path draws on the 68000. The
comment in `compare.c` claimed 5 / 5 / 2 frames: that is what a piece as large as the screen
measured in `drawing.md` step 6b.3, not what this stand's piece gives, and the comment now carries
the measured numbers.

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
`frames_grid_map` 8, `frames_label_map` 2, `cells_differing_*` 0 — unchanged from S1. `ports`,
five runs: every differing count 0, `upload_frames` 3, `flush_bytes` 4096, identical in all five.

Still without a test of its own: `frame.c`. Its two functions are a read of the counter the
startup's vertical blank handler keeps, and a write of the 68000's status register in assembly —
the file does not compile on a host. Every stand counts frames through the former.

Not run: `check-layout.py`, `check-includes.py`, `check-decls.py`, `check-extern-c.py` and
`check-levels.py` live in the Authum repository and are not in this workspace.

### S3 — The label inside one frame

Goal: a changed label costs one frame, not two.

The metric is quantized by the vertical blank: a play that ends inside a blank still costs the
frame. So the slice is measured in scanlines first — frames *and* lines, as `blend.c` does — on a
stand of its own: machine → converter → map backend → flush for one label.

Known to be in the way: the ready-fills recording and replay (Q2), the whole-map DMA (Q5), and
the fixed price of a call (section 2). The slice measures the phases, fixes the roots it finds —
in the root brick, never in a local copy — and only then decides whether the map needs a damage
upload.

Done when `frames_label_map` is 1 in five runs, with no differing cell.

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
