# Drawing

Status: design, nothing coded yet (owner and Claude, 2026-12-03). The same
model is laid out as a diagram on the shared whiteboard "Рисование в lh",
section "Сердце отрисовки"
(https://claude.ai/artifact/GCmPJ1SCDW8o9EWU2e5Ynn). This file is the course
we keep; the board is where we move things around.

## 1. Why every earlier attempt cracked

gl (LVGL-style), gx (a parallel rewrite), lh/ui (ng moved into lh) and the
older entity engine all drew the same way, and all four were deleted. What
went wrong was not the tree of objects:

1. **No record of what was drawn.** Every repaint called the paint of every
   object touching the damaged area again, straight into pixels: text was
   measured again, shadows computed again. The damage journal existed (ng,
   lh/ui); the recording did not.
2. **A narrow painter.** Shadows and rounded corners had no primitive to go
   to, so they were dropped (lh/ui removed the panel shadow, 14590997) or
   pushed into the style.
3. **All the looks in one shared style and one fat node.** Every new feature
   added fields to everybody: the gl entity was 136 bytes against ng's 72, a
   view 3440 against 64.
4. **A tree of pointers walked every frame.**
5. Shadows paint outside the object's rectangle, while damage and culling used
   the rectangle (8f14712f): shadows were cut or left behind.

Rejected outright — stop the design if it drifts back:

- walking a tree of pointers every frame;
- every object allocating its own memory (fragmentation, as LVGL on small
  devices);
- one fat base object and one fat style carrying every property;
- a second implementation written beside the old one;
- widgets built one by one with no drawing foundation under them.

## 2. The heart: one chain

```
entities (a tree, stored flat)          — above the core: UI, a game, anything
   │ changed
   ▼
onPaint(self, canvas) ──► canvas ──► display list (chunks)      — lh/core
                                        │
damage journal ── where to draw ──► machine ──► backend contract
                                                   │ filled by
                                    reference rasterizer ──► target (memory)
                                                                  │
                                                   present: window, LCD, PNG — lh/os
```

The only real abstraction is **the set of primitives**. The canvas, the
format, the machine and the backend contract are four faces of that one
list.

## 3. The parts

| Part | Does | Knows | Lives in |
|---|---|---|---|
| Primitives | `FILL_RECT`, `FILL_ROUND`, `BORDER`, `SHADOW`, `GRADIENT`, `IMAGE`, `TEXT`, `LINE`, `PATH`, `CLIP`, `TRANSLATE`, `CALL` and their parameters | — | `lh/core` |
| Canvas | the C API a painter calls, one function per primitive: `lh_canvas_fill_round(canvas, ...)`; it writes commands, it does not draw | the format | `lh/core` |
| Display list | the bytes of the commands, in chunks | nothing: data | memory |
| Machine | plays the list: applies `TRANSLATE`, `CLIP`, `CALL`, skips chunks outside the area; hands every drawing primitive to the backend | order, coordinates, bounds; no pixels | `lh/core` |
| Backend contract | a table of slots, one per drawing primitive; every optional slot says what happens without it (no shadow slot: the shadow is skipped) | — | `lh/core` |
| Reference rasterizer | the first backend: writes pixels into a target | how to draw on memory | `lh/core` (memory only, no OS) |
| Target | frame memory: width, height, stride, pixel format | — | memory |
| Present | shows the target: a window, an LCD, a PNG file | the device | `lh/os` |

Rules:

- **A primitive is added in one place** and at once gets its canvas function,
  its code in the format, its branch in the machine and its backend slot with
  the text of what happens without it. No layer may be skipped — that was
  "the canvas has a shadow, the painter does not".
- **The display list is flat bytecode, PDF-like**: no loops, no variables, no
  conditions. `CALL` plays another recorded chunk (one icon recorded once,
  drawn fifty times). A smarter machine is the PostScript trap: bounds unknown
  until run, and it can hang.
- **Two ways in for a backend**: per primitive (the machine calls its slots —
  the rasterizer) or the whole list (a GPU batching it, a network screen, a
  test that compares bytes). Both read the same format.
- **The software rasterizer is the reference.** Every other backend is
  checked against it on the same recorded lists.
- Colours in commands are full RGBA **or an index into a palette table**
  (indirect colour, the NES lesson): changing the palette recolours
  everything without re-recording. The pixel format of the target (ARGB32,
  RGB565, 8-bit indexed) is the rasterizer's business, not the core's.
- **Numbers in commands are integers only — `lh_math_scalar_t`, never float**
  (owner, 2026-12-03). Float is not bit-identical across platforms: on the
  68000 with a 68881 `FLT_EVAL_METHOD` is 2 and results differ from x86 in the
  last bit, and the Mega Drive has no FPU at all. The canvas takes
  `lh_math_scalar_t`; the format stores coordinates and sizes as `s16` (every
  screen fits, the list stays small on a 64 KB machine) and checks the range
  when recording. Bytes are packed in one fixed order with
  `lh/core/bit/endian.h`, so a list recorded on one CPU plays on another.
- 3D fits the same machine as more primitives (camera `mat4`, mesh) plus a
  depth target; the machine does not change.

## 4. The chunk and the damage journal

Every entity's recording is **one chunk with a header**. The header is the
decision that must be right the first time, because every later speed trick
reads it. Decided (owner, 2026-12-03) — 12 bytes:

| Field | Type | Why |
|---|---|---|
| size of the commands | `u16` | where the chunk ends, so the machine can skip it |
| ink rectangle x, y, w, h | 4 × `s16` | what the chunk really covers, measured by the canvas while recording (shadows included): damage and skipping |
| flags | `u8` | **opaque** (covers its ink completely) · **cacheable** (may be kept as an image) · **clips its children** |
| reserved | `u8` | 0 for now; room for what comes |

The **format version** is written once, at the start of the whole list, not
in every chunk.

The display list itself is short entries "translate + chunk N (+ clip)" in
tree order. Moving an entity changes its translate and never calls its
onPaint.

The **damage journal** (core, owns no memory, as ng's): a change puts the
chunk's old ink and new ink into it; touching rectangles merge; a full
journal, or more than about half the screen, becomes one rectangle for the
whole frame. The machine plays the list only inside the damaged rectangles
(clip, skip chunks whose ink misses). Whether to send regions or the whole
frame is the present backend's choice: regions win big on an SPI LCD; a GPU,
or a game where everything moves, sends the whole frame; with double
buffering, regions are accumulated over two frames.

Other speed tools, each in its own place, none needing a redesign:

| Tool | Gives | Lives in |
|---|---|---|
| occlusion | an opaque chunk covering the area hides everything under it | machine (opaque flag) |
| occlusion of fills | a later opaque fill takes the pixels under it out of the fills before it; applied only when the cover takes more than half of the fill | `lh/core/draw/occlusion.h` |
| subtree cached as an image | a complex card is rasterized once, then only placed | backend |
| scroll by copy | old pixels are moved, only the new strip is drawn | present / backend |
| drawing in strips | the list is played per strip of lines: no full frame in memory | machine + backend |
| primitive caches | glyphs and blurred shadows computed once | backend |
| fast paths | opaque fills without blending, a translucent span mixed in lanes four pixels a step (`lh/core/draw/span.h`), SIMD through `lh_memory_std_*` | rasterizer |
| frame skip | nothing damaged, nothing done | frame loop |

Each tool is added only when a measurement asks for it, with the numbers
before and after (section 9).

## 5. Entities (above the core)

- **One entity type**; there is no layer type. A "layer" is a role: an entity
  with children. A separate layer type appears only if a layer ever needs
  something an entity must not have (its own target, clip, scroll).
- **The tree is for composition** (a button is a box plus a label; a ready
  label goes anywhere) and is **stored flat** in draw order: a parent, then
  its subtree, each entity holding the count of entities after it that are
  its own (0 = leaf). Walking it is one left-to-right pass, skipping a subtree
  is `i += count + 1`, and it is walked only when something changes; the frame
  plays the display list.
- An entity is: rect of place, count of children, `paint`, `on_input`,
  context. Text, colours, fonts are not in it: they are in its context, data
  owned by whoever made the entity.
- **The object is always the first parameter**, callbacks too:
  `label_paint(const label_t *self, lh_canvas_t *canvas)`.
- onPaint draws **in its own coordinates**: (0, 0) is its corner, it is told
  its size. The parent places it with `TRANSLATE`.
- **Two rectangles**: the place (set by the parent or layout; used for input
  and layout) and the ink (measured by the canvas; used for damage and
  culling). An entity may paint outside its place (a shadow); a parent that
  must contain its children puts a `CLIP` around them.
- Using a ready component, three ways: as a **child entity** (it changes or
  reacts by itself: only its chunk is re-recorded), as a **function** called
  inside the parent's paint (static parts: cheaper, re-recorded with the
  parent), as a **`CALL`** of a shared chunk (many identical ones).
- **Input does not go through the machine**: a point is looked up from the
  top of the order down by place rectangles, and the first hit gets its
  `on_input`. An empty slot lets input through.
- **Threads**: onPaint of dirty entities can run in parallel (each writes its
  own chunk); the finished list is handed over by one buffer swap (lh has
  SPSC); the machine and rasterizer work per tile in N threads, reading the
  list only.

## 6. Memory

- Entities live in one `lh_array_t`; the array takes its memory from the
  allocator it was given (`lh_array_init_by`): malloc, a static buffer, an
  arena. `deinit` always calls the allocator's `dealloc`, and the allocator
  decides (for a static buffer it does nothing). Running out is
  `lh_array_try_reserve` returning false, and the caller decides.
- **Missing brick**: an allocator over a fixed static buffer (pool / arena).
- The hot loop walks with pointers; **data stores `u16` indices** (they
  survive growth, are small, serialize). An entity does not store other
  entities' indices — an insert shifts them; indices point only at stores
  that do not shift (looks, textures, fonts). A stable handle, if a game needs
  one, is a table "number → slot".
- Two stores: the entity array is small (~24 bytes an entity, ~24 KB for a
  thousand); the megabytes are the target's pixels. Each has its own
  allocator.

## 7. Styles and themes — deferred

Not decided; the owner will come back to them. Notes so far:

- Styles live **beside** entities, never in them. An entity's context holds a
  style number; paint reads the values it needs.
- A style is a **short list of the properties it sets** plus a base style
  number; a lookup goes own list → base → default, and only inside onPaint,
  never per frame. No universal style struct.
- Three levels of restyling: swap the palette (no repaint calls), switch the
  style, replace the paint (an optional `paint` slot in the style — a skin,
  as Qt's `QStyle` or WPF templates).
- On a device a style is a binary `const` table of numbers; **no text and no
  parser at run time**. A text theme, if ever, is compiled on the PC at build
  time.

## 8. Input HAL — proposal

Today `lh/core/input` describes a device by a fixed kind (mouse, touch, pen,
keyboard, controller), its axes by a fixed gamepad list, and every event is
one large struct. The keys are right already: 17 named keys, everything else
arrives as text.

Proposal, after Linux evdev (and Android on top of the same idea):

- A device describes itself by **channels**: buttons (how many), axes (which,
  range, unit, absolute or relative), contacts (how many at once, pressure),
  keys (USB HID usage numbers — never our own letter list), text.
- One small event for all: device, channel, index, value, time.
- A backend fills the device description and pushes events through the
  contract; recognizers (click, drag, swipe — `recognizer` exists) and
  navigation sit above.

## 9. The proving ground

> **Removed 2026-12-14 (owner):** the Mega Drive is no longer a target of lh.
> Its preset, toolchain, cartridge startup, backend (`components/os/src/lh/os/system/megadrive/`),
> tests and bench stands are gone from the tree, and so is `LH_PLATFORM`. The
> 68000 and big-endian are still checked under QEMU (`cmake --preset m68k-qemu`).
> What follows in this section and in item 6 of section 10 is the history of
> that work; the files it names are in git history only.

A target with a ceiling we cannot jump over, so the mechanisms must fit it
rather than take more memory:

- **First: Sega Mega Drive** — 68000 at 7.6 MHz, 64 KB RAM, 64 KB video RAM,
  no frame buffer (tiles and sprites only), big-endian. Code lives in the
  cartridge ROM (up to 4 MB); data must fit in 64 KB.
- **Game Boy Advance only if we are completely stuck on the Mega Drive** and
  cannot find a way out (owner, 2026-12-03). Not before.

lh already builds without an operating system (`LH_LIBRARY_OPTION_OS=OFF`;
the `no-os`, `minimal`, `core` and `m0` matrix builds; `core` links no C
library symbols). What the Mega Drive checks is new: the 68000 and big-endian,
64 KB of data, and a backend that turns the display list into tiles instead
of pixels.

Measure from the first day. The bench scenes, on the Mega Drive's 320×224
screen (owner, 2026-12-03):

1. **A wall of cards** — 12 cards with rounded corners, a shadow, a title and
   an icon: the first full frame.
2. **One label changed** — a small damaged area: the repaint.
3. **A list scrolled by 8 pixels.**

Budgets:

- the PC (reference rasterizer): the first frame no slower than ng's — 198 µs
  at 480×320 on the i7-3770K;
- the Mega Drive: a changed label within **one frame** (1/60 s), the first
  full frame within **10 frames**.

They run as soon as the format, the machine and the rasterizer exist, and
every speed tool is added only with the numbers before and after.

## 10. Order of work

1. Build lh's core for the 68000 (`LH_LIBRARY_OPTION_OS=OFF`) and run its
   tests big-endian; note what does not fit the room. **Done 2026-12-03**:
   22 of 24 test programs passed under QEMU. The two others found a real
   byte-order bug (`lh_wstr_ptr_compare` / `_rcompare` returned a byte inside a
   character — fixed) and the 68881's excess float precision (bit-exact float
   tests; not a bug of lh — hence integers only in commands).
2. Decide the chunk header and the bench scenes with their budgets. **Done
   2026-12-03** (sections 4 and 9).
3. The primitives and the command format (record / read, byte-exact tests).
   **Done 2026-12-03**: `lh/core/draw` — scalar / point / rect bricks, the
   command and its kinds, the chunk header, the canvas (records, measures the
   ink), the reader (walks, skips, refuses broken bytes); tests in
   `lh_test_draw`, the same bytes on Windows and on the 68000 under QEMU.
4. The machine and the backend contract (a test backend that records calls).
   **Done 2026-12-03**: `lh_draw_state_t` (shared by canvas and machine),
   `lh_draw_backend_t` (`begin` / `fill_rect` / `end`), `lh_draw_machine_t`
   (places, cuts by the damage, skips chunks). Found on the way: a skipped
   chunk that only moves and clips must still be applied, so the canvas marks
   such chunks with `LH_DRAW_CHUNK_FLAG_STATE` (owner's choice; a state per
   chunk, like Chrome's property trees, waits for the subtree cache).
5. The reference rasterizer into a memory target.
   **Done 2026-12-03**: `lh_draw_color_*` (R, G, B, A bytes; source-over
   with straight alpha, integers only) and `lh_draw_target_t` with its backend
   binding. The bench scenes of section 9 can now run on it.
6. The Mega Drive backend: display list → tiles. **Removed 2026-12-14**
   (section 9); 6a stays — it is portable `lh/core/draw`.
   **6a done 2026-12-03** (portable, `lh/core/draw`): a colour converter
   between the machine and a backend (`lh_draw_converter_t`), the palette as
   one converter (nearest colour; a mostly clear colour is not drawn), and
   drawing piece by piece (`lh_draw_pieces_*`): the host sets the grid and
   the piece size — a line (for 320 pixels of 4-bit tiles, 1.25 KB of RAM
   instead of a screen copy), a square tile or the whole screen; the bench
   decides which is fastest. Decided by the owner: the list stays RGBA, the
   palette lives in the converter, the piece size is a parameter.
   **Nothing of the Mega Drive lives in LH** (owner, 2026-12-03): a first cut
   put the VDP's tile layout into `lh/core/draw`; it was taken out. The tile
   layout, CRAM, VDP and DMA are the Mega Drive backend's, outside LH, filling
   LH's contracts. **6b open**: that backend — ROM startup (own, no SGDK),
   VDP upload, DMA in vblank, measured in BlastEm first.
   **6b.1 done 2026-12-04** (an experiment the owner may cut out later).
   Building for a platform is now one preset (`CMakePresets.json`:
   `cmake --preset megadrive`). The pieces, each in its place:
   `cmake/toolchain/m68k-elf.cmake` (the compiler: m68k-elf GCC with a
   libgcc for the 68000 — the distribution's m68k-linux-gnu libgcc is built
   for the 68020 and its division crashes a 68000; the toolchain itself is
   built outside LH), `cmake/platform/megadrive/` (how a cartridge is made:
   `crt0.s`, `rom.ld`, `lh_megadrive_add_rom`), `components/os/src/lh/os/system/megadrive/`
   (code only: the VDP's ports, `vdp.h`, later the drawing backend) and
   `bench/megadrive/` (the DMA probe and its `dma.gdb`). **Measured in BlastEm 1.0.0: 7168 bytes of DMA from RAM to
   VRAM fit in one vertical blank (H40, NTSC), 7680 do not** — about 224
   tiles of 32 bytes per frame, ~190 bytes per blank line. A full screen
   (1120 tiles, 35 KB) therefore takes five frames of uploads with the
   display on; a changed label takes a fraction of one.
   **6b.2 done 2026-12-04: LH draws on the Mega Drive.** The backend
   (`components/os/src/lh/os/system/megadrive/draw.h`) fills the backend contract: every
   screen cell shows a tile of its own, a piece is drawn into 4-bit tiles in
   RAM and queued; a flush sends the queue by DMA in vertical blank, within
   the blank's 7168 bytes, so small pieces do not wait for a blank each. The
   tiles follow an order, by columns or by rows, the same in RAM and in the
   screen's map: a line of tiles is one DMA, and lines that follow each other
   on the screen too go as one (a piece as tall as the screen by columns, as
   wide as the screen by rows). The host picks the order for the shape of
   its pieces. The piece size was a CMake option
   (`LH_MEGADRIVE_PIECE_WIDTH` / `_HEIGHT`), gone since the map path's stands stopped using pieces
   (`megadrive.md`, S3b). The first bench scene
   (`bench/megadrive/cards.c`: 12 cards of shadow, body, title bar and icon,
   a 793-byte list; no rounded corners or text yet) draws the right picture,
   read back from VRAM, the same for every piece size. Measured in BlastEm,
   frames for the first full frame / one changed label:

   | piece | order | buffer | full (first build) | full | label |
   |---|---|---|---|---|---|
   | 320 x 224 (the screen) | columns | 35 KB | 51 | 16 | 3 |
   | 40 x 224 | columns | 4480 B | — | 18 | 3 |
   | 320 x 40 | rows | 6400 B | 67 | 22 | 3 |
   | 16 x 224 | columns | 1792 B | — | 26 | 4 |
   | 64 x 64 | rows | 2048 B | 123 | 38 | 3 |
   | 320 x 8 (a row of tiles) | rows | 1280 B | 150 | 42 | 3 |

   **Not within the budgets yet** (10 and 1 frames). What brought it here,
   each measured: link-time optimization, so LH's getters inline (about
   half of every size); the queue and the order of tiles (at 320 x 8 the
   DMA went from a wait per piece to a few frames); the palette finding a
   colour it holds by comparison, not by distance (machine and converter
   24 -> 14 frames a play at 320 x 8, 2 at the screen); a mask only at a
   rectangle's edges; 16-bit products for offsets. Where a play at 320 x 8
   goes now: the machine with the converter ~14 frames, filling ~23, DMA ~5;
   at the screen ~2, ~9 and ~5. A small piece lost because the machine
   played the whole list again for every piece: each command was read,
   placed and cut once per piece it touches, and each fill paid its call
   once per piece.

   **Ready fills (2026-12-04).** So the list is now played once per frame,
   into a recorder: the machine and the converter feed
   `lh_draw_fill_backend_*`, which keeps every fill already placed, cut to
   the region and converted (`lh_draw_fill_t`). Then
   `lh_draw_pieces_try_play_fills` walks the pieces: for each row of pieces
   it gathers the fills whose rows of pixels meet it (one interval test, the
   fills are already inside the region), and each piece gets those that meet
   it across, cut to it, in the order of the frame. The walk finds the next
   piece by additions; `lh_draw_rect_round_out` takes a 32-bit path, since
   its 64-bit division was a libgcc call of about 80 000 cycles on the
   68000. The picture is the same for every size; frames, ready fills / the
   old path:

   | piece | full, fills | full, old path | label |
   |---|---|---|---|
   | 320 x 224 (the screen) | 17 | 16 | 2 |
   | 40 x 224 | 19 | 17 | 2 |
   | 320 x 40 | 24 | 24 | 2 |
   | 16 x 224 | 23 | 26 | 3 |
   | 64 x 64 | 34 | 39 | 3 |
   | 32 x 32 | 51 | 68 | 3 |
   | 320 x 8 | 34 | 42 | 3 |
   | 8 x 224 | 28 | 41 | 4 |

   The scene makes 49 fills; recording them costs about 2.6 frames, so with
   few pieces the two ways are equal. At 320 x 8 most of the rest is now
   writing tiles (~24 frames), and much of that is overdraw: the background
   under the cards, the shadow under each body. Not drawing what a later
   opaque fill covers (occlusion) is the next step, to be discussed first;
   absolute fills make it easier.

   **Tried and rolled back (2026-12-04): cells of one colour.** A cell a fill
   covers whole kept only its colour (a byte), and its map entry named one
   of 16 shared solid tiles; only cells an edge crosses got pixels, which
   would save both filling and DMA. On the cards scene it lost: the full
   frame 22 frames against 17. The cards' edges are off the 8-pixel grid,
   so 462 of 1120 cells still need pixels. Sending only those cells broke
   40 DMAs into 216, and each DMA waits for a blank with the checks between
   them squeezed into it (the flush grew from 5 frames to 19). Filling cost
   no less either. Measured per call on the 68000, a 70 x 64 rectangle:
   a plain fill ~26 500 cycles; the same fill leaving its inner cells out
   ~18 000; opening the 41 cells around it ~30 000. **The lesson for the
   next step: on the 68000 a call costs more than its pixels.** One
   `lh_os_system_megadrive_tiles_fill_rect` of a single pixel costs ~3 700
   cycles: the cut, the offset, the masks. Any plan that turns one fill into
   several calls loses, and lowering that fixed price helps every path,
   small pieces most.

   **Done 2026-12-04, step 6b.3: the backend that draws into a plane's map.**
   The rolled-back hybrid kept the pixels of the cells an edge crosses and the
   colour of the rest; this one is pure: a rectangle of one colour is a cell
   of the plane's map, naming a solid tile, and the map is the screen. Three
   bricks, each in its place: `lh/os/system/megadrive/upload.h` (the DMA in
   vertical blank, now the root both backends send through),
   `lh/os/system/megadrive/tileset.h` (the 16 solid tiles of a line of CRAM,
   512 bytes, and the tile index each colour has) and
   `lh/os/system/megadrive/draw/map.h` (the backend: a fill is a rectangle of
   cells, rounded out to whole cells, and a flush is one DMA of 4096 bytes).
   The pixel path kept its tiles; it now sends them through the same upload.

   Measured in BlastEm 1.0.0 (H40, NTSC, a 320 x 224 piece, `bench/megadrive/
   compare.c`: one list into both backends, then the two pictures compared cell
   by cell):

   | scene | pixel path | map path | cells that differ |
   |---|---|---|---|
   | cards (edges off the grid), full frame | 17 frames | 5 frames | 462 of 1120 |
   | cards on the grid, full frame | 14 frames | 5 frames | 0 of 1120 |
   | one changed label | 2 frames | 2 frames | 0 |

   The map path draws the same picture **cell for cell** when the rectangles
   are on the 8-pixel grid, and 3.4x faster on a full frame — one upload of
   4 KB against 35 KB of tiles in five blanks. What it cannot do, it says: a
   rectangle off the grid is rounded out to whole cells, so the cards scene's
   edges differ in the 462 cells an edge crosses (the same 462 the hybrid
   needed pixels for), and a changed label costs the same in both paths — the
   pixel path sends a few tiles, the map path the whole map.

   The two backends are alternatives, not one drawing into the other: the
   picture's tiles and the tileset's tiles both want the first tiles of VRAM.
   That is why both are in the tree for now and the cartridge picks one
   (`docs/cleanup.md`).

   **Cut 2026-12-07 (owner): the pixel path is gone.** `draw.h`, `draw.c` and
   `draw/fields.h` were removed, `tiles` was trimmed to what the tileset uses,
   `screen` to its constants and `screen_fill`, and the `cards` stand with
   them; `compare.c` is now a map-path-only stand that checks the map read
   back from VRAM against frozen expected cells (`docs/design/megadrive.md`,
   slice S1). The numbers above stay as the record of what both paths
   measured.
7. **Speed of what exists, on the host (2026-12-04).** No new primitive and no
   change of scheme: what was already there was measured, and the slow roots
   were fixed. i7-3770K, GCC 16.1 `-O3` with LTO, the reference rasterizer
   into a 480 x 320 memory target, the cards scene of section 9 (49 fills,
   2.77 screens of pixels).

   - **The fill's root** — `lh_memory_set_pattern` stores a 2-, 4- or 8-byte
     pattern as a pre-repeated word: a full frame 245 → 108 µs, a 110 x 96
     fill 6.2–7.5 → 1.73 µs.
   - **The blend's root** — `lh_draw_color_blend_over` mixes the four channels
     in one 64-bit word (two multiplies instead of eight, shifts instead of
     four divisions by 255), a pixel is written as one word
     (`lh/core/bit/endian.h` through `lh/core/memory/word.h`), and
     `lh_draw_target_blend_span` takes the row's address once: a 472 x 312
     translucent fill 645 → 492 µs, the cards scene with translucent shadows
     739–827 → 459 µs.
   - **The translucent fill's root** — `lh/core/draw/span.h` (the same
     afternoon): what does not change from pixel to pixel is worked out once for
     a span, and the pixels are mixed in memory order in 16-bit lanes, four a
     step on a CPU with SSE2 and one by one on any other — `lh/core/bit/lanes.h`
     in vector form, where the division by 255 is one multiply-high by 257. A
     480 x 320 translucent fill 539.8 → 54.2 µs (the same fill opaque costs
     25.4 µs, the memory's ceiling), a 110 x 96 one 76.7 → 4.96 µs, the kernel
     0.41 ns a pixel against 3.5 ns for a pixel blended on its own; the cards
     scene with translucent shadows 571.2 → 126.6 µs, so a shadow frame costs
     1.5 times an opaque one instead of 6.4. An AVX2 level was written, measured
     and rolled back: on Ivy Bridge a 256-bit integer operation is two 128-bit
     ones, and the span went 310 ns against 268 ns for SSE2.
   - **Occlusion of fills** — `lh/core/draw/occlusion.h`: a later opaque fill
     takes the pixels under it out of the fills before it, but only when it
     takes more than half of the fill (a rasterizer pays for rows and bytes,
     so a cut that leaves most of a fill behind costs more than it saves). A
     full frame 86 → 76 µs, with translucent shadows 459 → 83 µs, a changed
     label 0.88 → 0.50 µs; the picture is the same bytes.
8. **Speed of what exists, on the 68000 (2026-12-04).** The same rule as item 7,
   on the Mega Drive: no new primitive, no change of scheme. The stand
   (`bench/megadrive/compare.c`) played the list into both backends while a
   probe read the VDP's HV counter and the frame counter, so every phase was
   measured in scanlines (488 cycles a line, H40 NTSC) and every brick in cycles
   a call, through a `volatile` pointer to the function so that the optimizer
   could not fold the repeats away. Before the two fixes below, one fill of the
   cards scene cost about 10 100 cycles, of which drawing its cells was about
   1750: **on the 68000 a call costs more than its pixels** — the same lesson
   the hybrid left, now measured for the whole path.

   - **The array's root** — `lh_array_push_back` asked for the capacity in
     elements, and the element count is the byte size divided by the element
     size: two `divu` a push, about 300 cycles. It compares bytes now
     (`components/core/src/lh/core/array.c`): one push 1551 → 1086 cycles, the 49 commands of a
     frame 275 224 → 252 556, the machine's phase 565 → 518 scanlines.
   - **The map cell's root** — a cell is a 16-bit field of a word-aligned
     buffer, written through the any-address form, which is two byte stores on
     a 68000. `lh/core/memory/word.h` grew the case that was missing
     (`lh_memory_word_load_u16` / `_store_u16`, type
     `lh_memory_word_aligned_u16_t`) and `lh/core/bit/endian.h` the pair
     `lh_bit_pack_be16_aligned` / `lh_bit_unpack_be16_aligned`: a fill of 8
     cells 1397 → 1159 cycles, of 64 cells 4624 → 3519, the fills' phase
     537 → 467 scanlines (cards) and 453 → 426 (grid). A full screen of 1120
     cells went the other way, 19 892 → 22 967 cycles: in a wide row the
     compiler stores a word a cell where it used to store a long for two cells.
   - **What the frames say** — the cards scene on the map path 6 → 5 frames, the
     grid scene on the pixel path 15 → 14; the pictures are the same cells (462
     and 0 of 1120 differ). The metric is quantized by the vertical blank: a
     play that ends inside a blank still costs the frame, so a gain in scanlines
     does not always give a frame.
   - **What is left, and whose choice it is** — with a piece as large as the
     screen, recording the fills into an array and replaying them piece by
     piece costs about 3227 cycles a fill (the push, 1086, and the `pieces`
     wrapper, about 1650), some 30% of a full frame on the map path. Playing
     the list straight into the map backend would take that out, but the entry
     point is the host's choice (step 6b.3). A damage upload would cut the DMA
     of the map — 4 KB a frame — and not the number of frames.
   - **68000 follow-up & `lh/core/draw/occlusion.h` (2026-12-05)** — fixing the
     root bricks on 68000 (`mulu.w` in `lh_numeric_mul_u16_full` / `_usize`,
     `ext.l` in `lh_draw_scalar_unpack`, direct `lh_math_rect_try_get_intersection`
     and `_intersects`, removing double copies in `lh_draw_state_try_measure`)
     moved `cards` on `320x224` (`frames_machine` 13 → 12, `frames_clear`
     25 → 24, `frames_fill` 53 → 52, `compare` pixel path 16 → 15 / 14 → 13)
     and `compare` on `320x8` (map 9 → 8, grid pixel 19 → 18).
     In `lh/core/draw/occlusion.h`, replacing 64-bit `__muldi3` area tests with
     `lh_numeric_mul_u16_full` and avoiding stack `overlap` copies on
     non-overlapping pairs cut `BM_draw_occlusion_pass_full` on the host from
     `4372 ns` to `3487 ns` (`BM_draw_occlusion_full` `37.5 µs` vs `42.4 µs`
     without occlusion). On the 68000 (`cards`, `320x224`), wiring `occlusion`
     before `palette` cut `tiles_fill_rect` work (`28 → 21` frames over 5 runs,
     `-1.4` frames/frame), but the `O(n^2)` pass and second fill array added
     `+20` frames (`+4.0` frames/frame), and multi-cover background cutting
     fragments into `2x2` notches that slowed down both x86
     (`38.4 → 48.6 µs`) and 68000 (`+5` frames for `occlusion`, `0` saved in
     fills). So `occlusion` stays single-cover (`> 50%`) and is left off on
     68000 `cards`.
   - **`frames_machine` roots on 68000 (2026-12-05)** — three more root fixes
     behind `lh_draw_machine_try_play` and its converter/array path:
     1. `lh_memory_typed_has_size` (`lh/core/memory/typed.h`) checks whether a
        typed block fits `count` elements via `lh_numeric_mul_u16_full`
        instead of dividing `bytes / type_size` (`__udivsi3`) on every
        `lh_array_try_insert_of` / `lh_array_try_reserve` /
        `lh_memory_typed_is_valid_index`.
     2. `lh_draw_palette_try_convert` (`lh/core/draw/palette.c`) checks exact
        RGB matches via `lh_draw_palette_try_find` first while
        `lh_draw_palette_find_nearest` stays out-of-line
        (`LH_ATTRIBUTE_NO_INLINE` in `lh/core/attribute/no_inline.h`), cutting
        the fast-path prologue on 68000 from 10 saved registers
        (`moveml d2-d7/a2-a5`) to 2 (`a2`, `d2`), and `lh_draw_color_is_same_rgb`
        masks `a ^ b` (`cmpil #255`) instead of shifting every entry right by 8.
     3. `lh_bit_unpack_le16` and `lh_bit_unpack_le32` (`lh/core/bit/endian.h`)
        on m68k read bytes directly in little-endian order so GCC's `bswap`
        pass does not re-assemble big-endian and emit `ror.w #8` / `lsl.l #8`
        on every unpacked coordinate and colour.
     Together on `cards` (`320x224`, 5 runs): `frames_machine` `12 → 10`,
     `frames_clear` `24 → 23`, `frames_fill` `52 → 50`, `frames_full`
     `16 → 15`, `frames_full_list` `15 → 14`; on `320x8`: `frames_machine`
     `12 → 10`, `frames_clear` `34 → 33`, `frames_fill` `85 → 84`,
     `frames_full_list` `31 → 30`.
   - **Pre-clipped fills in the Mega Drive backend (2026-12-05)** —
     `lh_draw_backend_t` guarantees that every rectangle passed to
     `fill_rect` is already placed and cut to `damage`, yet
     `lh_os_system_megadrive_draw_fill_rect` routed every strip fill through
     the clipping `lh_os_system_megadrive_tiles_fill_rect`, paying a full
     cross-TU `lh_math_rect_try_get_intersection` call (~300 calls/frame on
     `320x8`). Extracting the unchecked fast brick
     `lh_os_system_megadrive_tiles_fill_rect_inside`
     (`components/os/src/lh/os/system/megadrive/tiles.h`) and calling it from
     `lh_os_system_megadrive_draw_fill_rect` (while `tiles_fill_rect` clips
     and delegates to it) cut `cards` on `320x8` (`frames_fill` `84 → 74`,
     `frames_full` `22 → 20`, `frames_full_list` `30 → 26`; `compare`
     pixel path `22 → 19` / `18 → 17`) and `320x224` (`frames_fill`
     `50 → 49`).
   - **Translucent fill & pattern alignment on 68000 (`bench/megadrive/blend.c`, 2026-12-05)** —
     a new BlastEm stand fills a `110 x 96` (`42,240`-byte) `lh_draw_target_t` in
     Mega Drive Work RAM (5 runs each, NTSC frames / scanlines via VBlank count +
     HV phase):
     1. `lh_memory_set_pattern` (`components/core/src/lh/core/memory.c`) previously required both
        `(addr & (w - 1)) == 0` AND `phase == 0` before entering the aligned
        word-store loop; on a 2-byte aligned buffer (`0x00ff084a` in `.bss`), a
        4-byte pixel fill could never zero both modulo 4 simultaneously and spent
        every row in byte stores (`175` frames / `45,862` lines). Aligning `out`
        by address alone and rotating `rep` by `phase` once per row cuts the
        opaque 5-run fill to **`15` frames / `4,059` lines** (`~11.3x` faster).
     2. `lh_draw_span_blend` (`components/draw/src/lh/core/draw/span.c`) and
        `lh_draw_color_blend_over` (`components/draw/src/lh/core/draw/color.c`) used 64-bit
        lane products (`__muldi3` in libgcc on 68000), taking `914` frames
        (`239,494` lines) for `lh_draw_span_blend` vs `512` frames (`134,357`
        lines) for pixel-by-pixel `lh_draw_color_blend_over`. On
        `LH_COMPILER_ARCH < LH_COMPILER_ARCH_64`, computing the four channels in
        16-bit arithmetic via `lh_numeric_mul_u16_full` (`mulu.w`) and
        `lh_bit_lanes_div_255_rounded_u16` (`lh/core/bit/lanes.h`) eliminates
        `__muldi3` completely, cutting the 5-run `110 x 96` translucent fill to
        **`251` frames / `65,856` lines** (`3.64x`), pixel-by-pixel to
        **`268` frames / `70,249` lines** (`1.91x`), and end-to-end
        `lh_draw_machine_play` through `lh_draw_target_backend_t` over
        `lh_memory_heap_t` (opaque + translucent) from `1087` frames
        (`284,794` lines) to **`267` frames / `69,969` lines** (`4.07x`, `0`
        pixel mismatches).
9. Entities on top: the flat tree, onPaint, the damage journal, input.
10. Styles and themes (section 7), when the owner returns to them.
