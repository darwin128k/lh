# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]
- **ARM memory backends and build isolation**: added explicit ARMv5TE/AAPCS32 and AArch64/Advanced SIMD implementations of all 14 raw operations. The CMake selector lives in root `cmake/`; ARM remains opt-in pending native measurements. Reference benchmark symbols are fully isolated from the selected backend, including LEGACY. ARM926 and Cortex-A53 QEMU tests and Apple Silicon ARM64 are included in the verification matrix.
- **Complete memory kernel implementations**: CMake selects a pure C11 or hosted x86-64 NASM implementation of the raw memory API; the old adaptive kernel is an explicit LEGACY reference. AUTO falls back to C and never implicitly imports libc. Existing public names and return conventions remain. The standalone C11 memory benchmark measures kernel operations without Google Benchmark. Bounded grid searches now use the selected raw find/rfind kernel; unbounded sentinel scans retain their own safe walks. The repeated-byte search, SQL comment termination, Markdown delimiters, and loader comparisons now share LH primitives; ZIP EOCD candidate validation precedes field access. The paired benchmark can link the pinned original memory kernel under benchmark-only symbols. The NASM kernel uses overlap-safe short and medium moves, bounded SIMD search over 64 candidate positions, and independently reduced masks for long comparisons. The benchmark supports isolated `--case OPERATION BYTES` measurements. A separate `lh_test_memory_kernel` conformance executable tests every raw operation against independent byte oracles, immutable inputs, guard pages, and 1/8 MiB data blocks.


- **Freestanding loader linkage**: checked lifecycle wrappers are separately linked from the fallible loader so a kernel using only try functions does not pull in the diagnostic termination path and its 64-bit formatting runtime.

- **Independent reference set (`lh/core/ref/set.h`)**: caller-owned exact tokens protect arbitrary object identities, count live references without duplicating ownership state, reject copied releases and require no allocator or OS. Built on the existing intrusive list; shared by resource managers rather than tied to loaders.

- **Native loader fixture on Windows**: explicitly export the two public data objects by their C names with a module definition file, instead of inferring the DLL export list from object files.

- **Platform-independent loader (`lh/core/loader.h`)**: one synchronous model checks backend ownership transitions, optional activation, reverse unload and rollback. LH OS shared-image open/close and module bring-up/close use it without changing their public layouts. Backends own actual state, format and resource access; failed cleanup is reported rather than silently forcing the next transition.

- **Independent core headers**: the critical-section leave callback includes its own `lh_void` definition. The core test build compiles each public header as the first include of a separate C translation unit, including the generated configuration.

- **Colours and the cursor of a terminal (`lh/core/terminal`)**: added control sequences that go into any `lh_io_writer_t`, without a heap, an operating system or 64-bit arithmetic: `style.h` (sixteen colours, bold, dim, italic, underlined, reversed), `cursor.h` (move, set the position, hide), `erase.h` (a line or the window), and `sequence.h`, the one they are all written with.
  - `input.h`: what is typed at a terminal as `lh_input_event_t`, the events of a window. Takes one byte at a time, so a key may be cut anywhere: text in UTF-8, arrows, Home, End, Page Up and Down, Delete, Backspace, Tab, Enter and Escape, with Shift, Alt and Control. `input/sequence.h` and `input/code.h` say which key a sequence or a character is.
  - `lh_os_terminal_has_sequences` and `lh_os_terminal_set_sequences` (`lh/os/terminal.h`): whether a terminal understands them, and the switch that a Windows console needs.

- **Standard streams (`lh/os/terminal`)**: added `lh_os_terminal_t`, standard input, output or error output as an `lh_io_stream_t`. Text is UTF-8 everywhere, cut anywhere: a Windows console is read and written in UTF-16 underneath, with its code page and mode left alone, and a redirected stream passes bytes unchanged. `lh_os_terminal_is_interactive` says whether a person is there. The native calls are in `lh/os/system/terminal.h`.
  - `lh_str_utf8_get_unfinished_size` (`lh/core/str/utf8.h`): how many bytes at the end of a piece of text start a character that the next piece finishes.
  - On Windows, `lh_os_fs_file_read` of a pipe whose writer is gone answers `0`, the end, as on POSIX, and not a failure.

- **Tests in C (`lh/test`)**: added the component `lh_test`, a CMake target of its own that is not part of `lh`: a list of tests (`lh_test_entry_t`), checks that show both values (`lh/test/check.h`), the choice of tests by name or pattern, a report through a `lh_io_writer_t`, and the exit code (`lh_test_main`). It needs no heap and no operating system.

- **No Modbus emulator bench**: removed `test/emu` (Python programs that play a faulty device) and `lh/os/net/modbus_emu`, the tests that only ran beside them. What it found stays covered by the tests of `lh/core/net/modbus/link`.

- **Tests without GoogleTest and without C++**: LH's own tests are written in C on `lh_test`, one list for each file (`lh/test/list.h`). The submodule `test/lib/googletest` is gone, and `LH_BUILD_TESTS=ON` needs no other repository and no C++ compiler.
  - New in `lh_test`: the place of a test in a loop (`lh_test_at`), rows of numbers (`lh/test/items.h`), floating-point numbers (`near.h`), texts and bytes with their own room (`string.h`, `block.h`), a recording writer (`record.h`), repeatable random numbers (`random.h`) and programs of several files (`list.h`, `lh_test_main_lists`).
  - An enumeration in `lh_test_check_eq` is a number with MSVC too.
  - Breaking for a script that runs a test program: `--gtest_list_tests` is `--list`, `--gtest_filter=<pattern>` is the pattern itself as the argument, and the report ends in `N passed, N failed, N skipped`.

- **The library in parts (CMake)**: seven static libraries, each over the ones it needs: `lh_core` (the foundation), `lh_draw` (drawing and fonts), `lh_net` (addresses, Modbus, HTTP), `lh_data` (XML, JSON, JavaScript, ZIP, CSV and the other formats, the SQL contract), `lh_rail` (tasks), `lh_os` (windows and the operating system), `lh_ui` (controls), and `lh`, a CMake name for all of them at once with no archive of its own. Headers and symbols are unchanged, and `target_link_libraries(app lh)` works as before. Each is a project of its own under `components/`, with its `include/` and `src/`, and its tests in `test/components/<component>/`; the include names (`lh/core/...`) are the same. A component sees the headers of what it stands on and of nothing else, so an include upwards does not compile.
  - Breaking for a build that names the sources or the include folder by hand: `include/` and `src/` are now `components/*/include` and `components/*/src`; the template of `lh/config.h` is `components/core/include/lh/config.h.in`.
  - Breaking for a build that names the archive by hand: `liblh.a` no longer holds everything; link `lh_ui`, `lh_os`, `lh_rail`, `lh_data`, `lh_net`, `lh_draw` and `lh_core`, in this order. The archives are in the build root.

- **The interface without the operating system**: `lh_ui` stands on `lh_draw` and `lh_core` alone, so a host with no OS layer links the controls. The clipboard contract the text area takes moved from `lh/os/` to `lh/core/`.
  - Breaking for a host that took it from an unreleased version: `lh/os/clipboard.h` and `lh/os/clipboard/backend/memory.h` are now `lh/core/clipboard.h` and `lh/core/clipboard/backend/memory.h`; `lh_os_clipboard_*` is `lh_clipboard_*`. The system backend keeps its place and names: `lh/os/clipboard/backend/system.h`, `lh_os_clipboard_backend_system_*`.
  - Breaking for a host that links `lh_ui` alone and uses the OS layer: name `lh_os` too.

- **Range by size (`lh/core/util/interval`)**: added `lh_interval_ropen_contains_range_by_size`, whether `inner_size` values from `inner_lower` lie inside `[outer_lower, outer_upper)`, without computing an end that could wrap. `lh_memory_view_from_offset`, `lh_math_slice_get_sub` and the TrueType table lookup share it instead of three copies of the test.

- **Filesystem contract (`lh/os/fs`)**: added `lh_os_fs_t` (`lh/os/fs.h`) and `lh_os_fs_backend_t` (`open`, `close`, `read`, `write`, `remove`) with a system backend (`lh/os/fs/backend/system.h` over `lh/os/fs/file.h`), allowing hosts without a native filesystem to supply custom/virtual storage.

- **Native popup/context menu contract (`lh/os/menu`)**: added `lh_os_menu_t`, `lh_os_menu_backend_t`, `lh_os_menu_item_t` (action, separator, checkable item), and `lh_os_menu_popup` with a system backend (`lh/os/menu/backend/system.h` over `lh/os/system/menu.h`: Win32 `CreatePopupMenu`/`TrackPopupMenuEx`, AppKit `NSMenu`/`popUpMenuPositioningItem:`, and a POSIX stub).

- **On-demand paint & file drag-and-drop (`lh/os/window`)**: added `lh_os_window_invalidate` (`invalidate` backend slot), `lh_os_window_set_on_paint` / `lh_os_window_on_native_paint` (Win32 `WM_PAINT`, AppKit `drawRect:`, X11 `XClearArea`/`Expose`), and `lh_os_window_set_on_drop_files` / `lh_os_window_on_native_drop_files` (Win32 `DragAcceptFiles`/`WM_DROPFILES`, AppKit `NSFilenamesPboardType`).

- **System font discovery contract (`lh/os/font`)**: added `lh_os_font_t`, `lh_os_font_backend_t`, `lh_os_font_family_t` (`ui`, `serif`, `mono`), `lh_os_font_style_t` (`regular`, `bold`, `italic`, `bold_italic`), and `lh_os_font_try_find` with a system backend (`lh/os/font/backend/system.h` over `lh/os/system/font.h`: Win32 `CSIDL_FONTS`, macOS `/Library/Fonts` & `/System/Library/Fonts`, POSIX font directories).

- **Message & confirmation dialogs (`lh/os/dialog`)**: added `lh_os_dialog_buttons_t` (`lh/os/dialog/buttons.h`), `lh_os_dialog_choice_t` (`lh/os/dialog/choice.h`), `lh_os_dialog_backend_message_fn` slot, and `lh_os_dialog_message` / `lh_os_dialog_confirm` with system backend implementations on Win32 (`MessageBoxW`), AppKit (`NSAlert`), and a POSIX stub.

- **Window title, cursor, min size, and DPI scale (`lh/os/window`)**: added `lh_os_window_cursor_t` (`lh/os/window/cursor.h`) and four optional backend slots (`set_title`, `set_cursor`, `set_min_size`, `get_scale`) with portable API (`lh_os_window_set_title`, `lh_os_window_set_cursor`, `lh_os_window_set_min_size`, `lh_os_window_get_scale`) and system backend implementations across Win32 (`SetWindowTextW`, `LoadCursorA`/`WM_SETCURSOR`, `WM_GETMINMAXINFO`, `GetDpiForWindow`/`GetDeviceCaps`), AppKit (`setTitle:`, `NSCursor`/`resetCursorRects`, `setContentMinSize:`, `backingScaleFactor`), and X11 (`XStoreName`/`_NET_WM_NAME`, `XCreateFontCursor`/`XDefineCursor`, `XSetWMNormalHints` `PMinSize`).

- **Markdown scanner (`lh/core/md`)**: added zero-allocation non-owning block (`lh_md_block_next`: headings, paragraphs, thematic breaks, code fences, blockquotes, ordered/unordered list items) and inline (`lh_md_inline_next`: text, code, italic, bold, bold+italic, strikethrough, links, images) scanners over UTF-8 `lh_str_view_t`.

- **Multi-line text editor widget (`lh/ui/textarea`)**: added `lh_ui_textarea_t` over a caller-owned UTF-8 buffer with word wrapping (`lh_font_wrap_next`), click & drag selection (`lh_font_hit_test`), vertical scrolling, `up`/`down`/`home`/`end`/`Shift` navigation, and optional `lh_clipboard_t` copy/cut/paste.

- **File & folder dialog contract (`lh/os/dialog`)**: added `lh_os_dialog_t` and `lh_os_dialog_backend_t` (`open_file`, `save_file`, `open_folder`) with a system backend (`lh/os/dialog/backend/system.h` over `lh/os/system/dialog.h`: Win32 `GetOpenFileNameW`/`GetSaveFileNameW`/`SHBrowseForFolderW`, AppKit `NSOpenPanel`/`NSSavePanel`, and a POSIX stub).

- **Font cursor & line-wrap bricks (`lh/core/font`)**: added `lh_font_get_glyph_advance`, `lh_font_measure_x`, `lh_font_hit_test` (pixel X to UTF-8 code-point boundary), and `lh_font_wrap_next` (zero-allocation word-wrap iterator over UTF-8 text).

- **The version of the library (`lh/version.h`)**: added a generated header with `LH_VERSION_MAJOR`, `LH_VERSION_MINOR` and `LH_VERSION_PATCH` alone, which includes nothing. They were among the options in `lh/config.h`, which now includes it, so existing code keeps working.
  - For a build without CMake: a `config.h` made from the new template also needs `version.h`, made from `components/core/include/lh/version.h.in`.
  - Removed: `lh/lh.h` with `lh_get_version`, and `lh/core/version/fallback.h`, which only it used. The library is static, so the macros say the same. For a value, write `lh_version_initializer(LH_VERSION_MAJOR, LH_VERSION_MINOR, LH_VERSION_PATCH)`.

- **Square root without an FPU (`lh/core/math/float/sqrt/soft`)**: added `lh_math_float_sqrt_soft`, the correctly rounded root in integers, and `LH_COMPILER_ARCH_HAS_FLOAT_SQRT` (`lh/core/compiler/arch/sqrt.h`), whether the target has the instruction. `lh_math_float_sqrt` takes the first where the second is `0`: a build for a CPU without an FPU (Cortex-M0) no longer needs libm's `sqrtf`.

- **Clipboard contract (`lh/core/clipboard`)**: added `lh_clipboard_t` and `lh_clipboard_backend_t` (`has_text`, `get_text`, `set_text`) with an OS-free in-memory backend (`lh/core/clipboard/backend/memory.h` over a caller-owned `lh_str_t`) and a system backend (`lh/os/clipboard/backend/system.h` over `lh/os/system/clipboard.h`: Win32 `CF_UNICODETEXT`, AppKit `NSPasteboard`, and a POSIX stub).

- **Faster JSON strings (`lh/core/web/json/escape`)**: added `lh_web_json_escape_get_plain_size` (the run of a text before the first `"`, `\` or control character, a machine word at a time) and `lh_web_json_escape_is_needed`. The reader and the writer both copy strings by that run instead of testing every byte through the cursor.
  - Removed: `lh_web_json_writer_needs_escape`, now `lh_web_json_escape_is_needed`: the reader stops at the same characters.
  - Host Release benchmark (`bench/src/lh/core/web/json.cpp`, GCC, no LTO), a 151 KiB string: read **778 → 41 µs**, write **136 → 31 µs**; 1 KiB: read 5.5 → 0.94 µs, write 1.29 → 0.64 µs. Text with an escape every eight characters reads about 15 % faster and writes as fast as before; strings of a few characters stay within 0.05 µs.

- **Closing asks the application first (`lh/os/window`)**: `lh_os_window_set_on_close_request` is asked when the user closes the window (caption, Alt+F4, task bar) and may keep it open to save something or to ask; without it the window closes as before. Backends ask through `lh_os_window_can_close`.

- **Audio output (`lh/os/audio`)**: added `lh_os_audio_t`, the system's default output for signed 16-bit samples, as an `lh_io_writer_t`: `lh_os_audio_open` (rate, 1 or 2 channels), `lh_os_audio_write` (queues and never waits), `lh_os_audio_get_queued`, `lh_os_audio_close`. Backends: `waveOut` on Windows, ALSA opened at run time on Linux, AudioQueue on Apple (written, not yet built on a Mac).

- **Translucent windows and what an application asks of an open one (`lh/os/window`)**:
  - `lh_os_window_set_translucent_v`: a window with its own frame takes the shape of its pixels, and their alpha is mixed with the desktop (layered window on Win32, 32-bit visual and SHAPE on X11, a clear `NSWindow` on AppKit).
  - `lh_os_window_set_topmost`, `lh_os_window_set_icon`, `lh_os_window_start_move`, and `lh_os_app_try_get_work_area` for the part of the screen left for windows; four optional slots of `lh_os_window_backend_t` behind them (`set_topmost`, `set_icon`, `start_move`, `get_work_area`), filled by the system backend on every platform.
  - Win32 and X11 now report `lh_input_kind_pointer_enter` / `_leave`, as AppKit did.
  - `lh_os_window_surface_is_valid`; `lh_os_system_window_open` takes a `translucent` argument.

- **PNG encoder (`lh/core/draw/png`)**: `lh_draw_png_try_bound` and `lh_draw_png_try_encode` write an RGBA8888 image through a caller-supplied deflate encoder; the chunk writers under them are public. The zlib checksum is a brick of its own, `lh_hash_adler32` / `lh_hash_adler32_update` (`lh/core/hash/adler`).

- **Image scaling (`lh/core/draw/image/scale`)**: `lh_draw_image_try_scale`, by the area each source pixel covers and weighted by alpha, exact where one source pixel covers the target one. `lh_draw_color_premultiply` (`lh/core/draw/color`).

- **Widget `enabled` flag (`lh/ui/widget`)**: added `lh_ui_widget_is_enabled` / `lh_ui_widget_set_enabled` (default `lh_bool_true`); disabled widgets automatically reject input in `lh_ui_widget_try_handle` and focus in `lh_ui_widget_is_focusable`.

- **Engine-level viewport culling (`lh/core/draw/canvas`, `lh/ui/group`, `lh/ui/scroll`, `lh/ui/list`)**: added `lh_draw_canvas_is_rect_visible` (testing local rects against active `lh_draw_state_t` origin and open clips), automatic off-screen child skip in `lh_ui_group_paint` and `lh_ui_scroll_paint`, and shared `lh_ui_visible_range` used by `lh_ui_list_paint`.

- **JavaScript `while`/`do-while`/`continue`/`try-finally`, `this`/methods, and mark-and-sweep GC (`lh/core/web/js`)**:
  - Added `while`, `do ... while`, `continue`, and `try ... finally` / `try ... catch ... finally` across AST (`kind.h`), parser, writer, and compiler.
  - Added `this` binding on `lh_web_js_vm_frame_t`, `push_this` / `call_method` / `call_prop` opcodes, compound property assignment (`obj.prop += x`), and built-in array (`push`, `pop`, `join`, `slice`, `indexOf`) and string (`charAt`, `charCodeAt`, `slice`, `indexOf`) methods.
  - Added mark-and-sweep garbage collection (`lh_web_js_vm_gc`, automatic threshold trigger in `lh_web_js_vm_new_object`) collecting unreachable and cyclic `lh_web_js_object_t` graphs across stack, globals, locals, frames, and closure upvalues.

- **JavaScript `throw` and `try`/`catch` (`lh/core/web/js`)**: added `lh_web_js_kind_throw` AST/parser/writer support, `lh_web_js_vm_try_t` handler frames (`push_try`, `pop_try`, `throw` opcodes), cross-frame call-stack unwinding, and `catch` binding with closure capture support.

- **JavaScript closures (`lh/core/web/js/vm`)**: lexical scope chain (`scope.h`), upvalue capture descriptors (`upvalue.h`), runtime closure instances (`closure.h`), on-demand local-to-upvalue boxing, and `load_upvalue`/`store_upvalue` opcodes supporting mutable shared state across nested closures.

- **Unified image decoder (`lh/core/draw/image/decode`, `lh/core/draw/image/format`)**: signature-based format detection (`lh_draw_image_detect_format`), `lh_draw_image_try_probe_any`, and `lh_draw_image_try_decode_any` dispatching across BMP, PNG, and baseline JPEG.

- **UI showcase benchmark (`bench/src/lh/ui/showcase.cpp`)**: 480×320 embedded-style dashboard (`panel`, `group`, `button`, `toggle`, `checkbox`, `progress`, `slider`) running on a static 32 KiB `lh_memory_heap_t` buffer with zero `malloc`: full frame **20.14 µs**, damage toggle redraw **19.84 µs**, `list_bytes = 226`, `heap_used_bytes = 8.21 KiB`.

- **UI frame occlusion culling (`lh/ui/frame`)**: `lh_ui_frame_try_render` now routes `fill_rect` frames through `lh_draw_fill_backend` and `lh_draw_occlusion_try_play` when the frame arena has headroom (`>= 2048` bytes free) and no masks/rounded fills are present, skipping fully covered background clears and panels.

- **Baseline JPEG decoder and reusable media bricks (`lh/core/draw/jpeg`, `lh/core/math/idct8x8`, `lh/core/draw/color`, `lh/core/draw/image`)**: added `lh_draw_color_from_ycbcr` (fixed-point BT.601 YCbCr→RGBA), `lh_math_idct8x8` (integer Loeffler 8×8 IDCT), `lh_draw_jpeg_huffman_t` (8-bit LUT + canonical 16-bit Huffman), `lh_draw_jpeg_bits_t` (MSB-first bit reader with `0xFF 0x00` unstuffing), `lh_draw_image_try_byte_size` (shared across BMP/PNG/JPEG, with `lh_bit_unpack_*`), and `lh_draw_jpeg_try_probe` / `lh_draw_jpeg_try_decode` (`SOF0` 8-bit grayscale and YCbCr 4:4:4/4:2:2/4:4:0/4:2:0).
  - Host Release benchmark (`build-bench`, 480×320 RGBA): BMP **44.4 µs** (13.16 GiB/s), PNG **1.75 ms** (329.4 MiB/s), JPEG **4.08 ms** (142.8 MiB/s).

- **BMP and PNG image decoders (`lh/core/draw/bmp`, `lh/core/draw/png`)**: non-owning probe and RGBA8888 decode for 24/32-bit BMP and 8-bit PNG (grayscale, RGB, indexed `PLTE`/`tRNS`, grayscale+alpha, RGBA, all 5 scanline filters, CRC-32 check via `lh_hash_crc32_update`, zlib/DEFLATE via `lh_compress_deflate_try_decode`), plus 480×320 decode benchmarks.
  - Host Release benchmark (`build-bench`, GCC 15.2, LTO): BMP **44–49 µs** (11.4–12.7 GiB/s); PNG improved from **4.28 ms** (136.4 MiB/s) to **1.52 ms** (381.1 MiB/s, **2.82× faster**) after replacing the 8-bit-per-byte loop in `lh_hash_crc32_update` (`crc.c`) with a 256-entry lookup table and unrolling 4-byte `Sub` unfiltering.

- **JavaScript runtime objects, arrays, and native host calls (`lh/core/web/js/object`, `lh/core/web/js/vm`)**: managed `lh_web_js_object_t` objects and arrays (properties, indexed elements, `.length`), `switch`/`case`/`default` and `break` compilation, and `lh_web_js_vm_try_bind_native` for calling C host functions from JS.

- **JavaScript bytecode compiler and VM (`lh/core/web/js/vm`)**: stack-based JS bytecode (`opcode.h`, `program.h`), AST-to-bytecode compiler (`compiler.h`), and bounded execution via `lh_vm_run` (`lh_web_js_vm_step`, `lh_web_js_vm_run`) supporting variables, arithmetic/string/bitwise/logical ops, `if`/`else`, `for`, `return`, functions/call frames (`fn.h`, `frame.h`, recursion, local variables), and budget pause/resume.

- **JavaScript runtime values (`lh/core/web/js/value`)**: tagged `lh_web_js_value_t` (`undefined`, `null`, `bool`, `number`, `string`, `object`) with ECMAScript `ToBoolean`, `ToNumber`, `ToString` (via `lh/core/str/format/real.h` / `parse/real.h`), `===` and `==`.

- **JavaScript parser (`lh/core/web/js/parser`)**: recursive-descent parser over `lh_web_js_lexer_t` producing `lh_web_js_node_t` ASTs (expressions with `lh/core/web/js/precedence.h`, ASI, `var`, functions, control flow, `switch`, `try`/`catch`, arrays/objects, and string unescaping), built on `LH_LIBRARY_OPTION_JS` and verified by round-trip tests through `lh_web_js_writer_t`.

- **Reusable bytecode runner (`lh/core/vm`)**: caller-owned program/counter, pluggable instruction step, bounded execution, explicit halt/fault/end/budget outcomes and resumability. Drawing is the first production instruction set; its display-list format, chunk culling, clipping and backend contract are unchanged. The drawing reader shares the VM cursor; command decoding exposes the consumed byte count. Independent VM tests exercise a second, non-graphics instruction set. See `docs/design/vm.md`.
  - Host Release A/B without LTO: counted draw dispatch 34.617 → 32.918 µs, stateful dispatch 52.389 → 49.682 µs, actual memory raster 75.794 → 78.387 µs per frame; identical command counts and output checksums. See the measurement details in the design note.

- **Correct straight-alpha source-over**: RGB is normalized by both layers’ coverage; zero-alpha destinations preserve the source RGB, and overlapping translucent pixels blend correctly. The general weighted-channel brick is shared by the color and span paths; opaque destinations retain the SIMD/lane fast path, with an explicit `lh_draw_span_blend_with_opaque_destination` guarantee to skip alpha checks. Added independent reference, mixed-span, and layered-fill regression tests.
  - Host measurement (GCC 14.2, Release without LTO, median of 35 batches of 1000 480×320 frames with opaque destinations, same alternating colors and output bytes): old 54.04 µs/frame; checked 68.08 µs/frame; explicit opaque guarantee 57.73 µs/frame. The checked path includes the alpha scan; the guaranteed path skips it.

- **Correctness and memory bounds for TTF, analytical AA and UI groups**:
  - Raster coverage now integrates each column crossed by an edge, rather than assigning the entire scanline segment to its midpoint. New `lh_draw_raster_accumulate_span` exposes the coverage primitive; rasterization checks coordinate and allocation bounds.
  - TTF composite expansion rejects self-references and bounds both depth and total work. The TTF build/rasterize and draw raster APIs take a separate caller-provided scratch arena, reused without advancing its cursor; large automatic arrays are gone. Updated examples and benchmark to the explicit scratch contract.
  - UI group layout/grid/wrap attachment restores mutual exclusion via independent level-one reference setters. Added regression tests for all three issues.

- **Reusable analytical AA rasterizer (`lh/core/draw/raster`) and codebase decomposition**:
  - `lh/core/draw/raster` (`include/lh/core/draw/raster.h`, `include/lh/core/draw/raster/edge.h`, `src/lh/core/draw/raster.c`): extracted the quadratic Bezier flattener (`lh_draw_raster_flatten_quad`) and non-zero winding scanline AA rasterizer (`lh_draw_raster_try_edges`) out of `ttf.c` into `lh/core/draw`.
  - `src/lh/core/font/ttf.c`: switched big-endian reads to `lh_bit_unpack_be16` / `lh_bit_unpack_be32` (`lh/core/bit/endian.h`) and contour rasterization to `lh/core/draw/raster`.
  - `lh/core/compress/brotli`: extracted `lh_compress_brotli_step_block_type` into `brotli/prefix.c` to remove 3× block-switch duplication.
  - `src/lh/ui/group.c`: cleaned up level-1 `set_layout` / `set_grid` / `set_wrap` setters.

- **Responsive UI layout (`lh/ui/widget`, `lh/ui/layout`, `lh/ui/group`) and live-resizing `example/ui_web`**:
  - `lh/ui/widget`: added `flex` weight (`lh_ui_widget_get_flex` / `lh_ui_widget_set_flex`).
  - `lh/ui/layout`: `lh_ui_layout_arrange` distributes remaining main-axis space proportionally across `flex > 0` widgets while keeping fixed widgets intact.
  - `lh/ui/group`: added optional `layout` / `grid` / `wrap` attachment (`lh_ui_group_set_layout` / `_grid` / `_wrap`) and `lh_ui_group_widget_measure` / `lh_ui_group_widget_arrange` so nested groups reflow automatically on `lh_ui_frame_arrange`.
  - `example/ui_web/main.c`: uses nested `layout` + `grid` + `flex` and resizes dynamically with the browser window; covered by `lh_test_ui_layout` and `BM_ui_layout_*` in `bench/src/lh/ui/layout.cpp`.

- **RFC 7932 Brotli decoder (`lh/core/compress/brotli`)**:
  - `lh/core/compress/brotli` (`include/lh/core/compress/brotli.h`, `src/lh/core/compress/brotli.c`): full RFC 7932 Brotli decoder (`lh_compress_brotli_try_decode` / `lh_compress_brotli_decode`) with separate bricks for the 122784-byte static dictionary and 121 transforms (`brotli/dict.h`, `src/lh/core/compress/brotli/dict.c`) and LSB-first bit reader, canonical Huffman trees, and context-map/prefix decoders (`brotli/prefix.h`, `src/lh/core/compress/brotli/prefix.c`). Covered by `lh_test_compress`.

- **TrueType (SFNT) font parser and 8-bit AA rasterizer (`lh/core/font/ttf`)**:
  - `lh/core/font/ttf` (`include/lh/core/font/ttf.h`, `src/lh/core/font/ttf.c`): OS-free non-owning SFNT/TTF parser (`head`, `maxp`, `hhea`, `hmtx`, `loca`, `glyf`, `cmap` formats 4 and 12), simple and compound glyph outline decoder with quadratic Bezier flattening, analytical non-zero winding 8-bit AA coverage rasterizer, and `lh_font_ttf_try_build_font` populating `lh_font_t` in `lh_memory_arena_t`. Covered by `lh_test_font_ttf`.

- **Standalone Web UI player (`example/ui_web`)**:
  - `example/ui_web/main.c` (`lh_ui_web`): standalone app-level web player composing `lh_os_web_app_t` + `lh_os_web_host_t` with `lh_ui_frame_t` and a custom `lh_draw_target_backend_t` serializer — serves an HTML5 `<canvas>` player at `GET /`, app-defined REST JSON at `GET /api/state`, and streams serialized UI draw commands / receives mouse, wheel, text, and key events over WebSocket `/ws` without coupling `lh/core/draw`, `lh/ui`, or `lh/os/web`.

- **Wrapping flow layout (`lh/ui/wrap`) and dropdown selector (`lh/ui/dropdown`)**:
  - `lh/ui/wrap` (`include/lh/ui/wrap.h`, `src/lh/ui/wrap.c`): non-owning left-to-right wrapping layout with `padding` and `gap_x`/`gap_y`. Covered by `lh_test_ui_wrap` (host and `m68k-qemu`).
  - `lh/ui/dropdown` (`include/lh/ui/dropdown.h`, `src/lh/ui/dropdown.c`): non-owning selector with header, popup option list, hover/selection/keyboard `navigate`, `on_change`, and `lh_ui_dropdown_get_widget_api()`. Covered by `lh_test_ui_dropdown` (host and `m68k-qemu`).

- **Text alignment (`lh/ui/align`, `lh/ui/label`) and rounded `toggle` outline**:
  - Added `lh_ui_align_t` (`include/lh/ui/align.h`) and `lh_ui_label_set_align` (`start` / `center` / `end` on both axes, centering vertically by `cap_height`); enabled centered alignment in `list`, `tabs`, `checkbox`, `radio`, `spinbox`, `textbox`, and the buttons in `example/ui_window/main.c`.
  - `lh/ui/toggle`: rounded `toggle` now paints a rounded outer border instead of a rectangular outline when `corner_radius > 0`.

- **Uniform grid layout, UTF-8/scrolling `textbox`, and smoothed 10×14 demo font**:
  - `lh/ui/grid` (`include/lh/ui/grid.h`, `src/lh/ui/grid.c`): non-owning uniform-column grid layout with `padding`, `gap_x`/`gap_y`, and optional fixed `row_height`. Covered by `lh_test_ui_grid` (host and `m68k-qemu`).
  - `lh/ui/textbox`: added full UTF-8 insertion/deletion/cursor boundaries (`lh_str_utf8_*`) and automatic horizontal `scroll_x` cursor tracking. Covered by `lh_test_ui_textbox` (host and `m68k-qemu`).
  - `example/ui_window/main.c`: uses `lh_ui_grid` for button placement and a smoothed 10×14 anti-aliased glyph table over `blit_mask`.

- **UI radio group and integer spinbox widgets (`lh/ui/radio`, `lh/ui/spinbox`)**:
  - `lh/ui/radio` (`include/lh/ui/radio.h`, `src/lh/ui/radio.c`): non-owning 1-of-N radio group over caller-owned option views with rounded indicators, click/`navigate` selection, `measure`, `on_change`, and `lh_ui_radio_get_widget_api()`. Covered by `lh_test_ui_radio` (host and `m68k-qemu`).
  - `lh/ui/spinbox` (`include/lh/ui/spinbox.h`, `src/lh/ui/spinbox.c`): integer `- [value] +` spinbox using `lh_str_ptr_format_sint`, step buttons, keyboard `navigate`, `on_change`, and `lh_ui_spinbox_get_widget_api()`. Covered by `lh_test_ui_spinbox` (host and `m68k-qemu`).

- **UI tabs and checkbox widgets (`lh/ui/tabs`, `lh/ui/checkbox`)**:
  - `lh/ui/tabs` (`include/lh/ui/tabs.h`, `src/lh/ui/tabs.c`): non-owning tab bar and page switcher over caller-owned titles and `lh_ui_widget_t` pages with click/`navigate` selection, active indicator bar, and `lh_ui_tabs_get_widget_api()`. Covered by `lh_test_ui_tabs` (host and `m68k-qemu`).
  - `lh/ui/checkbox` (`include/lh/ui/checkbox.h`, `src/lh/ui/checkbox.c`): OS-free checkbox with optional `lh_font_t` label, `checked`/`hovered`/`active` states, `on_change` callback, and `lh_ui_checkbox_get_widget_api()`. Covered by `lh_test_ui_checkbox` (host and `m68k-qemu`).

- **Optional anti-aliased rounded rectangles (`lh_draw_target_backend_fill_round_aa`)**: added `lh_draw_target_backend_fill_round_aa` and `lh_draw_target_backend_init_aa` in `lh/core/draw/target/backend.h`, keeping the fast integer `lh_draw_target_backend_fill_round` intact and letting hosts opt into sub-pixel corner AA via one backend slot; enabled in `example/ui_window/main.c`. Covered by `lh_test_draw_fill_round` (host and `m68k-qemu`).

- **Zero-allocation UI frame coordinator (`lh/ui/frame`)** (`include/lh/ui/frame.h`, `src/lh/ui/frame.c`): connects root `lh_ui_widget_t`, `lh_memory_arena_t`, `lh_draw_damage_t`, and `lh_draw_backend_t` into `arrange` / `try_handle` / `try_render` with zero heap allocations and damage-only replay. Covered by `lh_test_ui_frame` (host and `m68k-qemu`).

- **UI progress bar and single-line text box (`lh/ui/progress`, `lh/ui/textbox`)**:
  - `lh/ui/progress` (`include/lh/ui/progress.h`, `src/lh/ui/progress.c`): integer-only horizontal progress bar with `corner_radius`, optional border, and `lh_ui_progress_get_widget_api()`. Covered by `lh_test_ui_progress` (host and `m68k-qemu`).
  - `lh/ui/textbox` (`include/lh/ui/textbox.h`, `src/lh/ui/textbox.c`): zero-allocation single-line text input over caller-owned buffers supporting cursor movement (`left`, `right`, `home`, `end`), `backspace`, `delete`, `enter` submit, `on_change` / `on_submit`, clipped label painting, and `lh_ui_textbox_get_widget_api()`. Covered by `lh_test_ui_textbox` (host and `m68k-qemu`).

- **Interactive UI controls (`lh/ui/toggle`, `lh/ui/slider`)**:
  - `lh/ui/toggle` (`include/lh/ui/toggle.h`, `src/lh/ui/toggle.c`): boolean switch with off/on track colours, thumb, hover/active states, `corner_radius`, `on_change` callback, and `lh_ui_toggle_get_widget_api()`. Covered by `lh_test_ui_toggle` (host and `m68k-qemu`).
  - `lh/ui/slider` (`include/lh/ui/slider.h`, `src/lh/ui/slider.c`): integer-only horizontal range slider with pointer drag, keyboard `navigate` stepping, `on_change` callback, and `lh_ui_slider_get_widget_api()`. Covered by `lh_test_ui_slider` (host and `m68k-qemu`).

- **OS-free scrollable viewport (`lh/ui/scroll`)** (`include/lh/ui/scroll.h`, `src/lh/ui/scroll.c`): non-owning scrollable container over any `lh_ui_widget_t` using `lh_draw_canvas_clip` and `lh_draw_canvas_translate`, wheel scrolling (`scroll_x`, `scroll_y` clamped to content bounds), pointer/click coordinate remapping, and `lh_ui_scroll_get_widget_api()`. Covered by `lh_test_ui_scroll` (host and `m68k-qemu`).

- **Rectangular `border` primitive in `lh/core/draw` and OS-free `lh/ui/panel` widget**:
  - `lh/core/draw`: added `lh_draw_command_kind_border` (15 bytes: rect, `0xRRGGBBAA`, `u16` thickness), `lh_draw_canvas_try_border`/`border`, optional `border` slot in `lh_draw_backend_t` (falling back to up to four `fill_rect` strips when null), machine dispatch, and `lh_draw_target_backend_border`. Covered by `lh_test_draw_border` (host and `m68k-qemu`).
  - `lh/ui/panel` (`include/lh/ui/panel.h`, `src/lh/ui/panel.c`): non-owning container widget with background (`fill_rect` or `fill_round`), rectangular `border`, uniform `padding`, and optional child `lh_ui_widget_t`, exposing `lh_ui_panel_get_widget_api()`. Covered by `lh_test_ui_panel` (host and `m68k-qemu`).

- **Rounded `lh/ui/button` (`corner_radius`)**: added `lh_ui_button_get_corner_radius`/`set_corner_radius` (default `0`, keeping `fill_rect` when `0` and emitting `fill_round` when `> 0`); enabled `8 px` rounded corners on the buttons in `example/ui_window/main.c`. Covered by `lh_test_ui_button` (host and `m68k-qemu`).

- **Cross-platform `lh_os_window_present` (X11 and AppKit)**:
  - `src/lh/os/system/posix/window.c`, `x11.*`: added X11 `present` (`XInitImage`, `XPutImage`, `XFlush`, reusable RGBA→BGRA scratch buffer); verified Linux build + `lh_test_os_window_present` in WSL.
  - `src/lh/os/system/apple/window.m`: added AppKit `present` via `CGImageCreate` (packed RGBA `kCGBitmapByteOrder32Big | kCGImageAlphaLast`) and `CALayer.contents`.
  - `src/lh/os/window/backend/system.c`: wired `lh_os_window_backend_system_present` on `_WIN32`, `__APPLE__`, and `__unix__`.

- **Rounded rectangle primitive (`fill_round`) in `lh/core/draw`**: added `lh_draw_command_kind_fill_round` (15 bytes: rect, `0xRRGGBBAA`, `u16` radius), `lh_draw_canvas_try_fill_round`/`fill_round`, optional `fill_round` slot in `lh_draw_backend_t` (falling back to `fill_rect` when null), machine dispatch, and integer-only `lh_draw_target_backend_fill_round` (bit-identical across x86 and 68000). Covered by `lh_test_draw_fill_round` (host and `m68k-qemu`).

- **Scrollable `lh/ui/list`** (`include/lh/ui/list.h`, `src/lh/ui/list.c`): added `scroll_y` (`get_scroll_y`, `set_scroll_y`, `get_max_scroll_y`), mouse wheel scrolling (`lh_input_kind_wheel`, routed via `lh/ui/group`), hit-testing and visible-row culling with scroll offset, and auto-scroll on keyboard `navigate`. Covered by `lh_test_ui_list` (host and `m68k-qemu`).

- **Direct row-pointer `blit` and nestable `lh/ui/group`**:
  - `src/lh/core/draw/target/backend.c`: `lh_draw_target_backend_blit` now composites directly via row pointers (`1.30–1.37 GiB/s`): `BM_ui_frame_blit_target` improves 32.9 / 32.6 → 7.09 / 7.36 µs (10 buttons) and 327.8 / 325.8 → 73.3 / 71.6 µs (100 buttons), ~4.5× faster.
  - `lh/ui/group`: added `rect` (`lh_ui_group_get_rect`/`set_rect`) and `lh_ui_group_get_widget_api` so groups can nest inside another group or layout; covered by `ui_widget.nested_group_works_as_child_widget` (host and `m68k-qemu`).

- **Fixed-buffer bump allocator (`lh/core/memory/arena`)** (`include/lh/core/memory/arena.h`, `src/lh/core/memory/arena.c`): non-owning O(1) bump allocator over caller-supplied buffers with in-place tip reallocation (`try_realloc`), `reset`, and `lh_memory_arena_init_allocator` for zero-`malloc` `lh_array_t` / `lh_draw_canvas_t` recording. Covered by `memory_arena` in `lh_test_memory` (host and `m68k-qemu`). `BM_ui_frame_record_arena` records 10 buttons in 697 ns (`400 B` peak) and 100 buttons in 2978 ns (`1.6 KB` peak) with 0 OS allocations.

- **UI stack layout (`lh/ui/layout`)** (`include/lh/ui/layout.h`, `src/lh/ui/layout.c`): non-owning vertical and horizontal stack layout over ::lh_ui_widget_t arrays with padding, gap, and cross-axis stretch using `lh_ui_widget_measure` and `lh_ui_widget_arrange`. Covered by `lh_test_ui_layout` (host and `m68k-qemu`).

- **UI widget ABI (`lh/ui/widget`, `lh/ui/group`)** (`include/lh/ui/widget.h`, `include/lh/ui/widget/api.h`, `include/lh/ui/group.h`): slot-table component contract (`get_rect`, `measure`, `arrange`, `paint`, `try_handle`, `set_active`) with `lh_ui_button_get_widget_api`, `lh_ui_label_get_widget_api`, `lh_ui_list_get_widget_api`, and non-owning heterogeneous `lh_ui_group_t` container; `example/ui_window` now routes and paints its title, 3 buttons, 3 button labels, and 5-row list through one `lh_ui_group_t`. Covered by `lh_test_ui_widget`.

- **Windows UI window example updated** (`example/ui_window/main.c`): wires the built-in 5×7 `lh_font_t`, `lh_ui_label_t` title and button captions (`PREV`, `OK`, `NEXT`), 5-row `lh_ui_list_t` (`ITEM 1`..`ITEM 5`), and `lh_draw_damage_t` partial redraw/present. Verified via headless PPM dump (`460815` bytes for 480×320).
- **Direct row-pointer `blit_mask` in `lh_draw_target_backend_blit_mask`** (`src/lh/core/draw/target/backend.c`): replaces per-pixel `lh_math_rect_t` 1×1 + `lh_draw_target_fill_rect` calls with direct row-pointer blending and a multiply-free opaque-tint alpha path. `BM_ui_frame_label_target` improves 15.3 → 4.11 µs (10 glyphs) and 76.4 → 20.11 µs (50 glyphs, ~224 MiB/s); `BM_ui_frame_list_target` improves 84.4 → 28.99 µs (5 rows) and 197.6 → 60.96 µs (100 rows).
- **OS-free UI list (`lh/ui/list`)** (`include/lh/ui/list.h`, `src/lh/ui/list.c`): non-owning selectable list over `lh_str_view_t` items with hover/click/navigate input handling, selection callback, optional `lh_font_t` row labels, clipping, and active focus strips. Covered by `lh_test_ui_list` (host and `m68k-qemu`).
- **Benchmarks for label and list** (`bench/src/lh/ui/frame.cpp`, Windows MinGW Release): `BM_ui_frame_label_target` 4.11 µs (10 glyphs) / 20.11 µs (50 glyphs); `BM_ui_frame_list_target` 28.99 µs (5 rows) / 60.96 µs (100 rows, clipped to 320×240). Recorded in `docs/ui-engine-plan.md` §1.3.

- **Damage journal in `lh/core/draw`** (`include/lh/core/draw/damage.h`, `src/lh/core/draw/damage.c`): non-owning journal over caller storage that clips rectangles to frame bounds, merges intersecting rectangles, and collapses to full-frame when capacity is exhausted or damaged area exceeds half the frame; removes the damage-journal debt from `docs/cleanup.md`. Covered by `draw_damage` in `lh_test_draw`.

- **`BM_ui_frame_blit_target` measured** (Windows MinGW Release): 10 buttons 32.9 µs (320×240) / 32.6 µs (1280×720); 100 buttons 327.8 µs / 325.8 µs (~303 MiB/s). Recorded in `docs/ui-engine-plan.md` §1.3.

- **E5 (minimal text: glyph atlas, `blit_mask`, `lh/ui/label`)**:
  - `lh/core/draw`: added `lh_draw_mask_t` (`include/lh/core/draw/mask.h`) and the `lh_draw_command_kind_blit_mask` primitive (`15` packed bytes: rect, `0xRRGGBBAA` tint colour, `u16` mask index), canvas `try_blit_mask`/`blit_mask`, backend `blit_mask` slot, machine `try_play_with_masks`/`try_play_with_resources`, and `lh_draw_target_backend_blit_mask` compositing; converter and fill backends leave `blit_mask` null. Covered by `lh_test_draw_blit_mask`.
  - `lh/core/font`: added non-owning bitmap font and glyph mask atlas (`include/lh/core/font.h`, `lh/core/font/range.h`, `lh/core/font/glyph.h`) with ordered non-overlapping code-point ranges, per-glyph bearing/advance metrics, UTF-8 lookup and single-line measurement (`lh_font_measure_text`). Covered by `lh_test_font`.
  - `lh/ui/label`: added OS-free text label (`include/lh/ui/label.h`) emitting `blit_mask` commands into `lh_draw_canvas_t` at `rect.y + font->ascent`. Covered by `lh_test_ui_label`.

- **Step 3 of 3**: the memory target composites blits with the fill blend rule; the converter and palette backends do not implement blit.

- **Step 2 of 3**: the machine plays blits with an image table and the backend has a blit slot; no target compositing yet.

- **Active `lh/ui` buttons draw a 2-pixel focus frame** using the default colour `0xFFD24AFF`, so keyboard navigation visibly identifies the button activated by Enter.

- **The draw canvas records a blit command** (step 1 of 3; machine and backend come next), carrying a caller-table image index rather than a pointer and using fixed little-endian rectangle bytes.

- **Windows UI window example** (`example/ui_window`): run `lh_ui_window.exe` for a 480x320 scene with three interactive buttons; set `LH_UI_WINDOW_FRAMES=N LH_UI_WINDOW_DUMP=path` for an N-frame headless render and PPM dump.

- **Window pixel presentation** (`lh/os/window`): adds a non-owning packed RGBA surface, the optional backend `present` slot, and `lh_os_window_present`; Win32 presents synchronously with damaged-region GDI `StretchDIBits` and a reusable conversion buffer. X11 and AppKit leave the slot null.

- **The OS-free `lh/ui` scene** (`include/lh/ui/scene.h`, `src/lh/ui/scene.c`): owns no buttons, routes pointer and click events to the topmost hit button, routes window enter/leave to all buttons, cycles active focus for navigation, forwards activation to that focus, unions button damage, and paints all buttons in one draw chunk; `lh_test_ui_scene` covers routing, focus cycling, activation, damage and painting.

- **The UI frame benchmark (`bench/src/lh/ui/frame.cpp`) measures deterministic 10- and 100-button scenes at 320x240 and 1280x720**: record 467/1945 ns with 279/1,449 display-list bytes; machine play 226/232 ns (10 buttons) and 1156/1137 ns (100 buttons); target play 19.8/305 µs (10 buttons) and 23.8/272 µs (100 buttons); backend calls 19/19 and 109/109; record allocations 6/8 and play allocations 0/0; hit testing 16/161 ns per event. All 22 `BM_ui_frame` cases pass on Windows MinGW Release.

- **The first OS-free `lh/ui` brick is a button** (`include/lh/ui/button.h`, `src/lh/ui/button.c`): it consumes semantic input events — the recognizer's `click` (with its count) activates it, raw pointer down/up/move/enter/leave/cancel only move its visual state (idle/hover/pressed), and `activate` reaches it only when the focus owner has marked it active — and paints one `fill_rect` into `lh_draw_canvas_t`. The damaged area after a change is the button's own rectangle. `lh_test_ui_button` (5 tests, including activation via callback and keyboard activation gated by the active flag) passes on Windows and m68k-qemu; the button includes no `lh/os`, no `lh/rail` and re-implements none of the recognizer's gestures.

- **The UI layer is named `lh/ui`, but it is not a platform contract like `rail`**:
  - `lh/ui` is the pure UI model: retained state, layout, hit testing, focus and draw-command emission. It may include core only and never includes `lh/os` or `lh/rail`.
  - `lh/core/draw` already owns the renderer backend contract; no second `ui/backend` or `ui/base` platform table is introduced.
  - The application/host is the composition root: it connects semantic OS input, optional rail timing, `lh/ui`, `lh/core/draw` and pixel presentation to `os/window`.
  - Pixel target and present remain outside the UI model. The first implementation is a pure UI component that receives semantic events and an `lh_draw_canvas_t`.

- **The Mega Drive is removed from lh (owner's decision, 2026-12-14)**:
  - Removed: the `megadrive` configure/build presets and the `LH_PLATFORM` cache option (`CMakeLists.txt`, `CMakePresets.json`); `cmake/toolchain/m68k-elf.cmake` and `cmake/toolchain/m68k-megadrive.cmake`; `cmake/platform/megadrive/` (`crt0.s`, `rom.ld`, `memory.c`, `lh_megadrive_add_rom`); the backend and its pieces in `src/lh/os/system/megadrive/` (VDP, CRAM, tiles, tileset, upload, map backend, frame host); the `lh_test_megadrive` target and `test/src/lh/os/system/megadrive/`; the cartridge stands in `bench/megadrive/`; `docs/design/megadrive.md` and the two `megadrive-*.html` schemes.
  - Kept: the portable `lh/core/draw` (palette, converter, pieces) and every core kernel change the 68000 measurements led to; their comments keep the numbers and no longer name the removed stands. The 68000 and big-endian are still checked with `cmake --preset m68k-qemu` (`cmake/toolchain/m68k-linux.cmake`).
  - `docs/cleanup.md` drops the debts that lived only in the removed stands; the damage journal debt stays, restated without them. `docs/design/drawing.md` marks sections 9 and 10.6 as history; `docs/ui-engine-plan.md` plans for Full / MCU / web.

- **The UI slice harness measures its frame (`test/src/lh/ui/slice.cpp`)**: four tests pin the list size (214 bytes), the backend calls (14 for the whole screen, 4 for one button's damage), no allocation while playing, and 6 allocations while recording; the same on the host and on the 68000 under QEMU.

- **The JS writer is split into public bricks (`include/lh/core/web/js/writer.h`, `src/lh/core/web/js/writer.c`, `test/src/lh/core/web/js/writer.cpp`)**:
  - `lh_web_js_writer_try_write_bare` (one 220-line switch) is now a dispatcher of about 40 lines; each node kind is written by its own public brick: `lh_web_js_writer_try_write_literal` (ident/number/string/regex/null/bool), `..._try_write_array`, `..._try_write_object`, `..._try_write_call` (call and new, with the parentheses for a function expression, `new (f().C)()` and `(function(){})()`), and for the remaining kinds `..._try_write_member`, `..._try_write_index`, `..._try_write_unary`, `..._try_write_update`, `..._try_write_binary`, `..._try_write_assign`, `..._try_write_conditional` and `..._try_write_sequence`. Each is declared in the header with `@brief`/`@param`/`@return`/`@warning` and defined in the file in the tree section; `try_write_bare` is now a switch that only delegates.
  - 24 new GoogleTests in `test/src/lh/core/web/js/writer.cpp`: one happy path and one rejection/edge case per brick, calling the brick directly instead of through the dispatcher.
  - Behaviour unchanged: the output is byte-identical. The 13 pre-existing writer tests and the rest of `lh_test_core` pass, and a differential run of 3,000 random trees (valid and malformed, through `try_write_expression`) produces identical text and identical success flags with the old and the new `writer.c`.
  - Host `ctest`: 30 of 31. `lh_test_os` fails with exit `0xc0000139` here and times out in the untouched `build-gcc` baseline, with these changes stashed, so it is not caused by the split.
  - `clang-format --dry-run -Werror` clean on all three changed files; they were clean before the edit, so the formatter touched only new lines.

- **Date validation no longer truncates out-of-range fields (`src/lh/core/date.c`, `include/lh/core/date.h`, `test/src/lh/core/date.cpp`)**:
  - `lh_date_ymd_is_valid` checked only the minimums and then narrowed year/month to `lh_date_year_t`/`lh_date_month_t` before the calendar test. Month 257 wrapped to January, day 257 to day 1 and year 65536 to year 0, so impossible triples could be reported valid. It now rejects any value above `LH_DATE_MONTH_MAX`, `LH_DATE_DAY_MAX` or `LH_DATE_YEAR_MAX` before narrowing; out-of-range returns false, never a wrapped date.
  - New GoogleTest `date_ymd_is_valid.rejects_out_of_range_checks_calendar` covers 13/0/32, the 65535/65536 year edges, month/day 257, and leap-day boundaries.
  - The header contract now states the ranges and that values are not truncated; this is the only behavior change in the entry.
  - `lh_test_time`: the new test passes; full host `ctest` remains 30 of 31 with the pre-existing `lh_test_os` runtime/socket failure unrelated to this change.

- **The backward word path is a public brick, and a stand measures its own stack (`include/lh/core/memory/std.h`, `src/lh/core/memory/std/words.h`, `test/src/lh/core/memory/std.cpp`, `bench/megadrive/heap.c`, `bench/megadrive/heap.gdb`)**:
  - The word tier of `lh_memory_std_rcopy_bytes` — the one the 68000 measurement of 2026-12-08
    changed — lived inside the non-x86 branch of the file, so no host test compiled it. It is now
    `lh_memory_std_rcopy_words`, declared in `include/lh/core/memory/std.h` and defined in
    `src/lh/core/memory/std/words.h`, compiled on every target; the non-x86 branch of
    `lh_memory_std_rcopy_bytes` is one call of it, and the overlap safety, the strict-alignment rule
    and the 68000 numbers are unchanged.
  - Three new GoogleTests in `test/src/lh/core/memory/std.cpp` compare it with `std::memmove`: a
    word-aligned backward overlap over fifteen sizes and eleven shifts, every pair of misalignments
    0..15 over sixteen sizes, and ranges that do not overlap.
  - **Measured in BlastEm 1.0.0**: all 67 of `probe`'s counters read exactly what they read before
    (`cycles_move_backward` 31,868, `cycles_move_forward` 36,135, `cycles_move_backward_small`
    4,580), five runs; host `ctest`: 31 of 31.
  - `heap.c` measures the stack the linker does not size: `paint_stack` paints 6,676 bytes of the free
    stack before anything else runs on it and `read_stack_low_water` reads it back at the very end —
    the deepest word lies 76 bytes below the top of the painted range, and 6,600 bytes of the paint
    were never touched. With the linker map (`.bss` ends at `0x00FFE0A6`, the stack starts at
    `0x01000000`) that is 1,172 bytes below the top of RAM and 6,854 bytes above `.bss`, so the
    arena could grow to 63,686 bytes with 512 bytes still in hand; it stays at 57,344. The three new
    counters are `stack_paint_bytes`, `stack_low_water_bytes` and `stack_room_bytes`, and `heap.gdb`
    prints 30 values now. The 27 values the stand printed before are unchanged, five runs, and a
    64 KB arena is still refused — now overflowed by 166 bytes, the stand's statics outside it.
  - `clang-format --dry-run -Werror` clean on every changed file; the ROM's bytes are unchanged
    after the stale figures in `heap.c`'s comments were corrected.

- **Mega Drive: a frame on `lh_memory_heap_t` is measured (`bench/megadrive/heap.c`, `bench/megadrive/heap.gdb`, `bench/megadrive/cards_expected.{h,c}`, `bench/megadrive/compare.c`, `bench/megadrive/CMakeLists.txt`)**:
  - New stand `heap.c`: one frame of the cards scene played through the frame host with every buffer
    it needs taken from one `lh_memory_heap_t` over one static arena — the plane's map cells, the
    tileset buffer, the frame host and the display list's array, the last recorded into an array that
    starts empty so the canvas's growth is measured. The frozen cards expectation moved out of
    `compare.c` into `cards_expected.{h,c}`, which both stands link; `compare` prints exactly what
    it printed before.
  - **Measured in BlastEm 1.0.0**, five runs identical to the unit: the frame takes 5,824 bytes of
    heap — 8.9 % of the machine's 64 KB — and the heap charges 34 bytes for the four blocks (map
    cells 4,104, tileset 520, host 392, list 808); the recording makes 1 allocation and 6
    reallocations and the list ends at 793 bytes. A 64 KB arena does not link — overflowed by the
    stand's 166 bytes of other statics — so the arena is 56 KB, with 51,504 bytes free: 1,609 tiles
    of 32 bytes against the 1,120 a full screen of 4-bit tiles needs. The frame costs 4 frames /
    1,031 lines and 0 of 1,120 cells differ from the shared expectation.
  - Host `ctest`: 31 of 31; the Mega Drive ROMs link; `clang-format --dry-run -Werror` clean on
    every changed file. The stack's depth is measured since — see the entry above.

- **Mega Drive: the memory kernel's backward word path is twice as fast (`src/lh/core/memory/std/words.h`, `bench/megadrive/probe.c`, `bench/megadrive/probe.gdb`)**:
  - `lh_memory_std_rcopy_bytes` walked `dst + n` / `src + n` in its word tier, which asks a 68000 for
    `(d8,An,Xn)` on both sides of every load / store pair and re-materialises `w - 1` for every word.
    The tier now walks two machine-word pointers down, eight words a step, with a one-word remainder;
    the byte and 2-byte tiers, the overlap safety and the strict-alignment rule are unchanged, and
    there is no new public API.
  - **Measured in BlastEm 1.0.0**, `probe`'s new counters, five runs identical, none wrapped:
    `cycles_move_backward` 60,934 → 31,868 for 3,968 bytes moved one cell row down inside a
    word-aligned plane map (61.4 → 32.1 cycles a machine word); `cycles_move_forward` 36,843 → 36,135;
    `cycles_move_backward_small` 8,172 → 4,580. `scroll`'s copy frame follows: copy 125 → 66 lines,
    play 53 and flush 25 unmoved, the whole frame 204 → 144 lines, `cells_differing_copy` still 0.
  - `probe`'s 61 pre-existing counters and all eight other stands are unchanged, five runs each; host
    `ctest`: 31 of 31; `clang-format --dry-run -Werror` clean on every changed file. The reason and
    the numbers are in the kernel's own documentation; what is still index-based is in
    `docs/cleanup.md`, and the branch no host test compiled then is a public brick now (the entry
    above).

- **Mega Drive: a scroll by copy is measured (`bench/megadrive/scroll.c`, `bench/megadrive/scroll.gdb`)**:
  - The stand's fourth frame reaches the scrolled picture the way `docs/design/drawing.md` section 4
    names "scroll by copy": the plane's map's rows are moved one cell row down inside the map the
    host draws into, with one call of `lh_memory_std_move` (3,968 bytes, the cells taken through the
    map backend's getters); `list_scrolled` is played over the damage of the strip the scroll exposes
    (320 x 8 at (0, 0)); the whole map is flushed as every frame does.
  - **Measured in BlastEm 1.0.0**, five runs, identical to the unit: copy 0 frames / 125 lines, play
    1 / 53, flush 0 / 25 — **1 frame / 204 lines together**, against 4 frames / 1,031 lines for the
    same picture played again. `cells_differing_copy` 0, the map read back from VRAM against the full
    play of the scrolled list; `cells_written_outside_strip` 0, the strip's play wrote no cell it was
    not given; `flush_bytes_copy` 4,096.
  - The play of the strip is cheap because the machine clips per command, not per chunk:
    `lh_draw_machine_try_run_command` intersects the placed rectangle with the damage, and a chunk
    whose ink misses the damage runs only its state commands.
  - The plain frame's play/flush split reads 835 / 196 where it read 834 / 197 before the frame was
    added — the stand's own shape, with the frames and the 1,031 lines unmoved, and recorded in
    `docs/cleanup.md`. The other two frames are unchanged.
  - Host `ctest`: 31 of 31; the Mega Drive ROMs link; `clang-format --dry-run -Werror` clean on
    every changed file.

- **Mega Drive: a scroll is measured (`bench/megadrive/scroll.c`, `bench/megadrive/scroll.gdb`, `bench/megadrive/scene.{h,c}`, `bench/megadrive/CMakeLists.txt`, `bench/megadrive/{compare,fidelity,exact,exact_fast}.c`)**:
  - New stand `scroll.c`: the cards scene scrolled by 8 pixels — one row of the map's 8 x 8 cells —
    played through the frame host, with the damage journal of `docs/design/drawing.md` section 4
    computed by the stand, since the core has no journal brick. `lh_megadrive_bench_scene_record_cards`
    gained a `shift` parameter for it: a translate around the cards, their own chunks unchanged, the
    ink measured by the canvas with the translate applied; with `0` the list is byte for byte what
    it was.
  - **Measured in BlastEm 1.0.0**, five runs, identical to the unit: the journal of the scroll is 4
    rectangles over 1,053 of 1,120 cells — more than half the screen, so it collapses to one
    rectangle for the whole frame; a scrolled frame costs 4 frames / 1,031 lines, the same as the
    un-scrolled full frame (play 3 / 846 over the union damage, 3 / 849 over the whole screen, flush
    1 / 185 and 1 / 182); 376 of 1,120 cells change, checked against `compare.c`'s frozen
    expectation, and the play over the union damage leaves 0 cells different from the play over the
    whole screen.
  - `compare` and `label` are identical to their logs before the change; `fidelity` is identical in
    40 of 42 counters and all seven dumps, with `lines_cards_play` 820 → 821 and `lines_cards_flush`
    211 → 210 while the frames and the frame's 1,031 lines did not move.
  - Host `ctest`: 31 of 31; the Mega Drive ROMs link; `clang-format --dry-run -Werror` clean on
    every changed file. What the stands still carry of their own is in `docs/cleanup.md`.

- **Mega Drive: the stands share one beam and one scene (`bench/megadrive/{beam,scene}.{h,c}`, `bench/megadrive/{compare,label,fidelity,probe,exact,exact_fast,blend}.c`, `bench/megadrive/CMakeLists.txt`)**:
  - New bench entities: `lh_megadrive_bench_beam_*` (`wait_vblank_end`, `wait_beam_line`,
    `play_start_line`, `elapsed_scanlines`) and `lh_megadrive_bench_scene_*` (the geometry, the cards
    and grid recorders, `set_up_screen`), each linked into every ROM that uses them. Seven stands are
    converted; `ports.c` keeps a `set_up_screen` of its own, which writes only the VDP's registers,
    and `probe.c` its `record_grid_one_chunk`.
  - **Measured in BlastEm 1.0.0** against a fresh baseline on the same tree, five runs each:
    `compare` (12 of 12), `label` (19 of 19) and `blend` (9 of 9) identical; `fidelity` identical in
    40 of 42 counters and all seven dumps, with `lines_cards_play` 821 → 820 and `lines_cards_flush`
    210 → 211 while the frames and the frame's 1,031 lines did not move; `probe` moved 9 cycle
    counters by −730 … +2 cycles (at most −4.9 %) with every line figure unchanged; `exact` moved 28
    timing-derived counters (`cycles_exact_work` 46,470,868 → 46,802,564, 41,491 → 41,788 cycles a
    cell) and `exact_fast` 22 (`cycles_exact_work` 6,032,000 → 6,006,448, 5,385 → 5,362 a cell) — in
    both, every frame and line figure of the play and the flushes stayed where it was.
  - The cycle figures of S4 in `docs/design/megadrive.md` are the re-measured ones; the frames and
    the lines of the slice's tables did not change.
- **Mega Drive: a frame is played by an LH brick (`src/lh/os/system/megadrive/frame/host.{h,c}`, `frame/host/fields.h`, `test/src/lh/os/system/megadrive/frame_host.cpp`, `bench/megadrive/{compare,label,fidelity}.c`, `CMakeLists.txt`, `test/CMakeLists.txt`)**:
  - New `lh_os_system_megadrive_frame_host_t`: one entity that owns the chain a frame goes through —
    the map backend, the table of its slots, the palette, the converter, the table of the converter's
    slots and the machine — and the flush that sends the plane's map to VRAM. `init` takes only what
    the host does not own; `try_play` / `play` run the machine and touch no port; `flush`,
    `try_frame` / `frame` send the map by DMA in vertical blank. Level-1 getters hand out the owned
    members and `get_flush_bytes` says what a flush sends.
  - The host keeps no state of its own and reads the frame counter nowhere: a blank's identity
    needs that blank to have run `LH_OS_SYSTEM_MEGADRIVE_FRAME_SETTLED_PHASE` lines, which is the
    caller's timing, not the host's.
  - Tests: `lh_test_megadrive` 48 → 63 on the host — a list drawn through the host, the rounded-out
    rectangle of S4, the backdrop, the damage, the palette's colours, an empty list, a broken list
    with a death test on `play`, the getters and the chain's wiring, the upload's budget, two
    palettes. The port half is not called there: it is the map backend's flush.
  - The stands that play a frame through the machine call the host: `compare.c`, `label.c`,
    `fidelity.c`. **Measured in BlastEm 1.0.0**, five runs each, one stand at a time: `compare` and
    `label` identical to their logs before the conversion (4 / 3 / 1 frames and every differing
    count 0; the label 1 / 85, the grid control 3 / 769); `fidelity` identical in 40 of 42 counters
    and all seven dumps, with `lines_cards_play` 816 → 821 and `lines_cards_flush` 215 → 210 while
    the frames and the frame's 1031 lines did not move — the HV read between the play and the flush
    fell on the other side of the V counter's five-line repeat, accepted by the owner as an
    artifact of the reading.
  - Host `ctest`: 31 of 31; the Mega Drive ROMs link; `clang-format --dry-run -Werror` clean on
    every changed file. The stands' shared scene and beam helpers moved out a day later, in the
    entry above; what the stands still carry of their own is in `docs/cleanup.md`.
- **Mega Drive: the rounded-out edges are the contract (`src/lh/os/system/megadrive/draw/map.h`, `docs/design/megadrive.md`)**:
  - No API changes. `draw/map.h` now says that the limits it states — a rectangle off the cell
    grid is rounded out to whole cells, a cell holds one colour, nothing is cleared — are the
    contract: a caller may rely on them, and exact edges off the grid are not planned.
  - The reason is measured, not asserted (`docs/design/megadrive.md`, S4, closed 2026-12-07): an
    exact-edge play costs 368 frames written straightforwardly and 54 frames written for speed,
    against 4 frames today and a budget of ten. Even with the two further steps that are estimated
    and not measured, about four times the room remains.
  - The 462 of 1120 cells that differ from the pixel picture in the cards scene are the map path's
    answer; `bench/megadrive/compare.c`'s `expected_cards` — generated by the backend itself, so it
    already holds the rounded picture — is what the backend promises. The stands
    `bench/megadrive/{fidelity,exact,exact_fast}.c` stay in the tree as the record.
- **Mega Drive: the flush goes in the blank the play ended in (`src/lh/os/system/megadrive/{upload.h,upload.c,upload/fields.h,draw/map.h,draw/map.c,draw/map/fields.h,vdp.h,vdp.c,frame.h}`, `bench/megadrive/*`, `cmake/platform/megadrive/megadrive.cmake`)**:
  - The upload knows which blank its bytes belong to: `lh_os_system_megadrive_upload_get_blank` /
    `_set_blank` name the blank (`LH_OS_SYSTEM_MEGADRIVE_UPLOAD_BLANK_NONE` is none), a blank that
    is not the one counted starts at `used = 0`, and
    `lh_os_system_megadrive_upload_try_get_latest_phase` — with its checked form
    `_get_latest_phase` — gives the last line of a blank at which a run of a given size still goes
    at once.
  - A transfer must fit in the lines the blank has left:
    `lh_os_system_megadrive_upload_get_lines_left` keeps
    `LH_OS_SYSTEM_MEGADRIVE_UPLOAD_LINES_MARGIN` (5) lines back for the V counter's repeat,
    `lh_os_system_megadrive_upload_has_room_in_lines` asks the rule `bytes × 38 ≤ lines_left ×
    budget`, and `lh_os_system_megadrive_upload_reserve` refuses a run that cannot end before the
    blank does and waits for the next blank instead. A 4 KB flush must start no later than blank
    line 11.
  - `lh_os_system_megadrive_vdp_wait_vblank_phase` waits for a line of a blank, and
    `LH_OS_SYSTEM_MEGADRIVE_FRAME_SETTLED_PHASE` (2) names the line from which the frame counter
    is no longer a frame behind the beam.
  - **Breaking:** the frame enters the map backend directly — `machine -> converter -> map backend`
    — and the backend has a `begin` slot (`lh_os_system_megadrive_draw_map_begin`) that keeps the
    damage in whole cells. `lh_os_system_megadrive_draw_map_try_get_cells` is the brick that rounds
    a rectangle out to the cells it touches, and `fill_rect` writes only the cells inside the
    frame's damage (`lh_os_system_megadrive_draw_map_get_damage`).
  - **Breaking:** removed `LH_MEGADRIVE_PIECE_WIDTH` / `_HEIGHT` and their CMake options: with the
    frame entering the map backend directly, no stand builds a piece any more.
  - Tests: `lh_test_megadrive` 30 → 44 in total; `upload.cpp` holds the blank, the lines left,
    `reserve` and its death test, `draw_map.cpp` the cells a rectangle covers, the damage and the
    clipping. Host `ctest`: 31 of 31 pass; the Mega Drive ROMs link.
  - **Measured in BlastEm 1.0.0**, five runs each, identical within every stand: `label` — the grid
    control 3 frames / 769 lines, the label 1 / 82 (the play 0 / 57, the flush 1 / 25), started at
    line 163 with the flush called at blank phase 260, 8 cells changed; `compare` — 4 / 3 / 1 frames,
    every `cells_differing_*` 0; `ports` — every differing count 0, `upload_frames` 3,
    `flush_bytes` 4096. The wait the slice removes: 282 → 82 lines for the play and the flush
    together, 204 → 25 lines for the flush alone. `frames_label_map` is 1 and cannot be 0 at this
    length: the frame counter counts blank starts, and the blank the flush needs begins after the
    play.
  - What the measurement says about the length of a play is written down in
    `docs/design/megadrive.md` (S3b): the same play takes 57 lines in `label.c` and 71 in
    `probe.c`, which is the compiler's doing — `label.elf` inlines the whole chain into
    `lh_draw_machine_play`, `probe.elf` keeps the bricks out of line because the stand measures
    them through `volatile` pointers. `LABEL_PLAY_LINES` is the stand's own number, not a bound,
    and a play that crosses the start of a blank pays for the level-6 interrupt (71 → 77 lines).
  - Fixed in `bench/megadrive/probe.c`: a window that ran past a whole frame read back as a short
    one — `cycles_per_run_command` was 349 with `wrapped_run_command` = 0, because the `wrapped_*`
    flags compared the phase alone and a whole frame leaves the phase ahead. The stand now asks
    `window_wrapped` (the phase falling back, or a whole frame elapsed) and repeats the command step
    8 times: 4,356 cycles, no wrap.
- **Mega Drive: a transfer is cut by the lines a blank has left (`src/lh/os/system/megadrive/{upload.h,upload.c}`, `test/src/lh/os/system/megadrive/upload.cpp`, `bench/megadrive/fidelity.c`)**:
  - New `lh_os_system_megadrive_upload_get_blank_run`: the largest run a vertical blank takes from
    its first line — 6,224 of the 7,168 bytes of a budget, the 33 lines a blank offers once
    `LH_OS_SYSTEM_MEGADRIVE_UPLOAD_LINES_MARGIN` (5) is off.
  - **Breaking:** `lh_os_system_megadrive_upload_get_part` cuts a transfer by that run and not by
    the budget alone, and `lh_os_system_megadrive_upload_reserve` checks that the run it is asked
    for fits in it (`lh_runtime_error_code_out_of_range`). Until now a run of more than 6,224 bytes
    was one part: the blank the upload waited for took it at its first line and nothing asked
    again, so it could run past the blank into the active display. Nothing in the tree sent such a
    run — the map's flush is 4,096 bytes, 22 lines — but the tiles S4 would add make the map and
    the tiles together 6,528 bytes, 35 lines.
  - A transfer of three budgets (21,504 bytes, `bench/megadrive/ports.c`) now takes four runs
    instead of three.
  - Tests: `lh_test_megadrive` 44 → 48 in total; `upload.cpp` holds the run of a blank, its
    agreement with `has_room_in_lines` at the boundary, the parts a transfer larger than a blank is
    cut into, and the death test of `reserve`. Host `ctest`: 31 of 31 pass; the Mega Drive ROMs
    link.
  - **Measured in BlastEm 1.0.0**, five runs each, identical within every stand: `label` — the label
    1 frame / 85 lines (82 before), of which the play 0 / 57 and the flush 1 / 28 (25 before), a
    flush called two lines into a blank 0 / 25 (23 before) and the same after a read of the status
    port and of the budget 0 / 25 (24 before); `fidelity` — every count unchanged but
    `map_tile_blanks` 1 → 2, which now agrees with `map_tile_lines_blanks`, and the play and the
    flush of the scene moved a line between them (816 / 215, 1,031 together); `ports` — every
    differing count 0, `upload_frames` 3 → 4, `flush_bytes` 4096; `compare` and `probe` unchanged.
  - The three lines the cut takes from a flush are the price of computing the run of a blank once a
    part: the flush of the label starts two lines before the blank, and a formulation that asked the
    rule of the lines first lost the frame (2 frames / 344 lines), because the rule's overflow check
    divides by the budget.
- **Mega Drive: the vertical blank is read from the beam, not from the status flag (`src/lh/os/system/megadrive/{vdp.h,vdp.c,upload.c}`, `bench/megadrive/*`)**:
  - Status bit 3 is the latched vertical-interrupt flag: the VDP sets it when the blank starts and
    **clears it when the status register is read**. It is a latch for the interrupt, not a level
    that says where the beam is. `lh_os_system_megadrive_vdp_is_vblank`, `wait_vblank_start`,
    `upload_reserve` and the stands' `wait_vblank_end` all asked it the beam question anyway, so on
    real hardware any earlier read of the status port made `upload_reserve` believe the beam had
    left the blank and wait a whole frame, and the stands' wait for "the first line of the active
    display" returned at once. BlastEm keeps the bit set across reads, which is why every
    measurement here looked right.
  - New public bricks in `vdp.h`, pure functions of an HV word and host-tested:
    `lh_os_system_megadrive_vdp_get_beam_line` (the beam's line, 0..261, undoing the V counter's
    jump from `0xEA` back to `0xE5`), `lh_os_system_megadrive_vdp_is_beam_in_vblank`,
    `lh_os_system_megadrive_vdp_get_vblank_phase`, and the geometry constants
    `LH_OS_SYSTEM_MEGADRIVE_VDP_LINES_PER_FRAME` (262), `LH_OS_SYSTEM_MEGADRIVE_VDP_VBLANK_START_LINE`
    (224) and `LH_OS_SYSTEM_MEGADRIVE_VDP_VBLANK_LINES` (38). `upload_reserve` and
    `wait_vblank_start` now read the beam; the stands' waits and `dma.c`'s fit test go through the
    same bricks. A limit, documented in the bricks: the V counter **repeats** — `0x00..0xEA` is 235
    lines and `0xE5..0xFF` is 27, so `0xE5..0xEA` occur twice per frame and one HV word cannot tell
    the passes apart; `is_beam_in_vblank` stays exact, `get_vblank_phase` can step back five lines.
  - **Breaking:** `LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_VBLANK` →
    `LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_VINT`, and `lh_os_system_megadrive_vdp_is_vblank` →
    `lh_os_system_megadrive_vdp_is_vint_flag_set`; the old names said the bit was a beam position.
  - Tests: `lh_test_megadrive` 26 → 30 in total, `vdp.cpp` now holding 9 of them: the V-counter
    jump, the blank boundaries, the phase values, and an exhaustive check that the blank predicate
    agrees with `v >= 0xE0` over every V value the counter can hold. Host `ctest` 31 of 31.
  - **Measured in BlastEm 1.0.0**, five runs each, identical within every stand: `compare` and
    `ports` unchanged; `label` — the whole-play figures unchanged (grid 7 / 1853, label 1 / 282,
    record 0 / 49, flush 1 / 204), two sub-window line counts moved by one (`lines_label_cells`
    26 → 25, `lines_flush_wait` 246 → 245); `probe` — the list shape and every window total
    unchanged, the per-brick cycle figures 1 to 6% higher because the windows now start a few
    cycles later, and `cycles_copy_off_one` is a real number for the first time: 1759 cycles, no
    wrap (its repetitions were calibrated for the aligned path, about three times cheaper).
  - Not changed, and still the owner's decision: whether a transfer must fit in what is left of
    the blank. The new bricks make it answerable — in `dma.c` a 4096-byte run takes about 20 of the
    blank's 38 lines, so it fits only if it starts no later than blank line 18 — but
    `upload_reserve` still asks only whether the beam is in a blank and whether the budget has room.
  - Unverified without hardware: that the flag is cleared by a read of the status port, and that
    the HV predicate and the flag agree at the blank's edges on a real VDP.
- **Fixed the portable memory kernels' alignment peel (`src/lh/core/memory/std/words.h`, `include/lh/core/memory/std.h`)**:
  - `lh_memory_std_copy_words` peeled with `(d | s) & (w - 1)` — "both are word-aligned". When
    the two sides' alignments differ, stepping them together keeps them as far apart as they
    started, so the peel never ended early and the whole copy ran one byte at a time with the test
    repeated for every byte. The same defect was in `lh_memory_std_rcopy_bytes`, `_compare_bytes`,
    `_rcompare_bytes` and `_xor_bytes`.
  - `copy_words` now tests `(d ^ s) & (w - 1)` — whether a lockstep peel can bring *both* sides
    to a word boundary — and hands a mismatched pair to the new public brick
    `lh_memory_std_copy_mismatched`, which walks two bytes at a time while the parities agree and
    one byte at a time when they do not. It is marked `LH_ATTRIBUTE_NO_INLINE` so `copy_words`
    stays small enough to inline; `copy_bytes`'s non-x86 branch now delegates to `copy_words`
    instead of duplicating the three tiers.
  - On the cartridge `memcpy` **is** `lh_memory_std_copy_words`
    (`cmake/platform/megadrive/memory.c`), so every compiler-emitted struct copy paid for the
    defect. **Measured in BlastEm 1.0.0** (`bench/megadrive/probe.c`, harness 132 cycles): a
    20-byte copy with the source two bytes off a word boundary 1603 → 1153 cycles;
    `lh_array_push_back` of one fill 1967 → 1274.
  - Tests: two new GoogleTests in `test/src/lh/core/memory/std.cpp` — every size against every
    mismatched offset pair, and that `copy_words` hands over only mismatched pairs.
    `lh_test_memory` 319 tests; host `ctest` 31 of 31.
- **Mega Drive: one changed label, measured honestly (`bench/megadrive/{label,compare,probe}.c`)**:
  - `compare.c` and `label.c` took their frame-counter reads inside the lag window of the level-6
    interrupt that keeps the counter (`crt0.s`, `_vblank`): a read there is one frame behind the
    beam, and `elapsed_scanlines` turned that into 262 phantom lines and a frame on every figure.
    Both stands now read two lines into the blank (`wait_blank_settled`), at the price of two lines
    of the blank's 38; `probe.c` measures inside one active-display window with the HV counter
    alone and calibrates its own harness.
  - New stand `bench/megadrive/probe.c` (`probe.gdb`, its ROM): the list's shape and the cost of
    each brick in cycles.
  - **Measured in BlastEm 1.0.0** (H40, NTSC, a 320 x 8 piece, five runs identical in every stand):
    `label` — the grid scene 7 frames / 1853 lines, the label **1 frame / 282 lines**, record
    0 / 49, cells 0 / 25, flush 1 / 204, a flush called inside a blank 0 / 22, a flush called from
    the first line of active display 1 / 245; 3 fills recorded, 8 cells changed. `compare` —
    7 / 7 / 1 frames and 0 of 1120 cells differing in every phase. `ports` — every differing count
    0, `upload_frames` 3, `flush_bytes` 4096. Host `ctest` 31 of 31.
  - **The label was inside its one-frame budget all along** — the "two frames" was the counter.
    What it still pays is the wait for the next blank: record and cells end 74 lines into a
    38-line blank. Removing that wait needs an index of chunks in the list format, a damage-driven
    upload (Q5) and a way for an upload to know which blank it is in — decisions, not roots. See
    `docs/design/megadrive.md`, slice S3.
- **Mega Drive: the map backend's port half is under test (`src/lh/os/system/megadrive/`, `bench/megadrive/ports.c`)**:
  - Split the arithmetic out of the port functions as public bricks:
    `lh_os_system_megadrive_upload_get_part` and `lh_os_system_megadrive_upload_has_room`
    (`upload.h`), `lh_os_system_megadrive_draw_map_get_flush_bytes` (`draw/map.h`),
    `lh_os_system_megadrive_cram_get_address` (`cram.h`). `upload_reserve` now asks
    `has_room`, which cannot overflow where `used + bytes <= budget` could.
  - Added `lh_os_system_megadrive_vdp_get_cram_read_command` (`vdp.h`): the read side
    of the CRAM command, what reads back the colours that were written.
  - Tests in `lh_test_megadrive` (15 → 26): `vdp.cpp` (new — the status bits and the
    command builders), `cram.cpp` (new), `upload.cpp` (+3 — the parts a transfer is cut
    into and what a blank has left), `draw_map.cpp` (+1 — a flush is two bytes a cell).
    `cram.c` joins the test target, and the comment above it now says what is absent and
    why: `frame.c` writes the 68000's status register in assembly and does not compile on
    a host, and the port functions are checked in the emulator.
  - Added the stand `bench/megadrive/ports.c` (`ports.gdb`, its ROM): a CRAM line and
    three colours at an index that is not zero, the tileset, a transfer of three budgets,
    `screen_fill` and a map flush, each read back from the VDP. **Measured in BlastEm
    1.0.0**, five runs: every differing count 0, `upload_frames` 3, `flush_bytes` 4096;
    `compare` unchanged at 8 / 8 / 2 frames and 0 of 1120 cells differing — as the stands read
    then; the frame-counter read was corrected later and the same stands give 7 / 7 / 1. Host
    `ctest`: 31 of 31.
- **Mega Drive: the pixel drawing backend is cut (`src/lh/os/system/megadrive/`)**:
  - **Breaking:** removed the pixel-path backend `lh_os_system_megadrive_draw_*`
    (`draw.h`, `draw.c`, `draw/fields.h`) by the owner's decision of 2026-12-07;
    `lh_os_system_megadrive_draw_map_*` (`draw/map.h`) is the only drawing
    backend, and the "two backends" debt in `docs/cleanup.md` is paid.
  - **Breaking:** `tiles` is now the 4-bit tile alone — `LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE`,
    `LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE` and
    `lh_os_system_megadrive_tiles_get_pair`; the tile buffer, its fills, offsets
    and orders are gone with `tiles/fields.h` and `tiles/order.h`.
  - **Breaking:** `screen` keeps its constants and `lh_os_system_megadrive_screen_fill`;
    `lh_os_system_megadrive_screen_get_tile_index`, `_get_tile_address` and
    `_map` are gone.
  - Removed the `cards` stand (`bench/megadrive/cards.c`, `cards.gdb`) and made
    `bench/megadrive/compare.c` a map-path-only stand: three lists, the map read
    back from VRAM and checked against frozen expected cells (`expected_cards`,
    `expected_grid`, `expected_label`), with `cells_differing_*` and the first
    differing cell for a debugger. `LH_MEGADRIVE_PIECE_WIDTH` / `_HEIGHT` stay for now: the stand
    still builds its piece from them, until S3b takes the piece player out of the map path.
  - Tests: `lh_test_megadrive` lost `screen.cpp` and the parts of `tiles.cpp`
    whose subject is gone. Host `ctest`: 31 of 31 pass; the Mega Drive ROMs link
    (`cmake --build --preset megadrive`). **Measured in BlastEm 1.0.0** (H40, NTSC,
    a 320 x 8 piece, five runs on 2026-12-07): the cards scene 8 frames, the same
    scene on the grid 8, one changed label 2, and 0 of 1120 cells differ from the
    expectation in every phase. The three frame counts were read inside the frame
    counter's lag window and are one frame high each; with the read corrected the same
    stands give 7 / 7 / 1.
- **Fixed `-Wstringop-overflow` in `lh_str_ptr_format_real_fixed`**: the carry
  that shifts the digits right (`9.995` -> `10.00`) now moves at most
  `LH_REAL_GRISU_DIGITS_MAX - 1` bytes, so GCC 16 no longer warns that the
  reverse copy writes before `digits` when a tool is linked against the LTO
  archive. The text it writes is unchanged.
- **Fixed `lh/os/sql/sqlite.h`**: it used `lh_config_require` before including
  `<lh/config/require.h>`, so the header did not compile with
  `LH_LIBRARY_OPTION_SQL_SQLITE` on.
- **`lh/core/xlsx`: a CDATA section is character data**:
  - `lh_xlsx_node_get_content` (`lh/core/xlsx/node.h`) now takes the first text
    child *or* CDATA section, so `<t><![CDATA[a]]></t>` reads as `a` instead of
    nothing.
  - Added `lh_xlsx_node_is_character_data` and `lh_xlsx_node_append_content`
    (same header): the second joins every text node and CDATA section of a node
    in order, and `lh_xlsx_item_append_text` uses it for each `<t>`, so a run
    that mixes them is one string.

- **Cleanup of `lh/core/math` and `lh/core/memory`**:
  - Added `<lh/core/math/float.h>` umbrella for `lh/core/math/float/*` and
    included it along with `<lh/core/math/pow2.h>` in `<lh/core/math.h>`.
  - Removed unused/orphaned math bricks with no callers in `lh`:
    `lh/core/math/fscalar/round.h` (duplicated `lh/core/math/float/round.h`),
    `lh/core/math/isqrt.h`, `lh/core/math/fit.h` (`fit.c`),
    `lh/core/math/rescale.h`, and `lh/core/math/scalar/centre.h`
    (keeping `lh_math_div_round`/`lh_math_div_ceil` tests in `math.cpp`).
  - Narrowed `<lh/core/math.h>` includes across `src/lh/` (`src/lh/core/*`,
    `src/lh/os/*`, `src/lh/rail/*`) to `<lh/core/math/ops.h>` /
    `<lh/core/math/floor.h>` or existing transitive `<lh/core/util/interval.h>`
    / `<lh/core/bit/ops.h>` (also dropping a duplicate include in
    `date/month.c`), put own headers first in `memory/allocator.c` and
    `memory/heap*.c`, and fixed stale references in `lh/core/memory.h` and
    `lh/core/timestamp.h`.
- **68000 / 32-bit root speedups & Mega Drive translucent stand (`bench/megadrive/blend.c`)**:
  - Added `lh_bit_lanes_div_255_rounded_u16` (`lh/core/bit/lanes.h`) and added
    a `LH_COMPILER_ARCH < LH_COMPILER_ARCH_64` 16-bit `lh_numeric_mul_u16_full`
    (`mulu.w`) path in `lh_draw_span_blend` (`src/lh/core/draw/span.c`) and
    `lh_draw_color_blend_over` (`src/lh/core/draw/color.c`), eliminating
    `__muldi3` libgcc calls on 68000 (bit-identical rounding).
  - Fixed `lh_memory_set_pattern` (`src/lh/core/memory.c`) phase-rotation when
    aligning non-word-aligned buffers (`dst % 4 != 0`) so 4-byte pixel patterns
    always enter `lh_memory_word_store` instead of falling back to per-byte loops.
  - Added `bench/megadrive/blend.c` (`blend.gdb`): measured `110 x 96` fills
    on 68000 in BlastEm 1.0.0 (5 runs: opaque `175 → 15` frames / `45,862 → 4,059`
    scanlines; `lh_draw_span_blend` `914 → 251` frames / `239,494 → 65,856`
    scanlines; `lh_draw_color_blend_over` `512 → 268` frames / `134,357 → 70,249`
    scanlines; `lh_draw_machine_play` + `lh_draw_target_backend_t` over
    `lh_memory_heap_t` `1087 → 267` frames / `284,794 → 69,969` scanlines).
- **Centralized config validation & shared requirement guard (`lh/config/check.h`, `lh/config/require.h`)**:
  - Moved the remaining brick-side configuration check (`LH_LIBRARY_OPTION_SIMD_HAVE_AESNI`)
    out of `lh/core/crypto/rijndael.h` into `lh/config/check.h` and expanded
    `lh/config/check.h` to validate all binary (`0`/`1`), enumerated, positive/bounded
    threshold, and required combination rules (`LH_LIBRARY_OPTION_OS_WINDOW` requires
    `LH_LIBRARY_OPTION_OS`; `LH_LIBRARY_OPTION_WEB` requires `LH_LIBRARY_OPTION_COMPRESS`).
  - Added `lh_config_require(option, header)` (`lh/config/require.h`, wrapping
    `lh_assert_static`) and replaced the 52 repeated `#if !LH_LIBRARY_OPTION_*`
    `#error` guards across `lh/os.h` and `lh/os/*` with it.
- **`lh_memory_heap_t` (`lh/core/memory/heap.h`, `lh/core/memory/heap/block.h`, `lh/core/memory/heap/node.h`)**:
  added a general-purpose variable-size static-buffer heap allocator with
  boundary-tag immediate coalescing, two-level segregated free lists
  (`LH_MEMORY_HEAP_FL_COUNT * LH_MEMORY_HEAP_SL_COUNT` buckets), in-place
  shrinking and right-coalescing growth on `realloc`, and
  `lh_memory_heap_init_allocator` / `lh_memory_heap_allocator_*` adapters to
  plug directly into `lh_memory_allocator_t`, containers, and `lh/runtime`.
- **`lh_os_system_megadrive_tiles_fill_rect_inside` (`src/lh/os/system/megadrive/tiles.h`)**:
  added the fast unchecked rectangle fill for rectangles already inside the
  tile buffer's area, delegated to by `lh_os_system_megadrive_tiles_fill_rect`
  after clipping and called directly by `lh_os_system_megadrive_draw_fill_rect`
  per `lh_draw_backend_t`'s pre-clipped contract (`cards` `320x8`
  `frames_fill` 84 → 74, `frames_full` 22 → 20, `frames_full_list` 30 → 26;
  `320x224` `frames_fill` 50 → 49).
- **`lh_numeric_mul_usize` (`lh/core/numeric/mul.h`) and 68000 root fixes for
  drawing and memory**:
  - `lh_numeric_mul_u16_full` and `lh_numeric_mul_s16_full` emit `mulu.w` /
    `muls.w` directly on 68000 (non-ColdFire) GCC/Clang so LTO inlining does not
    fall back to `__mulsi3`; new `lh_numeric_mul_usize` routes 16-bit-fitting
    products through `lh_numeric_mul_u16_full` in `lh/core/memory/typed` and
    `lh/core/memory/typed/allocated`.
  - `lh_draw_scalar_unpack` (`lh/core/draw/scalar.h`) sign-extends via
    `lh_s16_t` (`ext.l` on 68000) on two's-complement compilers.
  - `lh_math_rect_try_get_intersection` and `lh_math_rect_intersects`
    (`lh/core/math/rect.h`) compute intersections directly without intermediate
    structs, `lh_os_system_megadrive_tiles_fill_rect` uses
    `lh_math_rect_try_get_intersection` again, and `lh_draw_state_try_measure`
    avoids double copies when the origin is zero.
  - Added `lh_draw_machine_set_damage` (`lh/core/draw/machine.h`) using
    `lh_math_rect_copy` and removed the raw struct assignment from
    `lh_draw_machine_try_play`, closing that entry in `docs/cleanup.md`.
  - Added `lh_draw_occlusion_cut_by` (`lh/core/draw/occlusion.h`) and switched
    `lh_draw_occlusion_is_more_than_half_of` / `lh_draw_occlusion_get_visible`
    to 32-bit `lh_numeric_mul_u16_full` area checks and direct bounding-box
    rejection without temporary rectangle copies (`BM_draw_occlusion_pass_full`
    4372 → 3487 ns on host).
  - Added `lh_memory_typed_has_size` (`lh/core/memory/typed.h`) and switched
    `lh_memory_typed_is_valid_index`, `lh_array_try_reserve` and
    `lh_array_try_insert_of` to division-free capacity checks via
    `lh_numeric_mul_u16_full` (plus `lh_numeric_mul_usize` in
    `lh_array_get_size_of_bytes` / `lh_array_get_ptr`).
  - Added `LH_COMPILER_ATTRIBUTE_NO_INLINE` / `LH_ATTRIBUTE_NO_INLINE`
    (`lh/core/compiler/attribute/no_inline.h`, `lh/core/attribute/no_inline.h`),
    marked `lh_draw_palette_find_nearest` out-of-line so
    `lh_draw_palette_try_convert` scans exact matches without spilling 10
    registers on 68000, and masked `a ^ b` in `lh_draw_color_is_same_rgb`.
  - Added direct m68k little-endian byte paths in `lh_bit_pack_le16`,
    `lh_bit_unpack_le16`, `lh_bit_pack_le32` and `lh_bit_unpack_le32`
    (`lh/core/bit/endian.h`), eliminating `ror.w #8` / `lsl.l #8` on 68000
    display-list unpacking (`cards` `320x224` `frames_machine` 12 → 10,
    `frames_full` 16 → 15).
- **Plain C implementations for 2D math geometry** (`point.c` / `fpoint.c`,
  `size.c` / `fsize.c`, `rect.c` / `frect.c`): removed the function-generating
  macros `lh/core/math/point/body.h`, `size/body.h` and `rect/body.h` so each
  line compiles and debugs as ordinary functions. Fixed aliasing in
  `lh_math_rect_get_difference` / `lh_math_frect_get_difference` when `out`
  aliases `a`, and aligned `eq` null/NaN handling (`rect` / `point` check both
  pointers before short-circuiting; `frect` / `fpoint` always compare components).
- **`lh/core/memory/std.h`: a pointer is asserted only for the bytes it is asked
  for.** `lh_memory_std_compare` / `lh_memory_std_rcompare` with `n == 0` report
  "equal" whatever the pointers are, and `lh_memory_std_find` /
  `lh_memory_std_rfind` assert a pointer only while its own size is greater than
  0: an empty view (`lh_memory_view_init_empty`, `lh_str_view_empty`) carries a
  null begin, and comparing two of them or searching in one used to end the
  process (`0xC0000005`) instead of answering. An empty needle matches at offset
  0 of any haystack, the empty one included — the semantics of glibc's `memmem`,
  so both `find` and `rfind` answer the haystack itself — and an empty haystack
  holds no non-empty needle. `lh_str_ptr_compare_by_ignore_case` /
  `lh_str_ptr_rcompare_by_ignore_case` follow the same rule, so
  `lh_str_view_equals` on two empty views answers `lh_bool_true` for both
  `ignore_case` values. A null pointer with a size greater than 0 still ends the
  process. Tests in `lh_test_memory` and `lh_test_util`.
- **`lh/core/math/pow2.h`: `2^shift` as `lh_real_t` now lives in math.**
  `lh_math_pow2_real` is the kernel `lh_xpt_ibm_get_value` scales an IBM
  System/360 mantissa by; `lh_xpt_scale_pow2` (`lh/core/xpt/scale.h`) is gone
  and the decoder calls the math brick. The values are the old ones bit for
  bit: 641 shifts and 2567 cells, in a `float` and in a `double` build. Tests
  in `lh_test_math`.
- **`lh/core/bit/lanes.h`: the four 16-bit lanes of a 64-bit word.** The bytes of
  a 32-bit value spread into four lanes (`lh_bit_lanes_widen_u32`), packed back
  (`lh_bit_lanes_narrow_u32`) and divided by 255 rounded to nearest
  (`lh_bit_lanes_div_255_round`) — what an 8-bit blend needs after its two
  multiplies, without a division. `lh_draw_color_blend_over` is now those three
  bricks and nothing else.
- **`lh/core/draw/span.h`: a translucent colour over a whole span of pixels.**
  `lh_draw_span_blend` is the root of a translucent fill: what does not change
  from pixel to pixel (the source's share of the mix, the weight left for the
  pixel) is worked out once for the span, the pixels are mixed in memory order
  in 16-bit lanes, four a step on a CPU with SSE2 and one by one on any other.
  `lh_draw_target_blend_span` hands it the row. The bytes are
  `lh_draw_color_blend_over`'s for every alpha, every width, every offset inside
  a 16-byte block, and for every value a lane can take (all 256 alphas × all 256
  source values × all 256 pixel values). Measured on an i7-3770K (GCC 16.1, `-O3`
  with LTO, medians of five): a translucent fill of a 480 x 320 target 539.8 →
  54.2 µs (the same fill opaque costs 25.4 µs — the memory's ceiling), a
  110 x 96 fill 76.7 → 4.96 µs, a 110 x 12 one 4.98 → 0.858 µs; the kernel costs
  0.41 ns a pixel against 3.5 ns for the blend of one pixel at a time; the cards
  scene with translucent shadows 571.2 → 126.6 µs (85.8 µs without shadows,
  91.3 µs with the occlusion brick). The vector step divides a lane by 255 with
  one multiply-high by 257 — the same value as the scalar brick's shift, add and
  shift — and takes the rounding from the span's constants instead of adding it
  to every pixel: a 480-pixel span 313 → 196 ns.
  An AVX2 level was written, measured and rolled back: on Ivy Bridge a 256-bit
  integer operation is two 128-bit ones, and the 480-pixel span went 310 ns
  against 268 ns for SSE2 at the time. The level is chosen by feature bits
  alone only for SSE2; AVX2 needs to know the microarchitecture.
- **`lh/core/draw/occlusion`: a frame's fills without the pixels later opaque
  fills cover.** `lh_draw_occlusion_get_visible` answers what is left of one
  fill once every opaque fill after it is taken out, as rectangles in the
  caller's room; `lh_draw_occlusion_try_play` / `lh_draw_occlusion_play` draw
  the whole array on a backend, each fill as its parts, in the order of the
  frame — the picture is the one the fills draw without the brick, pixel for
  pixel (tested on a frame of 64 fills at four room sizes). A cover is applied
  only when it takes more than half of the fill
  (`lh_draw_occlusion_is_more_than_half_of`): a rasterizer pays for a fill by
  its rows and by the bytes it writes, so a cut that leaves most of a fill
  behind costs more than the pixels it saves. When the room runs out a part
  stays whole instead of being cut; a part is never dropped. The difference of
  two rectangles is in the brick that owns rectangles:
  `lh_math_rect_get_difference` / `lh_math_frect_get_difference`
  (`lh/core/math/rect`, `lh/core/math/frect`) give 0, 1 or up to 4 strips —
  left, right, above, below. Opacity is read from the colour
  (`lh_draw_color_is_opaque`). Measured on the cards scene (49 fills, 2.77
  screens of pixels, 480 x 320, i7-3770K): a full frame 86 µs without the brick
  and 76 µs with it, the same scene with a translucent shadow 459 µs → 83 µs, a
  changed label 0.88 µs → 0.50 µs. Tests in `lh_test_draw`.
- **`lh_math_rect_copy` / `lh_math_frect_copy`: a rectangle copied through its
  own setters** (`lh/core/math/rect`, `lh/core/math/frect`). The brick that
  carries a rectangle from one place to another for the code that holds one —
  what an assignment of the whole struct would do, which the rules do not
  allow. `lh_draw_occlusion_get_visible` wrote its parts that way; on the
  Cortex-M0 build (`cmake --preset cortex-m0`) it made the compiler call
  `memcpy`, and after the change that object calls no `memcpy`. Tests in
  `lh_test_math`.
- **The blend mixes four channels in one word, and a pixel is written as one
  word.** `lh_draw_color_blend_over` spreads the four channels of a colour into
  four 16-bit lanes of a 64-bit word and mixes them with two multiplies and
  shifts, where four calls of `lh_draw_color_mix_channel` take eight multiplies
  and four divisions by 255; the bytes are the same, checked against the
  single-channel mix over every alpha and every pair of channel values.
  `lh/core/bit/endian.h` packs and unpacks every word through
  `lh/core/memory/word.h` (`lh_memory_load_u32` and its siblings) and reverses
  it when the CPU's byte order is not the wanted one — the new
  `LH_BIT_BIG_ENDIAN` says which — instead of four byte accesses that the
  compiler merges or does not merge by chance; `lh_bit_unpack_le24` stays
  byte-wise, three bytes have no word type. `lh_draw_target_blend_span` takes
  the row's first pixel once and steps from it instead of asking the target for
  the address of every pixel. Measured: a 472 x 312 translucent fill 645 → 492
  µs, a 110 x 96 one 45.7 → 35.7 µs, the cards scene with translucent shadows
  739–827 → 459 µs.
- **`lh_memory_set_pattern`: a pattern that fits a machine word is stored as a
  repeated word.** A 2-, 4- or 8-byte pattern (the only sizes that divide a
  word) peels to alignment, then stores a pre-repeated word; the repeated word
  is one load of the tile times its repeat, where it used to be a loop of
  modulo steps and a small copy through the copy kernel — about 50 ns a call,
  five times what a 110-pixel row of stores costs, and a fill of pixels pays it
  once per row. Measured through `lh_draw_target_fill_rect`: a full 480 x 320
  frame 245 → 108 µs, a 110 x 96 fill 6.2–7.5 → 1.73 µs.
- **`bench/src/lh/core/math` builds again** — `mat4`, `vec3` and `quat` did not
  compile with `LH_BUILD_BENCH=ON` after the math API moved on; they follow the
  current API now.
- **`lh_array_push_back` compares its room in bytes, not in elements.** The fast
  path asked for the capacity in elements, and the element count is the byte
  size divided by the element size: on a CPU without a 32-bit divider that
  division is a library call. The room is the same in bytes
  (`lh_array_get_size_of_bytes` against `lh_memory_typed_get_size_of_bytes`),
  with no division and no change in what the array stores. Measured on the Mega
  Drive stand (68000, `bench/megadrive/compare.c`): one push 1551 → 1086
  cycles, a frame of 49 commands 275 224 → 252 556 cycles.
- **A 16-bit field of a word-aligned structure is one access.**
  `lh/core/memory/word.h` had the any-address pair and the word-aligned pair;
  the case between them — an address aligned to two bytes, not to a machine
  word — is `lh_memory_word_load_u16` / `lh_memory_word_store_u16` (type
  `lh_memory_word_aligned_u16_t`), with `lh_bit_pack_be16_aligned` /
  `lh_bit_unpack_be16_aligned` in `lh/core/bit/endian.h`. On a
  strict-alignment CPU the any-address form is two byte accesses, and a cell of
  a Mega Drive plane's map (`lh/os/system/megadrive/draw/map.h`) is such a
  field: writing one went from two byte stores to one 16-bit store. Measured on
  the Mega Drive stand (68000): a fill of 8 cells 1397 → 1159 cycles, of 64
  cells 4624 → 3519, the fills' phase of a frame 537 → 467 scanlines. A full
  screen of 1120 cells went the other way, 19 892 → 22 967 cycles: in a wide
  row the compiler stores a word a cell where it used to store a long for two
  cells.

- **`lh/core/csv`: CSV text by RFC 4180** — the pull parser, the records it
  yields and their fields, every one of them a view into the text the caller
  owns. Bricks from the smaller to the larger: `lh_csv_error_t`
  (`lh_csv_error_get_message`), `lh_csv_field_t` (the text as written,
  `is_quoted`, `needs_unescape`, `next_run`, `get_unescaped_size`,
  `try_unescape` / `unescape`, `equals` by value), `lh_csv_reader_t` (a cursor
  over the text, `try_read_plain`, `try_read_quoted`, `try_next_field` /
  `next_field`, CR / LF / CR LF as the end of a record), `lh_csv_record_t`
  (`get_field_count`, `try_get_field` / `get_field`, `try_find_field` /
  `find_field` by the name in the header row) and `lh_csv_parser_t` (`next`).
  A doubled quote inside a quoted field is one quote in the value (`"a""b"`
  reads as `a"b`), text after the closing quote is an error, an empty line is
  not a record, a BOM is not skipped, and a comma at the end of a record still
  owes a field. Nothing is copied and no allocator is involved. Tests in
  `lh_test_csv`.
- **`lh/core/xpt`: a SAS XPORT v5 dataset read out of memory** (`lh_xpt_t`):
  the 80-byte header records, the 140-byte NAMESTR of each variable and the
  fixed-width observations, parsed from an `lh_memory_view_t` the caller owns;
  only the list of variables is allocated, through the allocator named at
  `lh_xpt_try_init`. Reading goes in the steps the format has:
  `try_read_layout`, `try_alloc_variables`, `try_read_variables`, `read_kinds`,
  and `try_init` / `init` as the four in order; then `try_get_variable` /
  `get_variable`, `find_variable`, `try_get_cell` / `get_cell`, `try_get_number`
  / `get_number`, `try_get_text` / `get_text`. A number in a cell is an IBM
  System/360 float: `lh_xpt_ibm_get_value` decodes it, `is_missing` reports the
  `.` of an absent value, and the exponent, the mantissa and the shift stay
  available as integers. The format does not say whether a column is text or a
  number, so `lh_xpt_scan_variable_kind` decides from the data: printable ASCII
  in the first `LH_XPT_KIND_SCAN_COUNT` (50) observations is text, anything else
  is a number. What needs a real type — `lh_xpt_get_number`,
  `lh_xpt_ibm_get_value`, `lh_math_pow2_real` — is `lh_real_t` behind
  `LH_REAL_ENABLED`; the rest of the brick builds without floating point. Tests
  in `lh_test_xpt`.
- **`lh/core/zip`: the ZIP container** — the members of an archive as views
  into its bytes, nothing copied. `lh_zip_init` over a view, then
  `try_open_central` / `open_central` (through the end of central directory
  record), `try_open_local` / `open_local` (local file headers from the start,
  for an archive whose directory is missing or cut off) and `try_open` / `open`
  (the first, then the second); `lh_zip_next` yields `lh_zip_entry_t` — name,
  method, CRC-32, both sizes, the offset of the local header, the bytes,
  `needs_descriptor`. The records are read one at a time:
  `lh_zip_eocd_try_find` / `find`, `lh_zip_local_try_read` / `read`,
  `lh_zip_central_try_read` / `read`, `lh_zip_descriptor_try_read` / `read`. A
  size or an offset a record states as `0xFFFFFFFF` comes from the ZIP64 extra
  field (`lh_zip_extra_try_read` / `read`); a missing or short field is a
  refusal, never a truncated read. `lh/core/zip/inflate.h` unpacks a member
  (`lh_zip_inflate_try_data` / `data`, `try_entry` / `entry` with the CRC and
  size check) and is built with `LH_LIBRARY_OPTION_COMPRESS`, like the deflate
  codec it decodes with; the ZIP64 end of central directory record is still not
  read. Tests in `lh_test_zip`.
- **`lh/core/xlsx`: the XML parts of an Excel workbook** — shared strings, rows
  and cells, read out of a tree `lh/core/web/xml` built. Bricks from the smaller
  to the larger: `lh_xlsx_ref_*` (a cell reference `AB12` to a column index and a
  row number, and back), `lh_xlsx_node_*` (the questions every part reader asks
  of an XML node), `lh_xlsx_item_append_text` (the text of a shared-string item,
  plain or split into rich-text runs), `lh_xlsx_cell_*` (`<c>` and its value, `t`
  to `lh_xlsx_cell_kind_t`, `try_append_value` / `try_append_resolved` against
  the shared strings table), `lh_xlsx_strings_*` (the table, owning copies
  through the caller's allocator), `lh_xlsx_row_*` and `lh_xlsx_sheet_*`
  (walking `<row>` and `<c>`). The container is not this brick's business:
  nothing here opens an `.xlsx` file or inflates anything, and putting a part's
  bytes together with the reader is the caller's composition. Tests in
  `lh_test_xlsx`.
- **`lh/core/draw`: the display list format, recorded and read back**
  (step 3 of `docs/design/drawing.md`). Bricks from the smaller to the
  larger: `lh_draw_scalar_*` (one coordinate, `s16` little-endian, sign
  extension with no implementation-defined conversion), `lh_draw_point_*`,
  `lh_draw_rect_*`; `lh_draw_command_t` with `lh_draw_command_kind_t`
  (`fill_rect`, `translate`, `clip`, `unclip`; pack / `try_unpack`);
  `lh_draw_chunk_header_t` (12 bytes: size, ink, `LH_DRAW_CHUNK_FLAG_*`,
  reserved); `lh_draw_canvas_t` (records into a caller's byte array, measures
  the ink of each chunk itself through the translate and the clips, `try_` and
  checked forms); `lh_draw_reader_t` (walks the chunks and commands, skips a
  chunk without reading it, refuses broken bytes). Integers only, a fixed byte
  order: the same bytes on a PC and on the 68000. Tests in `lh_test_draw`.
- `lh_array_try_insert_of` and `lh_array_try_push_back_of`: insertion that
  reports a refused growth instead of failing. `lh_array_insert_of` is now the
  `try_` call plus the check. Needed by the canvas, whose recording calls are
  fallible.
- `LH_LIBRARY_OPTION_DRAW_CLIP_DEPTH` (CMake, default `16`): how many
  clips one `lh_draw_state_t` keeps open at once (`LH_DRAW_STATE_CLIP_DEPTH`,
  was a fixed `LH_DRAW_CANVAS_CLIP_DEPTH`). It sizes the state (the canvas and
  the machine) only; the stored list does not depend on it. Checked `> 0` in
  `lh/config/check.h`.
- **`lh/core/draw`: the machine that plays a display list, and the backend
  contract** (step 4 of `docs/design/drawing.md`).
  - `lh_draw_state_t`: the translate and the open clips, shared by the canvas
    (which now keeps one instead of its own copy) and the machine; each
    operation as `can_` / `try_` / checked, and `try_apply` for a command.
  - `lh_draw_backend_t`: one slot per primitive, the context passed first —
    `begin` (optional), `fill_rect` (required), `end` (optional);
    `lh_draw_backend_is_complete`.
  - `lh_draw_machine_t`: `try_play` / `play` a list over a damaged region.
    Places every primitive itself (translate, clips, damage) so a backend only
    covers rectangles; skips chunks whose ink misses the damage, and still
    applies the translates and clips of a skipped chunk marked
    `LH_DRAW_CHUNK_FLAG_STATE`. A broken list stops the frame, `end` is still
    called.
  - `LH_DRAW_CHUNK_FLAG_STATE`: the canvas sets it by itself on a chunk that
    records a translate, a clip or an unclip (`lh_draw_canvas_try_write_state`).
    Without it a skipped parent would leave its children in the wrong place.
  - `lh_draw_command_is_state`. The canvas loses `get_origin`, `get_clip*`,
    `get_clip_top` and `try_measure` to `lh_draw_canvas_get_state`.
- **`lh/core/draw`: the reference rasterizer into a memory target** (step 5
  of `docs/design/drawing.md`).
  - `lh_draw_color_*`: channels of `0xRRGGBBAA`, `pack` / `unpack` as the
    bytes R, G, B, A on every CPU, `mix_channel` and `blend_over`
    (source-over, straight alpha, integers rounded by `lh_math_div_round`).
  - `lh_draw_target_t`: a pixel buffer the caller owns (width, height,
    stride). `fill_span` (one `lh_memory_set_pattern` per row), `blend_span`,
    and `fill_rect`: cut to the bounds, opaque writes, transparent skips,
    translucent blends.
  - `lh/core/draw/target/backend.h`: `lh_draw_target_backend_init` fills an
    `lh_draw_backend_t` with the target's `fill_rect`; the machine then plays
    a list into pixels, byte for byte the same on a PC and on the 68000.
- **`lh_http_limit_bucket_*` counts in integers** (breaking). The level is
  an `lh_s64_t` in parts of a token (the new CMake option `LH_LIBRARY_OPTION_HTTP_LIMIT_BUCKET_SCALE`, default
  `1000`, a positive multiple of `1000`); the rate and the burst are whole
  tokens. A refill every millisecond is exact and cannot overflow; new
  `from_tokens`, `get_available`, `get_spent`. It used `lh_real_t`, so lh did
  not build with `LH_LIBRARY_OPTION_REAL=NONE`. Callers keep the level as an
  integer instead of a `double`.
- **`LH_LIBRARY_OPTION_REAL=NONE` builds again**: `lh_str_ptr_format_real_fixed`
  sat after the `LH_REAL_ENABLED` guard in `str/format/real.c`; the guard now
  covers it, as in the header.
- **`CMakePresets.json` and `LH_PLATFORM`**: one preset per platform
  (`host`, `m68k-qemu`, `megadrive`, `cortex-m0`, `cortex-m4`) holds its
  compiler and options, so a platform builds with `cmake --preset <name>`.
  `LH_PLATFORM` (empty or `megadrive`) adds a platform's own sources and
  its `cmake/platform/<name>/` support.
- **`lh/core/draw`: colour converters and pieces** (step 6a of
  `docs/design/drawing.md`). Nothing in it knows a platform: what a device
  takes is filled in by its backend, outside LH.
  - `lh_draw_backend_begin` / `_fill_rect` / `_end`: call a slot of a table
    (an empty optional slot is skipped). The machine uses them.
  - `lh_draw_color_get_distance` (squared RGB distance) and
    `lh_draw_color_is_mostly_opaque` (alpha from `LH_DRAW_COLOR_HALF_OPAQUE`).
  - `lh_draw_palette_t`: a view of the caller's colours, any count;
    `find_nearest` (lowest index wins a tie) and `try_convert`, the palette
    as a converter (a mostly clear colour is not drawn).
  - `lh_draw_converter_t` (`lh_draw_converter_fn`): an optional link between
    the machine and a backend that turns every colour and passes the
    primitive on, or drops it; `lh/core/draw/converter/backend.h` makes it a
    backend. The list stays RGBA; a theme is another palette.
  - `lh_draw_rect_round_out`: grow a rectangle to whole cells of a grid.
  - `lh_draw_pieces_try_play` / `_play`: redraw the damage, grown to a grid
    of cells, one piece at a time, each piece a whole frame of the machine.
    The piece size is a parameter: a line (screen width x one cell), a square
    tile (`64 x 64`, ...) or the whole screen; which is fastest is measured.
    A backend that keeps one piece needs no copy of the screen.
  - The Mega Drive, an experiment (step 6b): `cmake/toolchain/m68k-elf.cmake`
    (m68k-elf GCC with a libgcc for the 68000), `cmake/platform/megadrive/`
    (cartridge startup `crt0.s`, `rom.ld`, `lh_megadrive_add_rom`),
    `src/lh/os/system/megadrive/` (the VDP's ports,
    `lh_os_system_megadrive_vdp_*`) and `bench/megadrive/` (a DMA probe:
    7168 bytes of DMA fit in one vertical blank).
  - Removed before release: `lh_draw_tiles_*` and `lh/core/draw/tiles/*`
    (4-bit tiles in the Mega Drive's layout) — a platform's format belongs to
    its backend, not to LH.
  - The Mega Drive's drawing backend (step 6b.2), in
    `src/lh/os/system/megadrive/`: `lh_os_system_megadrive_tiles_*` (4-bit
    tiles in the VDP's layout, in an order, `tiles/order.h`: by columns or by
    rows; a rectangle fills, in each column of tiles, the rows that follow
    each other in memory as long writes, masked only at its left and right
    edge), `_screen_*` (every screen cell its own tile, numbered in the same
    order; a plane filled with one tile), `_color_to_cram`,
    `_cram_write_colors`, `_frame_*` (frames counted by the vertical blank
    interrupt, routed by `crt0.s`), `_vdp_get_vsram_write_command`,
    `_vdp_get_vram_read_command` / `_vdp_read_data`, and `_draw_*`, the
    backend: pieces drawn into tiles in RAM and queued; `flush` sends the
    queue to VRAM by DMA in vertical blank within a budget per blank, lines
    of tiles that follow each other in RAM and in VRAM as one DMA. Clearing a
    piece is a flag (`set_clears`), off for a list that paints its own
    background. The parts without hardware are tested on any machine
    (`lh_test_megadrive`).
  - `lh_draw_converter_backend_begin`: a backend behind a converter without
    `fill_rect` is a checked failure, as the machine checks its own backend
    (it used to call a null pointer).
  - `lh_draw_color_is_same_rgb` and `lh_draw_palette_try_find`: a colour the
    palette holds is found by plain comparisons; `find_nearest` tries it
    first and measures distances only for a colour the palette does not hold
    (the same result). The cards scene's machine and converter: 24 -> 14
    frames a play at 320 x 8.
  - `lh_numeric_mul_u16_full` / `lh_numeric_mul_s16_full`: the full 32-bit
    product of two 16-bit numbers, one `mulu.w` / `muls.w` on the 68000 where
    a 32-bit `a * b` is a call to `__mulsi3`. Used by
    `lh_draw_color_get_distance` and the Mega Drive's tiles and screen.
  - `LH_MEGADRIVE_PIECE_WIDTH` / `_HEIGHT` (CMake, `cmake/platform/megadrive/`,
    default `320 x 8`): the piece a cartridge draws at a time, in pixels,
    multiples of 8; every cartridge gets them as definitions. A cartridge is
    built with link-time optimization when the compiler supports it (the
    `megadrive` preset is `Release`): LH's one-line getters inline, which
    halved the cards scene. `-nostdlib` moved into the toolchain file, so
    CMake's own test links pass.
  - `bench/megadrive/cards.c` (+ `cards.gdb`): the first bench scene, 12 cards
    drawn by the machine through the palette converter into the backend, then
    one changed label, and where the time goes; the tile order follows the
    piece's shape. The screen's tiles are read back from VRAM for a debugger
    to check the picture. The results are `volatile`, so link-time
    optimization keeps them (in `dma.c` too). It draws through ready fills
    (below) and also measures the old path (`frames_full_list`) and how many
    fills a frame makes (`fill_count`).
  - `lh_draw_fill_t` (`lh/core/draw/fill.h`, `fill/fields.h`): a rectangle
    and a colour, already placed, cut and converted: what a backend's
    `fill_rect` receives, kept as data. `get_rect` / `get_rect_mut`,
    `get_color` / `set_color`, `init`.
  - `lh_draw_fill_backend_init` (`lh/core/draw/fill/backend.h`): a backend
    whose context is an `lh_array_t` of `lh_draw_fill_t`; `begin` empties it,
    `fill_rect` appends. The machine plays the list once into it.
  - `lh_draw_pieces_try_play_fills` / `_play_fills`: draw the fills one piece
    at a time; for each row of pieces the fills that meet it are gathered
    once (into the caller's `band` array of indices), and each piece gets
    only those, cut to it, in the order of the frame. The list is read and
    converted once per frame instead of once per piece: the cards scene at
    32 x 32 went from 68 to 51 frames, at 8 x 224 from 41 to 28; at the
    whole screen both ways are equal.
  - `lh_draw_pieces_try_get_region`, `_get_first`, `_try_get_next`: the walk
    over the pieces, shared by both ways; the next piece is found by
    additions only.
  - `lh_draw_rect_round_out_s32`, and `lh_draw_rect_round_out` takes it when
    the rectangle and the cell fit the format's 16 bits: the 64-bit division
    cost about 80 000 cycles a call on the 68000 (a libgcc call), paid once
    per row of pieces.
  - `lh_math_floor_div_s32`: the 32-bit floor division beside the 64-bit one.

- **Float math is always in the library** (breaking; owner, 2026-12-03).
  The options `LH_LIBRARY_OPTION_MATH_FLOAT` and `LH_LIBRARY_OPTION_MATH_FPU`
  are removed, with their `config.h` macros and the fallback. Math is the
  core, the same on every platform, like `float` in the C standard library:
  the scalar functions (`lh/core/math/float`), the fractional 2D geometry
  (`fpoint` / `fsize` / `frect`), `slice` / `view` and the 3D vectors
  (`vec2` / `vec3` / `vec4`, `quat`, `mat4`) are always compiled, and
  `lh/core/math.h` always includes them. A host that never calls them pays
  nothing (the linker drops what is not called); a host without an FPU that
  does gets the compiler's software float. The options came from the deleted
  UI (they first switched `lh_math_scalar_t` between `int` and `float`).
  Their tests, and `lh/core/str/format/float`'s, always run.

- **Geometry is two lines of one chain** (breaking; owner, 2026-12-03). Math
  keeps an integer line and a fractional line, each built the same way:
  scalar → point → size (the point type) → rect (origin + size).
  - `lh_math_size_t` is `struct lh_math_point` and `lh_math_fsize_t` is
    `struct lh_math_fpoint`: no struct of their own, `width` is `x`,
    `height` is `y`. The size functions call the point's; the size adds only
    `from_extent`, `is_empty`, `min_side` and `inset`. Removed
    `lh/core/math/size/fields.h` (`lh_math_size_fields`) and
    `lh/core/math/size/ops.h` (`lh_math_size_pairwise`,
    `lh_math_size_min_side_of`). `lh_math_point_offset_size` and
    `lh_math_fpoint_offset_size` take the size as the point type.
  - `lh_math_vec2_t` is `struct lh_math_fpoint` as well: the vector
    operations stay, init and the accessors are the point's. Removed
    `lh/core/math/vec2/fields.h` (`lh_math_vec2_fields`), and
    `lh_math_point_to_vec2` / `lh_math_vec2_to_point` with point.h's
    `#if LH_LIBRARY_OPTION_MATH_FPU` include of vec2: the integer point no
    longer knows the fractional line. Widening is `lh_math_point_to_fpoint`,
    truncating `lh_math_fpoint_to_point`, and the round-to-nearest narrow
    (`ceil(v - 0.5)`) is the new `lh_math_fpoint_round_to_point`.
  - The integer and fractional lines keep separate C sources (`point.c` /
    `fpoint.c`, `size.c` / `fsize.c` and `rect.c` / `frect.c`), with the
    conversions between the lines in `f*.c`. The fractional rectangle gains
    what only the integer one had: `lh_math_frect_get_x` / `_get_y` /
    `_get_width` / `_get_height`, their setters, `lh_math_frect_from_min_max`
    and `lh_math_frect_try_get_intersection`.

- **Drawing is removed** (breaking; owner, 2026-12-03). lh draws nothing and
  ships no painter, pixels or fonts; what a window shows will come from a
  device's own output contract, designed apart. Removed:
  - `lh/ui` whole (`lh_ui_*`: objects, scene, layout, styles, widgets, the
    painter contract and the software painter), its tests (`lh_test_ui`), the
    painter bench and `example/ui_window.c`, with the option
    `LH_LIBRARY_OPTION_UI` and `LH_BUILD_EXAMPLES`;
  - `lh/core/pixel` (`lh_pixel_*`: buffer, mask, span, round box, shadow,
    gradient) and the option `LH_LIBRARY_OPTION_PIXEL_GRADIENT_MAX_STOPS`;
  - `lh/core/font` (`lh_font_t`, `lh_font_range_t`, the baked
    `lh_font_roboto`), `fonts/Roboto-Regular.ttf`, `scripts/font.py`,
    `scripts/font-selftest.py` and the option `LH_LIBRARY_OPTION_FONT_ROBOTO`;
  - the window's paint: `lh_os_window_set_on_paint` and its `on_paint` slot,
    `lh_os_window_get_paint_target` / `_get_paint_rect` / `_get_paint_pixels` /
    `_get_paint_state` and their setters, `lh_os_window_on_native_paint`,
    `lh_os_window_invalidate` and `_invalidate_rect`;
  - the backend slots `invalidate`, `invalidate_rect`, `get_paint_region`,
    `begin_paint`, `end_paint` and `release_paint` of
    `lh_os_window_backend_t` (required now: `open`, `close`, `now`), and the
    system backend's fillers of them;
  - `lh_os_system_window_invalidate` / `_invalidate_rect` /
    `_get_paint_region` and the system surfaces (`lh/os/system/surface.h`: the
    Win32 DIB, the X11 image with MIT-SHM, the AppKit image). The Win32 window
    no longer handles `WM_PAINT`; the X11 window is made on the screen's own
    visual, without the 32-bit RENDER path and its backing pixmap, and no
    longer selects `Expose`; libXrender is no longer opened. The X11 round
    corners stay, cut by SHAPE.

  The unreleased `lh/ui`, painter, pixel and Roboto entries that stood here are
  gone with what they described.

- `lh/core/str/utf8.h` reads strictly and by length as well. New bricks:
  `lh_str_utf8_get_lead_size_v` (`0` for a byte no character starts with:
  continuations, `0xC0`, `0xC1`, `0xF5..0xFF`), `lh_str_utf8_try_decode` (one
  character inside a length; refuses overlong forms, surrogate halves, code points
  past `0x10FFFF`, cut and broken sequences), `lh_str_utf8_is_valid`,
  `lh_str_utf8_is_boundary`, `lh_str_utf8_get_prev_boundary` and
  `lh_str_utf8_get_next_boundary`. They are composed of the bricks that were
  there: the strict size is `lh_str_utf8_get_lead_size` behind a range test, an
  overlong or forbidden code point is one whose `lh_str_utf8_get_encoded_size`
  differs, and both boundaries walk back with `lh_str_utf8_get_prev_size`. They
  come from nesgfx's text field, which now uses them; tested in `lh_test_str`.
- `LH_LIBRARY_OPTION_COMPRESS` (default `ON`) builds the deflate / gzip codec of
  `lh/core/compress`; `OFF` leaves it, its tests and its bench out. A 16-bit
  target needs it off: the codec's 32 KB window does not fit a 16-bit address
  space in one object. `LH_LIBRARY_OPTION_WEB` requires it (the web host serves
  gzip), and the configure step says so. With it off and
  `LH_LIBRARY_OPTION_ATOMIC=CRITICAL`, the whole lh archive builds for the 6502.
- `LH_LIBRARY_OPTION_MEMORY_STD_BACKEND=AUTO` picks `LIBC` on the 6502
  (llvm-mos, told by the compiler's `__mos__`) and `OWN` everywhere else, as
  before. Without SIMD the own tiers fall back to the word kernel, which buys
  nothing on 8-bit registers and costs code: `lh_memory_std_set` is 124 bytes
  there against llvm-mos's 34-byte `memset`. Measured through nesgfx's 11 NROM
  images: `OWN` added 77–273 bytes each and overflowed one cartridge, `LIBC`
  left every image the size it had on nesgfx's own `memcpy` / `memset`. The
  contract of `lh_memory_std_*` (checks, `dst + n` result) is the same either
  way.
- `lh_usize_t` / `lh_ssize_t` on a 16-bit target (`LH_COMPILER_ARCH_16`) are
  `unsigned int` / `int`, as wide as a pointer; the `LH_USIZE_T_*` /
  `LH_SSIZE_T_*` limits follow. Outside Windows they were `unsigned long` /
  `long` everywhere, which is the pointer's width on LP64 and ILP32 but twice it
  on the 6502: every size there was carried in four bytes instead of two. Found
  by moving nesgfx onto lh's types: `ng_ppu_palette_init` passing the size 32
  grew from 11 to 15 bytes, and a UI scene's paint from 3241 to 3613, enough to
  overflow an NROM cartridge. With the fix the 21 nesgfx ROMs are the same to
  the byte as on nesgfx's own types.
- lh builds for targets whose `int` has 16 bits — the 6502 of llvm-mos (the
  NES), AVR, MSP430. Two things stood in the way, both in the base:
  - `LH_COMPILER_ARCH` knew only the named 64- and 32-bit targets and stopped
    the build on any other. It now reads any other target's pointer width from
    `__SIZEOF_POINTER__`, which GCC and Clang state for every target (`2` gives
    `LH_COMPILER_ARCH_16`). Defining `LH_COMPILER_ARCH` by hand still wins.
  - `lh_u32_t` / `lh_s32_t` were `unsigned int` / `int` whatever their width,
    so on a 16-bit `int` they had 16 bits. The new `LH_INT_BITS` (`lh/config.h`,
    from `UINT_MAX`; `16` or `32`, predefinable) picks `unsigned long` / `long`
    there, and the `LH_U32_T_*` / `LH_S32_T_*` limits follow. Nothing changes
    where `int` has 32 bits. The width checks in
    `src/lh/core/numeric/fixed/limits.c` now hold the fixed family itself —
    `lh_u8_t` … `lh_u64_t`, `lh_s8_t` … `lh_s64_t` — to its exact widths. They
    checked the base C types (`lh_byte_t`, `lh_ushort_t`, `lh_uint_t`,
    `lh_ullong_t`, `lh_schar_t`, `lh_sshort_t`, `lh_sint_t`, `lh_sllong_t`)
    instead, which are not that file's entities and whose exact width C does
    not promise: `lh_uint_t` has 16 bits on the 6502.

  Configured with the llvm-mos NES toolchain and no hints, the whole library
  builds except the deflate / gzip codec (its 32 KB window is larger than a
  16-bit target addresses in one object) and the atomics (the 6502 has no
  lock-free atomic operations).
- The scalar float math is its own option: `LH_LIBRARY_OPTION_MATH_FLOAT` builds
  `lh/core/math/float` (the square root, the trigonometry, the transcendentals,
  the rounding, the finiteness test) without the vector geometry the FPU option
  carries. `LH_LIBRARY_OPTION_MATH_FPU` implies it: `vec*` and `quat` call
  `lh_math_float_sqrt`. A host that computes in floating point but draws no
  geometry no longer pulls in `fpoint` / `fsize` / `frect`, `vec2` / `vec3` /
  `vec4`, `quat`, `mat4` and the software 3D renderer.
- New bricks of the float math, none of them calling libm:
  `lh_math_float_exp` (`lh/core/math/float/exp.h`), `lh_math_float_expm1`
  (`expm1.h`), `lh_math_float_log` (`log.h`), `lh_math_float_tanh` (`tanh.h`)
  and `lh_math_float_pow` (`pow.h`), with the constants of ln(2) in
  `lh/core/math/float/ln2.h` and the IEEE 754 bits of a float in
  `lh/core/math/float/bits.h` (`lh_math_float_to_bits` / `_from_bits`). The
  exponent cuts its argument into whole turns of ln(2) and a remainder, the
  logarithm takes the number apart into its exponent and its mantissa, and the
  tangent keeps the digits of a small argument by taking the difference of the
  exponential before the sum. Measured against libm on `[-20, 20]`: the worst
  relative error is 9.1e-8 for `exp`, 1.2e-7 for `expm1`, 2.2e-7 for `log`,
  1.6e-7 for `tanh` and 7.0e-7 for `pow` -- the float epsilon is 1.2e-7.
  Tested in `lh_test_math`.
- `lh_random_t` (`lh/core/random.h`): a deterministic pseudo-random generator, xorshift32 on one 32-bit state, seeded explicitly by the caller (`lh_random_init`; the seed 0 becomes `LH_RANDOM_ZERO_SEED_STATE`), with `lh_random_get_state` / `_set_state`, `lh_random_next` and the percent chance `lh_random_is_hit` (always one step). No heap, no clock, no global state; not for cryptography. Tested in `lh_test_random`.

- The scene that stood beside the UI model is removed. That model is `lh/gl` now: `lh_ui_*` is `lh_gl_*`, and `LH_LIBRARY_OPTION_UI` is `LH_LIBRARY_OPTION_GL`.

- A native window on macOS is AppKit (`NSWindow`), beside Win32 and X11. This machine does not build the AppKit backend.

- `lh_input_keys_report` emits a key down or key up only when that portable key changed. Shift, Control and Alt on the held mask are the event's modifiers. `lh_key_other` is not a key of that report.

- `lh_input_sample_t` is one contact a driver read: its own id and a position. `lh_input_touch_report` compares that list with the previous frame and emits pointer down, move and up. Fingers are pointer ids from 1; the mouse stays 0. A contact past the four remembered slots is skipped until one goes up. `lh_input_pad_report_axis` and `lh_input_pad_report_button` emit a controller event only when the value changed.

- The core has the arithmetic of a flow (`lh/core/flow.h`): `lh_flow_get_share`
  (a growing child's part of the room left), `lh_flow_get_lead` and
  `lh_flow_get_spread` (where the room left goes, by `lh_flow_justify_t`,
  `flow/justify.h`), `lh_flow_get_cross_depth` and `lh_flow_get_cross_start`
  (where a child sits across, by `lh_flow_align_t`, `flow/align.h`), all in whole
  pixels. Beside it the axis, `lh_axis_t` with `lh_axis_get_cross`
  (`lh/core/axis.h`), and the geometry along it, `lh_math_point_get_along`,
  `lh_math_size_get_along` and `lh_math_rect_init_along` (`lh/core/math/axis.h`).
  Tested in `lh_test_math`. gl's layout keeps its own sums for now
  (`docs/cleanup.md`).
- The core breaks a text into lines: `lh_str_wrap_t` (`lh/core/str/wrap.h`,
  `wrap/fields.h`; begin, end, next and the width of a line) and
  `lh_str_wrap_measure`, which asks the width of each code through
  `lh_str_wrap_advance_fn` (`wrap/advance/fn.h`) -- the core knows no font. It
  breaks at the last space before the edge, at every line feed, cuts a word wider
  than the width, and a first letter wider than the width still takes its line;
  a width of 0 or less breaks only at line feeds. With it `lh_str_wrap_is_line_end`
  and `lh_str_wrap_get_next_of`. Tested in `lh_test_str`.

### Changed

- Input is one chain of sinks, and the controller is gone from it. A window
  holds its sink (`lh_os_window_set_on_input`) and, if given one, a recognizer
  in front of it: `lh_os_window_set_recognizer` / `_get_recognizer` replace
  `lh_os_window_set_controller` / `_get_controller`. Every event goes through
  `lh_input_recognizer_feed` to the sink, the event and then the gestures it
  completed; a `focus_out` reaches the recognizer as one more event and
  cancels its pointers, so nothing else is called on a focus loss; every tick
  calls `lh_input_recognizer_update` before `on_tick`, and with no period the
  window arms its timer for the recognizer's next deadline, as it did for the
  controller. Without a sink the recognizer is neither fed nor updated. The
  sink no longer sees the raw event before a second consumer: it is the one
  consumer, and a sink that also wants to pass the event on calls the next
  one itself. The window's internals follow: `lh_os_window_fields` takes the
  recognizer type, `_is_recognizer_armed` / `_set_recognizer_armed`,
  `_get_recognizer_deadline`, `_arm_recognizer`, `_update_recognizer` and
  `lh_os_window_send_input` (the event down the chain) replace their
  controller names. The view at the end of the chain is `lh_gl_view_sink`
  (`lh/gl/view/sink.h`, an `lh_input_sink_fn` over `lh_gl_view_input`), in
  place of `lh/gl/view/controller.h`. `lh_gl_window_t` owns an
  `lh_input_recognizer_t` (`lh_gl_window_get_recognizer` / `_mut`) and wires
  the view's sink; `lh_gl_window_cancel_input` drops what is in progress on a
  resize and on deinitialization. The web host's hooks carry `recognizer`
  (`lh_os_web_host_hooks_get_recognizer` / `_set_recognizer`) in front of
  `input` in place of `controller`; without `input` the gl player sends to
  its view, and with neither it puts its own recognizer
  (`lh_gl_web_player_get_recognizer` / `_mut`) in front, as it did its own
  controller. `lh_gl_web_player_get_routed_recognizer`,
  `lh_gl_web_player_get_sink` and `_get_sink_context` say where an event
  goes; `lh_gl_web_player_input` answers from the view's damage
  (`lh_gl_view_has_damage`) instead of the controller's "handled". What the
  controller muted (`lh_controller_set_enabled`) is not kept: a host that
  wants a screen deaf clears the window's sink.
- `lh_input_recognizer_init` is the config and `lh_input_recognizer_forget`:
  the new brick drops every gesture without sending anything and keeps the
  config, what the controller's cancel did by reinitializing it.
- Input is data, so it moved to the core: `lh/os/input/` is `lh/core/input/` and
  `lh/os/key.h` is `lh/core/key.h`. Every name follows its new path:
  `lh_os_input_*` is `lh_input_*` (`lh_input_event_t`, `lh_input_queue_t`,
  `lh_input_recognizer_t`, `lh_input_sink_cb`, ...), `LH_OS_INPUT_*` is
  `LH_INPUT_*`, `lh_os_key_*` is `lh_key_*` and `LH_OS_KEY_*` is `LH_KEY_*`. The
  event, the queue, the recognizer, the key reports and the wheel arithmetic
  never needed an operating system; now no header of theirs includes anything
  outside `lh/core/`. What asks the system stays in the OS part:
  `lh_os_input_get_wheel_step` (`lh/os/input.h`) keeps its name, and the
  backends' key translation stays in `src/lh/os/system/<backend>/`. A caller
  renames its includes and identifiers; nothing else changes.
- How far a wheel notch scrolls is a contract now, not an `#if`. The core
  states it: `lh_input_wheel_lines_fn` (`lh/core/input/wheel/lines/fn.h`),
  the lines one notch scrolls, asked with the backend's context. A view holds
  one (`lh_gl_view_install_wheel_lines`, level 1
  `lh_gl_view_get_wheel_lines` / `_set_wheel_lines` /
  `_get_wheel_lines_context` / `_set_wheel_lines_context`) and asks it on
  each wheel event, `lh_gl_view_get_wheel_step(view)` (was
  `lh_gl_view_wheel_step(void)`); with nothing installed it scrolls
  `LH_GL_VIEW_WHEEL_STEP` (40). The OS fills the contract with
  `lh_os_input_get_wheel_lines` (`lh/os/input.h`; was
  `lh_os_input_get_wheel_step`), over one native kernel
  `lh_os_system_input_get_wheel_lines` (`lh/os/system/input.h`) that the link
  picks: Windows' with the window backend, the Unix one on Linux and macOS.
  `lh/gl/view.c` no longer includes the OS under `#if LH_LIBRARY_OPTION_OS`,
  and `lh/os/input.c` no longer picks its kernel by `#if`: it is built where a
  kernel is. Nothing is installed by default, so a desktop host that wants the
  system's setting installs it:
  `lh_gl_view_install_wheel_lines(view, lh_os_input_get_wheel_lines, lh_null)`.
  The web player installs nothing (the host machine's setting was never the
  browser's), and scrolls 40 a notch.
- `src/lh/gl/view.c` is split by subject into `src/lh/gl/view/`: `damage.c`,
  `draw.c`, `hit.c`, `scroll.c`, `throw.c`, `wheel.c`, `press.c`, `hover.c`,
  `focus.c`, `input.c` and `transition.c`; `view.c` keeps the fields (level 1),
  init, deinit and the root. Each file is ordered by level on its own. Nothing
  public changes: every function keeps its name and its declaration in
  `lh/gl/view.h`. With LTO the parts inline across files as they did inside one:
  `BM_ui_view_*` and `BM_ui_layout_apply_flex` stay within +-3% of the single
  file, in both directions, on alternating runs.
- `src/lh/gl/entity.c` is split the same way into `src/lh/gl/entity/`:
  `tree.c` (parent, children, the walks), `look.c` (the style in effect, its
  fill, radii and padding), `geometry.c` (bounds, the children's space,
  moving), `damage.c`, `hit.c`, `shown.c`, `send.c` (entity events and the
  click), `focus.c` and `draw.c`; `entity.c` keeps the fields, init and the
  class. Nothing public changes. The places where a higher level came before a
  lower one go from 26 to 8, all of them the recursions of the walk, the hit
  test and the draw.
- `lh_gl_decl_build` (116 lines to 23) is its phases, each a brick of its own
  with its tests: `lh_gl_decl_try_measure` (every row checked, one root, the
  bytes the widgets take; nothing placed), `lh_gl_decl_try_place` (every row
  into the pool, a scrollbar's container asked first; nothing wired),
  `lh_gl_decl_apply_row` (the style, the place, a container's flow and hidden,
  which every kind says the same way) and `lh_gl_decl_link` (parent to child,
  the root given back). A build refuses and fills the fault exactly as before.
- `lh_gl_decl_t` has its level-1 accessors, and nothing outside them names a
  field: `lh_gl_decl_get_kind` / `_set_kind`, `_x`, `_y`, `_w`, `_h`,
  `_parent`, `_style`, `_place`, `_layout`, `lh_gl_decl_is_hidden`, and one
  pair for each field of a kind's block, named after the kind
  (`lh_gl_decl_get_label_text`, `_get_button_on_click`,
  `lh_gl_decl_is_toggle_checked`, `_get_scrollbar_box`, `_get_input_capacity`,
  ...). Its members move to `lh_gl_decl_fields` (`lh/gl/decl/fields.h`) in the
  same order, so a table written field after field -- every one
  `scripts/css2decl.py` generates -- still compiles unchanged.
  `lh_gl_decl_fault_t` moves to its own `lh/gl/decl/fault.h` (members in
  `lh_gl_decl_fault_fields`, accessors in `decl/fault.c`); `lh/gl/decl.h` still
  brings it in.
- `lh_gl_decl_place_row` (90 lines to 24) is a switch over one brick per kind:
  `lh_gl_decl_place_entity`, `_container`, `_label`, `_button`, `_toggle`,
  `_image`, `_scrollbar` (which reads the container it scrolls from `nodes`)
  and `_input`, each over the new `lh_gl_decl_get_rect` (the row's `x`, `y`,
  `w`, `h` as a rect).
- `lh_gl_text_align_get_origin` (65 lines to 34) is the padded box and one
  offset per axis: the room is `lh_gl_insets_shrink` (it was the same
  subtraction written out again), and the new `lh_gl_text_align_get_dx` /
  `lh_gl_text_align_get_dy` turn an alignment, the room and the text's size
  into the offset from the padded corner (left / top 0, centre half up, right /
  bottom the slack, none below 0). The points are the same for every alignment.
- `lh_gl_radii_clamp` (73 lines to 17) is composed of bricks:
  `lh_gl_radii_inset` by 0 (none below 0), the new `lh_gl_radii_get_fit` (the
  one CSS factor of the most over-full side, over the new scalar brick
  `lh_gl_radii_tighten`), the new `lh_gl_radii_scale_all` (every corner by
  `lh_gl_radii_scale`) and the new `lh_gl_radii_limit` (none past a maximum).
  The result is the same to the bit; the round-rect and box benches are the
  same or faster (`fill_round_rect/0/0` 690 to 597 ns).
- `lh_gl_canvas_stroke_box` (110 lines to 73) is built from new bricks:
  `lh_gl_radii_get_max` (beside `_get_min`), `lh_gl_radii_inset` (every
  corner less a width, none below 0: the radii inside a border),
  `lh_gl_canvas_round_is_whole` and `lh_gl_canvas_round_is_exact` (a value, a
  rect on whole pixels) and `lh_gl_canvas_stroke_hole_span` (the part of a row
  a border leaves to its hole). The largest corner was worked out twice by
  hand, and the whole-pixel test was five comparisons in a row; each brick has
  its tests, and the border tests draw the same pixels.
- `lh_gl_style_init_blend` (71 lines to 21) is built from three new bricks
  beside `lh_gl_style_mix_paint`: `lh_gl_style_mix_radii` (every corner on its
  own), `lh_gl_style_mix_shadow` (a shadow at one end only fades from or into
  nothing, two shadows mix their colour, spread and offset) and
  `lh_gl_style_get_shadow_fade_color` (an end's own colour, or the other end's
  with no alpha). Each has its tests; the blend gives the same styles as before.
- `lh_gl_canvas_sw_shadow` (73 lines to 32) is built from
  `lh_gl_canvas_sw_shadow_make_key` (the mask's key from a pass),
  `lh_gl_canvas_sw_shadow_prepare` (the shape and the ramp, which both paths
  used to make each on its own) and `lh_gl_canvas_sw_shadow_rows` (the shadow
  row by row), over three new bricks of the pass:
  `lh_gl_canvas_sw_shadow_pass_get_width` / `_get_height` (level 2, from its
  edges) and `lh_gl_canvas_sw_shadow_pass_fits_mask`. `lh/gl/canvas/sw.h`
  includes `lh/gl/canvas/sw/shadow/key.h` for the key it now names.
  `BM_ui_canvas_shadow` stays within its noise.
- The three largest script parts of the player page are built from pieces of
  their own, each a public function with its declaration in
  `lh/gl/web/player/page.h`: `lh_gl_web_player_page_create_play` (448 lines to
  99) from one function per case of its switch over the frame's ops
  (`_create_play_fill_mask`, `_fill_rect`, `_fill_round_rect`, `_clear`,
  `_shadow`); `lh_gl_web_player_page_create_emit` (312 to 21) from one per line
  it falls back to HTTP for (`_create_emit_press`, `_release`, `_wheel`,
  `_move`, `_key`, `_text`, `_size`) and the WebSocket send
  (`_create_emit_socket`); `lh_gl_web_player_page_create_fit` (352 to 212) with
  its layout-mode branch in `_create_fit_layout`. The page they write is the
  same byte for byte (9410 bytes, compared before and after); a test checks
  that every piece writes its statement and that the statement is its part's
  own text.
- `src/lh/gl/web/player/page.c` (3430 lines, the player's page built as a
  script tree) is split into `src/lh/gl/web/player/page/`: `keys.c` (the
  browser's key names with their table and its static check, the modifiers,
  the key tables the script reads), `paint.c` (the script's colours, glyphs,
  covers, rounded boxes, 3D pane and canvas), `frame.c` (its state, the scale,
  fitting and playing a frame, the size), `net.c` (fetching, polling, the
  socket, sending, starting) and `input.c` (the pointer, the mouse, the wheel,
  the keys, the focus); `page.c` keeps the document and the script assembled
  from them and writing them. Every split of gl in this release is checked by
  its tokens: the parts together hold exactly the tokens of the file they came
  from, includes and comments aside (`pixmap.c` differs by the rewritten
  `store_box` alone).
- `src/lh/gl/canvas/web.c` is split into `src/lh/gl/canvas/web/`: `put.c`
  (writing a frame's JSON: numbers, hex, an op, a colour, a rect, the head, a
  cover), `intern.c` (the process-wide cover atlas, which only `intern` reads,
  and `intern`) and `draw.c` (the slots the backend table points at); the
  canvas keeps its fields, opening and closing a frame, its length, the glyph
  set and the backend table. `lh_gl_canvas_web_put_lit` reaches the buffer
  through `lh_gl_canvas_web_get_buf_mut` instead of naming the field.
  `text.c`, `toggle.c`, `display.c`, `canvas/box.c` and `color.c` are ordered
  by level in place (7, 6, 4, 4 and 9 places to 0; `color.c` by a stable sort
  that keeps its `#if LH_GL_COLOR_HAVE_SMLAD` blocks inside their functions),
  and so is `pixmap/span.c` with its SSE2 kernel (2 to 0).
- `lh_gl_pixmap_store_box` works out the first row's address, the format and
  the length once and steps one stride a row, storing each row with
  `lh_memory_set_u16` / `_u32`, instead of a `lh_gl_pixmap_store_span` per row
  that found the address and the format again. The split of `pixmap.c` had
  shown how much that cost: link-time optimisation had been hiding it in a
  specialised clone of `store_span`, which the new layout of the files no
  longer got. On the desktop (alternating runs, median of five medians):
  `BM_ui_canvas_fill_rect` 16 px 99 -> 81 ns (32 bpp) and 98 -> 77 ns
  (RGB565), 72 px 688 -> 600 ns and 675 -> 564 ns, 320 px RGB565 10.0 ->
  8.1 us; `BM_ui_canvas_fill_round_rect/0/0` 630 -> 575 ns. Tests store a box
  in both formats over a stride longer than the row and an empty box.
- More of gl is split by subject, nothing public changing:
  `src/lh/gl/web/player.c` into `src/lh/gl/web/player/` (`input.c`: the chain
  and the event lines; `serve.c`: the page, its revision and a frame over
  HTTP; `frame.c`: resize, draw, frame, tick), the player keeping its fields,
  its route tables and init; `src/lh/gl/pixmap.c` into `src/lh/gl/pixmap/`
  (`pixel.c`: packing, reading and writing one pixel; `mix.c`: a word over a
  word in every format; `span.c`: runs and boxes and their kernels), the
  pixmap keeping its fields, init, the format and the geometry; and
  `src/lh/gl/scrollbar.c` into `src/lh/gl/scrollbar/` (`axis.c`, `thumb.c`,
  `page.c`, `damage.c`, `event.c`), the bar keeping its fields, init and its
  class. `container.c` and `layout.c` are ordered by level in place. The
  places where a higher level came before a lower one: player 1 to 0, pixmap
  11 to 2 (the two left are around the SSE2 kernel, which the sorter leaves
  inside its `#if`), scrollbar 8 to 0, container 7 to 0, layout 4 to 0.
  `player/input.c` and `player/serve.c` include the text parse and format
  headers they use, which `player.c` had only through another include.
- `src/lh/gl/canvas/sw.c` is split by subject into `src/lh/gl/canvas/sw/`:
  `row.c` (cutting to the limit, blending, covering and masking a run),
  `fill.c` (clear, rect, rounded rect, mask, a run of colours), `shadow.c`
  (the shadow row by row or by its cached mask, with the mask and its key,
  which only the shadow reads) and `effect.c` (soften, blur, glass); `sw.c`
  keeps the fields, init, the pixmap, the limit, the clip and the backend
  table. Nothing public changes; the places where a higher level came before a
  lower one go from 11 to 0.
- The software canvas's shadow cache keys its mask by one
  `lh_gl_canvas_sw_shadow_key_t` (`lh/gl/canvas/sw/shadow/key.h`: the mask's
  size, the corner, the box that casts it, the spread, the offset and the
  peak alpha, with level-1 accessors, `init` and `is_equal`) instead of nine
  file-local integers: "the same mask as last time" is one
  `lh_gl_canvas_sw_shadow_key_is_equal` and keeping it one assignment.
  `BM_ui_canvas_shadow` is unchanged or faster.
- `lh_gl_label_t` keeps what it measured in `lh_gl_label_metrics_t`
  (`lh/gl/label/metrics.h`: the rect, the ink, the padding, the origin, the
  size, the font, the ink top, the wrap and the alignment it measured with)
  and what it last saw of its text in `lh_gl_label_seen_t`
  (`lh/gl/label/seen.h`: the hash, the length, whether they are set, and
  where the ink was noted), each with its fields macro, level-1 accessors and
  tests, reached through `lh_gl_label_get_metrics` / `_mut` and
  `lh_gl_label_get_seen` / `_mut`. Every `lh_gl_label_*_metrics_*` and
  `*_text_hash*` / `_length` / `_noted` accessor keeps its name and goes
  through its part; `metrics_ready` stays the label's own, so the label is
  still 288 bytes on x86-64. Three reads in the label that took a field
  straight from the struct (`metrics_ink_top`, `metrics_origin`,
  `metrics_ink`) go through their getters. `src/lh/gl/label.c` is split into
  `src/lh/gl/label/`: `text.c`, `measure.c`, `draw.c` and `event.c`; and
  `src/lh/gl/input.c` into `src/lh/gl/input/`: `edit.c`, `caret.c` and
  `event.c`. Nothing public changes.
- `src/lh/gl/canvas.c` is split by subject into `src/lh/gl/canvas/`:
  `damage.c`, `stack.c` (save, push, pop, the clip and its rounded corners),
  `frame.c` (begin, a frame of one area, end, clear), `send.c` (what reaches
  the backend, whole or cut to the clip), `fill.c` (rects and rounded rects)
  and `effect.c` (shadow, blur, glass); `canvas.c` keeps the fields, init,
  deinit, the backend, the size, the scratch and the null backend. Nothing
  public changes; the places where a higher level came before a lower one go
  from 13 to 0.
- `lh_gl_style_t` holds its fields in four parts, each a struct of its own with
  its fields macro, level-1 accessors, `init` and tests: the box
  (`lh_gl_style_box_t`, `lh/gl/style/box.h`: fill, radii, padding, shadow,
  border and its paint), the typography (`lh_gl_style_typography_t`: font,
  text paint, alignment, overflow, wrap), how the style answers a pointer
  (`lh_gl_style_pointer_t`: hit radius, pressed look) and how it is reached
  over time (`lh_gl_style_motion_t`: transition, easing). The style reaches
  them through `lh_gl_style_get_box` / `_mut`, `_get_typography` / `_mut`,
  `_get_pointer` / `_mut` and `_get_motion` / `_mut`, and every accessor it had
  keeps its name and reads or writes through its part; `lh_gl_style_init` is
  the four parts' `init`. The smallest corner radius is read from the radii
  (`lh_gl_style_get_radius` is `lh_gl_radii_get_min`) instead of kept beside
  them, so the style stays 160 bytes on x86-64.
- The system's pointer settings reach the recognizer. Three native kernels join
  the wheel's in `lh/os/system/input.h`: `lh_os_system_input_get_drag_slop`,
  `_get_double_click_slop` and `_get_double_click_ms` (Windows asks
  `GetSystemMetrics(SM_CXDRAG / SM_CXDOUBLECLK)` and `GetDoubleClickTime`; Linux
  and macOS answer lh's defaults, since X keeps neither setting). Over them,
  `lh_os_input_read_recognizer_config(config)` (`lh/os/input.h`) writes the three
  into an `lh_input_recognizer_config_t` and leaves the rest of it alone. The
  config gains the level-1 setters it lacked for them,
  `lh_input_recognizer_config_set_slop`, `_set_double_click_ms` and
  `_set_double_click_slop`, and the three defaults have names,
  `LH_INPUT_RECOGNIZER_SLOP_DEFAULT`, `_DOUBLE_CLICK_MS_DEFAULT` and
  `_DOUBLE_CLICK_SLOP_DEFAULT` (`lh/core/input/recognizer/config/defaults.h`),
  which the default config is built from. Nothing reads the system by default: a
  desktop host that wants its user's double-click speed calls the brick and gives
  the config to its recognizer.
- gl's RGB565 kernels moved to the core beside the 32-bit ones:
  `lh_pixel_span_blend_alphas_rgb565` (each pixel its own alpha; SSE2 when the CPU
  has it), `lh_pixel_span_blend_vary_rgb565` (the portable kernel a board without
  SIMD runs), and, with `LH_LIBRARY_OPTION_SIMD_HAVE_SSE2`,
  `lh_pixel_span_blend_alphas_sse2_rgb565` and
  `lh_pixel_span_blend_alphas8_sse2_rgb565` (eight alphas from a register), each
  the portable word bit for bit, in both byte orders. `lh_pixel_span_cover_rgb565`
  lays through them as `cover_argb` does. gl calls the core:
  `lh_gl_pixmap_blend_alpha_16_sse2`, `_blend_alpha_16_octet_sse2`,
  `_blend_alpha_16_words`, `_blend_cover_16_sse2`, `_blend_cover_16_words`,
  `_blend_16_one`, `_blend_16_pair` and `_blend_16_pair_at` are gone, and
  `lh_gl_pixmap_mix_16` is the core's `lh_pixel_rgb565_mix` in the pixmap's byte
  order. gl no longer carries SIMD code of its own. Measured on an RGB565 frame of
  glyph-length rows (i7-3770K, release, run alternately with the build before):
  alpha spans 44 against 44 microseconds, covers of eight 57 against 57 -- the
  same kernels, now in one place.
- The web is an option: `LH_LIBRARY_OPTION_WEB` (default `OFF`) builds the web
  host (`lh/os/web/`, with the OS) and the browser side of gl
  (`lh/gl/canvas/web.h` and its glyph atlas, `lh/gl/web/buf.h`,
  `lh/gl/web/player/page.h`, and with the OS `lh/gl/web/player.h`). Before, the
  host was built with every OS build and the browser side with every gl build.
  `lh/gl.h` includes the web headers only with the option. The formats of the
  web -- JSON, XML, HTML, WebSocket frames (`lh/core/web/`) -- stay in the core.
  A program that serves a browser turns the option on
  (`docs/guides/usage-web.md`).
- The gl window paints only what changed. An update hands each rectangle of the
  view's damage to the window system (`lh_gl_window_invalidate_damage`, over
  `lh_os_window_invalidate_rect`) instead of invalidating the whole window, and
  the paint draws the rectangle the system asks for
  (`lh_gl_window_try_get_paint_area`, `lh_gl_view_draw` with that damage) — the
  changes and any exposure — instead of the whole frame. A change made between the
  update and the paint is handed to the system too, unless this paint covers it,
  so nothing is dropped. A scroll's damage on the canvas, and a running animation,
  still ask for the whole window. In a real 800x600 window of 48 cards, one card
  changing colour costs a paint of 53-90 microseconds (median) against 0.9-1.4
  milliseconds before: 8 100 pixels drawn instead of 480 000.
- A four-bit mask is read eight pixels a step in the core: gl's
  `lh_gl_mask_unpack_4_words`, `lh_gl_mask_unpack_4_sse2` and
  `lh_gl_mask_get_coverage_8` moved to `lh/core/pixel/mask.h` as
  `lh_pixel_mask_unpack_4_words`, `lh_pixel_mask_unpack_4_sse2` and
  `lh_pixel_mask_get_coverage_8`, and `lh_pixel_mask_get_row_coverage` takes a
  four-bit row through them, a whole step in one store; every other depth goes
  through the new `lh_pixel_mask_get_row_coverage_by_samples`, the loop it had.
  `lh_gl_mask_coverage_run` calls the core. Unpacking a paragraph's glyphs a row
  at a time went from about 110 to about 70 microseconds a frame of the `text`
  scene of `bench/lvgl/`. gl's text is unchanged, and every picture is the same
  to the byte.
- gl breaks its lines with the core: `lh_gl_text_line_measure` calls
  `lh_str_wrap_measure` with the new `lh_gl_text_line_get_code_advance` and
  `lh_gl_text_line_get_wrap_width`; `lh_gl_text_line_next_of` and
  `lh_gl_text_is_line_end` are gone (`lh_str_wrap_get_next_of`,
  `lh_str_wrap_is_line_end`). Every picture of `bench/lvgl/` is the same to the
  byte, and gl's text frame is unchanged (281 / 284 microseconds against 297 / 265
  before). `lh_gl_text_line_get_wrap_width` is not written as `max(width, 0)`:
  GCC 16.1 with LTO derives wrong known bits for such an argument (IPA bit-CP marks
  all its bits zero) and folded the breaking away in the bench; the comment at the
  function says so.
- gl's SIMD alpha kernels moved to the core: `lh_pixel_span_blend_alphas_argb`
  (each pixel its own alpha: runs of one alpha as one colour, short stretches
  through SSE2 or the scalar kernel), `lh_pixel_span_blend_vary_argb`,
  `lh_pixel_span_over_opaque_argb` (two channels at a time over one opaque word),
  and, with `LH_LIBRARY_OPTION_SIMD_HAVE_SSE2`,
  `lh_pixel_span_blend_alphas_sse2_argb`, `_blend_alphas8_sse2_argb` and
  `_over_alphas_sse2_argb`, each the scalar word bit for bit.
  `lh_pixel_span_cover_argb` lays through them. A row's clear ends are skipped,
  and a row under 16 pixels goes to SSE2 whole. gl calls the core:
  `lh_gl_pixmap_blend_alpha_32`, `_blend_vary_32`, `_blend_alpha_32_sse2`,
  `_blend_alpha_32_quad_sse2`, `_blend_alpha_32_over_quad_sse2`,
  `_blend_alpha_32_over_sse2` and `lh_gl_color_argb_over_opaque_span` are gone,
  and `lh_gl_pixmap_blend_cover_32_sse2` is the core's eight-pixel form. On
  `bench/lvgl/` gl's shadow frame went from 690 to 537 microseconds; gl's text is
  unchanged, and every picture is the same to the byte. The RGB565 kernels stay
  in gl for now (`docs/cleanup.md`).
- `lh_pixel_shadow_is_equal` and `lh_pixel_round_box_is_equal` say whether two
  shadows or boxes are the same; `lh_pixel_shadow_ramp_init` carries its
  quotient down the levels instead of dividing at each (two divisions a ramp,
  not 255).
- The shadow moved from gl to the core, in sub-pixel whole numbers:
  `lh_pixel_round_box_t` (`lh/core/pixel/round/box.h`,
  `round/box/fields.h`: a rounded rectangle, its coverage, the whole pixels it
  touches, and the run of a row it covers wholly), `lh_pixel_shadow_t`
  (`lh/core/pixel/shadow.h`, `shadow/fields.h`: a soft shadow laid off one box,
  `_get_row`, `_get_fade`, `_get_alpha`, `_get_span`) and
  `lh_pixel_shadow_ramp_t` (`shadow/ramp.h`, `shadow/ramp/fields.h`: the corner
  fade as thresholds of the squared distance). `lh_gl_shadow_shape_t` and
  `lh_gl_shadow_ramp_t` are gone; gl lays its shadow with
  `lh_gl_shadow_get_pixel_shadow` and its boxes with `lh_gl_radius_get_box`,
  and `lh_gl_radius_coverage` and `lh_gl_radius_full_span` call the core. Every
  gl picture of `bench/lvgl/` is the same to the byte, and a shadow frame takes
  as long. Holding the run to the coverage pixel by pixel, two faults of gl's
  run came to light and are fixed: at a fractional place its right end was the
  left one mirrored, taking pixels short of 255 for the box's, and a corner's
  reach stopped at `inner * inner` where a pixel is at 255 up to
  `(inner + 1)^2` less one. On whole pixels the run is the same as before.
- The core gradient gained what a drawer needs: `lh_pixel_gradient_is_vertical`,
  `lh_pixel_gradient_is_opaque`, and the colours of a row or a column
  (`lh_pixel_gradient_table_get_row`, `_get_column`, a run of
  `LH_PIXEL_GRADIENT_TABLE_RUN` at a time); the pixel spans lay a colour per
  pixel (`lh_pixel_span_blend_each_argb`, `_blend_each_rgb565`,
  `_cover_each_argb`, `_cover_each_rgb565`).
- The gradient moved from gl to the core, in whole numbers and `0xAARRGGBB`
  colours: `lh_pixel_gradient_t`
  (`lh/core/pixel/gradient.h`, with `gradient/fields.h`, `shape.h`, `stop.h`,
  `stop/fields.h`, `stop/count.h`, `stop/initializer.h`), the sine it is laid
  along (`lh_pixel_gradient_sine`), the colour between two stops carried a step
  at a time (`lh_pixel_gradient_lerp_t`), the table of its 256 colours
  (`lh_pixel_gradient_table_t`: `_fill`, `_map`), and the sampler that gives
  the positions of a row or a column with additions only
  (`lh_pixel_gradient_sampler_t`). `lh_gl_gradient_t`, `lh_gl_gradient_stop_t`,
  `lh_gl_gradient_shape_t`, `lh_gl_gradient_stop_count_t`,
  `lh_gl_gradient_sine` and `lh_gl_gradient_sampler_lerp_t` are gone — gl uses
  the core's (`lh_pixel_gradient_init`, `_set_linear`, `_set_radial`,
  `_get_stops_count`, ...; `lh_gl_gradient_get_stop_count` was a second name
  for `_get_stops_count`). gl keeps only the step from its own types:
  `lh_gl_gradient_init_stops` and `lh_gl_gradient_color_at` take gl's colours,
  `lh_gl_gradient_frac_at` gl's box, laid on its whole pixels
  (`lh_gl_gradient_get_box_px`), and `lh_gl_gradient_sampler_t` is the core's
  sampler and the table in gl's colours (`_row`, `_column`, `_map`). Every gl
  picture is the same to the byte; the walk now gives positions that are then
  looked up, which costs gl's radial frame 6 % and a diagonal one 3–5 % on
  `bench/lvgl/` — still ahead of LVGL.
- The web host left gl. It is transport, not interface, and it no longer
  needs `LH_LIBRARY_OPTION_GL` — only `LH_LIBRARY_OPTION_OS`; it is now built
  and tested wherever there is an operating system (MSVC and Linux included).
  - `lh/gl/web/host.h`, `lh/gl/web/host/*` → `lh/os/web/host.h`,
    `lh/os/web/host/*`; `lh_gl_web_host_*` → `lh_os_web_host_*`,
    `LH_GL_WEB_HOST_*` → `LH_OS_WEB_HOST_*`.
  - `lh/gl/web/app.h`, `lh/gl/web/app/*` → `lh/os/web/app.h`,
    `lh/os/web/app/*`; `lh_gl_web_app_*` → `lh_os_web_app_*`,
    `LH_GL_WEB_APP_*` → `LH_OS_WEB_APP_*`. The routes take the names of their
    path: `lh_gl_web_route_*` → `lh_os_web_app_route_*`,
    `lh_gl_web_stream_route_*` → `lh_os_web_app_stream_route_*`.
  - The WebSocket frames are data: `lh/gl/web/ws.h` → `lh/core/web/ws.h`,
    `lh_gl_web_ws_*` → `lh_web_ws_*`, `LH_GL_WEB_WS_*` → `LH_WEB_WS_*`.
  - `lh/gl.h` no longer includes the host or the frames; it includes the gl
    player (`lh/gl/web/player.h`) when `LH_LIBRARY_OPTION_OS` is on. The gl
    player and `lh/gl/web/buf.h` stay in gl.
- The web host no longer knows glyphs. `lh_gl_web_app_frame_fn` and
  `lh_gl_web_app_frame` take `lh_bool_t restart` — a client that holds nothing
  of the earlier frames gets this one — instead of the host's
  `lh_gl_canvas_web_glyphs_t *`. The glyph set moved from the host's stream
  (`lh_gl_web_host_stream_get_glyphs` / `_get_glyphs_mut` / `_set_glyphs`
  removed, `lh_gl_web_host_stream_fields` loses `glyphs_type`) into the gl
  player (`lh_gl_web_player_get_glyphs_mut`, `lh_gl_web_player_fields` gains
  `glyphs_type`), which empties it on a restart. The last tie between the host
  and gl's drawing is cut, so the host can move to `lh/os/web/`.
- **The application and its windows run on contracts.** LH says what it needs
  from below as two tables of calls, and a backend fills them: Win32, X11 and
  AppKit through the system backend, a board's panel and touch driver, a test's
  fake, a host's own. The same `lh/os/app.h` and `lh/os/window.h` are built and
  run with an operating system and without one; no `#if` in them decides which.
  Nothing is installed by default: an application opens a window only on a
  window backend it was given, and runs its loop only on a loop backend it was
  given — either missing is a checked failure. A desktop host now writes:

  ```c
  static lh_os_app_backend_t loop;
  static lh_os_window_backend_t windows;

  lh_os_app_backend_system_init(&loop);
  lh_os_window_backend_system_init(&windows);
  lh_os_app_install_backend(&app, &loop, lh_null);
  lh_os_app_install_window_backend(&app, &windows, lh_null);
  ```

- `lh_os_window_backend_t` (`lh/os/window/backend.h`, `lh/os/window/backend/fields.h`,
  `lh/os/window/backend/<slot>/fn.h`): what a window needs from below. Required:
  `open`, `close`, `invalidate`, `invalidate_rect`, `now`. Optional, each with
  its fallback: `set_timer`, `set_enabled`, `minimize`, `set_maximized`,
  `set_corner_radius`, `get_client_size`, `get_position`, `get_paint_region`,
  `now_us`. The backend keeps its own state per window behind one opaque
  pointer (`lh_os_window_get_native` / `lh_os_window_set_native`) and calls the
  window back through the `lh_os_window_on_native_*` up-calls, which are
  portable now. A window takes the table from its application when it is
  opened, a modal child from its parent.

- `lh_os_app_backend_t` (`lh/os/app/backend.h`, `lh/os/app/backend/fields.h`,
  `lh/os/app/backend/wait/fn.h`, `lh/os/app/backend/wake/fn.h`): what an
  application's loop needs — `now`, `wait`, `wake`. `lh_os_app_run` is one
  portable loop: the time, `lh_os_app_step`, then a wait until the next timer,
  while `lh_os_app_is_running`. `lh_os_app_quit` wakes the backend.

- The system backend is one brick per contract over the existing
  `lh_os_system_window_*`: `lh/os/window/backend/system.h`
  (`lh_os_window_backend_system_init`, and `lh_os_window_backend_system_get_handle`
  for code that needs the system's handle, such as a GDI renderer) and
  `lh/os/app/backend/system.h` (`lh_os_app_backend_system_init`). They are the
  only part built under `LH_LIBRARY_OPTION_OS_WINDOW`.

- `lh_timer_clock_fn` (`lh/core/timer/clock/fn.h`): a clock as a slot,
  `lh_tick_t(lh_ptr)`. Both contracts take their time from one.

- `lh_os_app_t` is a **step**, the timers it fires and its top-level windows,
  everywhere. The step has the shape of a rail loop's step
  (`lh_os_app_step_fn`), so one can stand in for the other, and
  `lh_os_app_step(app, now)` is the whole application in one call. A host that
  runs its own loop (rail, a browser) calls the step and never `lh_os_app_run`.

- `lh_os_window_t` holds what is the application's: the tree, the reactions,
  the input recognizer, and **the place** (`lh_os_window_get_rect`,
  `lh_os_window_set_rect`, `lh_os_window_get_size`, `lh_os_window_set_size`).
  The frame, the corner and the placement are the application's asks, read by
  the backend in `open`; the maximized state, the zone callback, the pressed
  buttons and the paint target are the window's, whoever fills them. Without
  the backend's own answers, `lh_os_window_get_client_size` and
  `lh_os_window_get_position` answer with the place.

- The size of a window goes through `lh_os_window_set_size`, and that call
  tells the application about the change (`lh_os_window_set_on_resize`). The
  backend's resize ends in the same call, so a layout hears about a size from
  one place whether it came from the backend or from the application.

### Removed

- **`lh/gl` is removed, whole.** The LVGL-style UI model — the entity tree, the
  view, the canvas and its software / web backends, styles, layout, text,
  shadows, blur, the declarations and the web player — cost several times the
  memory of the model that replaces it, by design and not by the length of its
  functions, so it is deleted rather than repaired. The last tree with it is
  commit 178e9b17. Gone with it, because they existed only for it:
  - the options `LH_LIBRARY_OPTION_GL`, `LH_LIBRARY_OPTION_GL_FONT_ROBOTO`,
    `LH_LIBRARY_OPTION_GL_CANVAS_DEPTH` and `LH_LIBRARY_OPTION_GL_SHADOW_MASK`;
  - the GDI render backend `lh/os/render/backend/gdi.h` (gl's canvas into a
    window);
  - the baked Roboto, `fonts/Roboto-Regular.ttf` and its Apache-2.0 notice;
  - `scripts/css2decl.py`, `scripts/font.py`, `scripts/image.py` and their
    self-tests; `bench/lvgl/`, `bench/src/lh/gl/`, `bench/ROUNDED_BORDERS.md`;
  - `example/window_stats.c` and `LH_BUILD_EXAMPLES` (it was the only example);
  - `docs/subsystems/gl.md`, `docs/subsystems/renderer3d.md`,
    `docs/guides/usage-web.md`, and the drawing sections of the desktop and
    microcontroller guides.

  What stays is the data under `lh/core/`: pixels (`lh/core/pixel/*`: spans,
  masks, gradients, round corners, shadow ramps), fonts as data (`lh_font_t`),
  input, math. The window, the app and the web host stay in `lh/os/`; they
  never needed gl.
- `LH_LIBRARY_OPTION_GL_GRADIENT_MAX_STOPS` is renamed to
  `LH_LIBRARY_OPTION_PIXEL_GRADIENT_MAX_STOPS`: the gradient is the core's
  (`lh_pixel_gradient_t`), and its option now says so. No alias: the old name
  is gone with gl.
- `lh_gl_style_set_radius`: it wrote the cached smallest radius alone, which no
  caller outside the style did, and the style no longer keeps that cache. The
  radius is the radii's: `lh_gl_style_set_radius_v` (all four corners) and
  `lh_gl_style_set_radii_v` set it.
- `lh_controller_t` (`lh/core/controller.h`, `lh/os/controller.h` in 0.4.0)
  with its handlers, flags, initializers, dispatch and `lh_controller_sink`,
  and `lh/gl/view/controller.h` (`lh_gl_view_controller_handle_event_is_handled`,
  `lh_gl_view_controller_cancel`). It held a recognizer, an "enabled" flag and
  three callbacks beside the window's own sink, so a window had two input
  paths; one chain of sinks with the recognizer in front does the same
  (see Changed). `lh_test_os_controller` goes with it; the recognizer, the
  window, the view and the web player test the chain.
- `lh_gl_web_player_get_owns_controller` / `_set_owns_controller`: the player's
  own recognizer is in front of its view exactly when the hooks bring neither
  an input nor a recognizer, which `lh_gl_web_player_get_routed_recognizer`
  says.
- The configurator project is dropped from lh's guides and scripts:
  `docs/guides/usage.md`, `usage-desktop.md`, `usage-web.md` and
  `docs/subsystems/gl.md` describe a desktop and a browser program on their own
  instead of walking through it, and `scripts/gen-icons.py` and
  `scripts/icons-preview.py`, which made and previewed that application's icons,
  are gone.
- `scripts/css2decl.py` names what it writes `app_ui_*` when no `--prefix` is
  given (was `lh_cfg_ui_*`, that application's prefix), and the generated header's
  guard is `APP_UI_GENERATED_H`. A program that passes `--prefix` gets the same
  names as before.
- The `lh/gx` part, written beside `lh/gl` to replace it, is gone with its
  tests, the `bench/lvgl/` scene, the `example/gx_*` programs, `bench/mcu/` (which
  measured it) and `docs/design/gx.md`. What it moved into the core stays there
  and gl uses it: the spans, the gradient, the shadow, the rounded box, the
  four-bit mask kernels, the line breaking (`lh/core/str/wrap.h`).

- `lh_font_get_default` from `lh/core/font.h`: it was declared but never
  defined. The built-in font is `lh_gl_font_get_default` until it moves to the
  core with the swap (`docs/cleanup.md`).
- `lh_os_window_get_handle` and `lh_os_window_set_handle`: the handle is the
  system backend's (`lh_os_window_backend_system_get_handle`).

- `lh_os_window_get_paint_dc`: it is `lh_os_window_get_paint_target`, because
  what a paint draws on is the backend's — a device context on Win32, a paint
  context on X11 and AppKit, a pixmap on a board.

- `lh_os_window_set_frame_stats` and `lh_os_window_get_frame_stats`: the window
  no longer knows gl's types. A paint is measured by `lh_gl_frame_meter_t`
  (`lh/gl/frame/meter.h`), a paint that wraps the real one — the drawn rectangle
  from the window, the request and the time from the backend's optional
  `get_paint_region` and `now_us` slots — and records each frame into an
  `lh_gl_frame_stats_t`. `lh_gl_frame_meter_attach` makes it a window's paint.

### Fixed

- The `socket_poll` tests failed now and then on a Windows machine with a network
  filter (an ad blocker, a VPN), where a loopback byte can take more than a second
  and a close can arrive as a reset; plain Winsock shows both. They wait up to 5 s
  now, and `reports_eof_as_readiness` skips, saying why, when the connection was
  reset.
- The font search on Linux (`lh_os_system_font_try_find`) called
  `lh_str_append_cstr`, which does not exist, so a program that used it did not
  link, `lh_test_os` among them. It uses `lh_str_assign_view` now.
- `lh_net_ip4_socket_addr_is_less` denied that `1.2.3.4:80` is less than
  `1.2.3.4:81` in a Release build with LTO made by GCC 11: the compiler lost the
  write of `lh_net_ip4_socket_addr_get_ip` into the caller's variable. lh is
  built with `-fno-ipa-modref` on GCC 11 now, next to `-fno-ipa-icf`; GCC 12.3
  and 15.2 were not affected. Found by `lh_test_net`.
- `lh_wstr_ptr_compare` and `lh_wstr_ptr_rcompare` (case-sensitive) returned
  the first differing *byte*, which lies inside its wide character whenever the
  characters differ above their first byte — always on a big-endian CPU, where
  the 68000 also faults on the misaligned read. They return the character that
  holds that byte now (`lh_ptr_align_down_grid`). Found by running the tests on
  the 68000 under QEMU (`cmake/toolchain/m68k-linux.cmake`, added with the
  `add_test` change that lets CTest run them through the emulator).
- `os_window.a_long_press_comes_due_on_the_window_timer_alone` opens a real
  window, and another window opening on the desktop (a console, a parallel run
  of the test) takes its focus: the focus loss rightly cancels the press before
  its long press is due, and the test failed. It counts the focus losses now and
  skips, saying why, when one came before the long press; with the focus kept it
  still fails when the timer does not bring the long press. Eight copies run at
  once: seven skip, the one that kept the focus passes.
- `lh_os_module_hook.an_overrunning_handler_is_dropped` gives each handler 50 ms
  and its slow handler sleeps 200 ms, instead of 1 ms and 20 ms: on a machine
  busy with a build the handler that does nothing ran past 1 ms too, both were
  dropped, and the test failed though the chain was right.
- `os_logger_queue.the_worker_flushes_on_its_period_without_a_sync` waits for the
  worker's three flushes, up to five seconds, instead of sleeping a fixed 100 ms:
  on a machine busy with a build the worker ran once in that time and the test
  failed, though the queue was right. It still fails when the flushes never
  come without a sync.
- Gradient sampler preparation retains each stop interval while filling its 256
  colours. On i.MX RT105x, a two-stop sampler fell from 87?98 to 35?39 ?s and a
  full 480 ? 320 frame of 24 vertical-gradient cards from 27.55 to 25.10 ms.

- Identical box shadows reuse one alpha mask
  (`lh_gl_canvas_sw_shadow_mask_fill`). The first builds it; the rest only blend it.
  The side of that mask is `LH_LIBRARY_OPTION_GL_SHADOW_MASK` (default 160). A
  larger outset is drawn row by row.

- A constant coverage over a repeated destination word is mixed once
  (`lh_gl_pixmap_blend_const_32`), and a card row calls that directly. Where the
  coverage changes and the word does not, the channels are taken once
  (`lh_gl_color_argb_over_opaque_span`). A card fill, a shadow edge and a glyph
  row were mixing every pixel.

- Pointer drags and wheel input skip fitting button/container interiors when
  selecting a surrounding scrollable container. A standalone fitting button
  still suppresses a click after a drag. Added `lh_gl_container_can_scroll`
  and `lh_gl_entity_find_scrollable` as the shared selection bricks.

- Full view frames retain a whole-target presentation clip when child widgets
  introduce smaller clips, so unscaled windows also present headers and footers.

- MSVC builds the tests again: `test/src/lh/core/str/format/text.cpp` held a
  raw NUL byte inside a character literal, which GCC only warned about.

- The test configuration without an operating system builds again: the os tests
  that need the operating system (`fs/stat`, the loader, `system/name`, `os.cpp`)
  are marked as not built there, as the others already were.

### Added

- `cmake/toolchain/cortex-m4.cmake`: lh cross-built for a Cortex-M4 with no
  operating system.
- The examples build with the OS off: `example/window_stats.c` is built only
  with the OS and its window system.
- `example/gx_window.c`: the controls of `example/gx_controls.c` in a desktop
  window. `example/gx_web_button.c` is now `example/gx_web.c` over the same
  screen.
- `lh_pixel_mask_get_row_coverage`: a row of a mask as coverage `0..255`, the
  per-pixel read a row at a time, scaled by one multiplication.
- `lh_str_utf8_is_continuation`, `lh_str_utf8_get_prev_size`: a step back over
  one UTF-8 character, never into the middle of one.
- `lh_str_append_uint`, `lh_str_append_sint`: a number's digits appended to a
  string. `lh_web_json_writer_put_uint` / `_put_sint` now delegate to them.
- `example/gx_web_button.c` (`LH_BUILD_EXAMPLES`, with the GL and OS options):
  a button that counts its clicks, in the browser at http://127.0.0.1:8080/.
- `lh_web_json_writer_put_sint`, `lh_web_json_writer_put_uint`,
  `lh_web_json_writer_put_hex`: a number or hex digits appended with no node,
  for a writer that writes values as it goes.

- The packed coverage mask, the bitmap font and its runs of code points are the
  core's now, as data: `lh_pixel_mask_t` (`lh/core/pixel/mask.h`,
  `lh/core/pixel/mask/fields.h`, `lh/core/pixel/mask/initializer.h`),
  `lh_font_t` (`lh/core/font.h`, `lh/core/font/fields.h`) and
  `lh_font_range_t` (`lh/core/font/range.h`, `lh/core/font/range/fields.h`,
  `lh/core/font/range/initializer.h`). gl keeps its names until the swap:
  `lh_gl_mask_t`, `lh_gl_font_t` and `lh_gl_font_range_t` are the core's types,
  their functions call the core's, and the generated Roboto tables are
  unchanged. `lh/gl/{mask,font,font/range}/fields.h` are gone; a forward
  declaration of `struct lh_gl_font` is `struct lh_font` now.

- `lh_str_utf8_get_next_code` (`lh/core/str/utf8.h`): the UTF-8 decoder,
  out of gl (`lh_gl_text_next_code` calls it). The end of the string and ASCII
  are decided in line (`LH_ATTRIBUTE_FORCE_INLINE`), anything longer in
  `lh_str_utf8_read_after_lead`. gl's own text calls it directly. Measured A/B
  against the commit before, in one session with `lh_bench`: `text_get_size`
  0.71, `text_draw_cyrillic` 0.86, `text_next_code` 0.85, `text_line_measure`
  0.93, drawing 0.93–0.98. A first version that called out of line for every
  character was 1.15–1.30 slower on measuring; that is why the fast path is in
  the header.

- `lh/core/pixel/round.h`: the coverage of a rounded rectangle per pixel, in
  fixed point (`LH_PIXEL_ROUND_SUBPIXEL`), a square root only on the edge's
  ramp. gl's `lh_gl_radius_*` now call it instead of carrying their own copy;
  measured A/B in one session with `lh_bench`, `fill_round_rect` 0.92–1.03.

- `lh/core/pixel/`: the pixel arithmetic every renderer of LH shares, on plain
  words. `channel.h` — the rounding divide by 255, two channels mixed in one
  word, weighing, widening; `argb.h` — `0xAARRGGBB` laid over an opaque or a
  translucent pixel; `rgb565.h` — 565 to 888 and back, the swapped byte order,
  the 565 blend; all `LH_ATTRIBUTE_FORCE_INLINE`. `span.h` — a run of pixels
  laid over with one colour (mixed once per run of equal words) or through a
  coverage mask, for `argb8888` and RGB565. gl's colour and pixmap now call
  these instead of carrying their own copy (`lh_gl_color_argb_over*`,
  `_mix_pair`, `_div255_round*`, `lh_gl_pixmap_blend_const_32`, the 565
  helpers); measured with `lh_bench` before and after, every case within the
  bench's noise (0.88–1.04).

- `lh_gl_point_t` (`lh/gl/point.h`, `lh/gl/point/initializer.h`): the first brick of the
  `lh/gl` part, an integer point on the graphics plane (`x` right, `y` down). It reuses
  `lh_math_point_fields` for its members and has the accessors `lh_gl_point_get_x` /
  `_get_y` / `_set_x` / `_set_y`, `lh_gl_point_init` / `_init_empty`, and the
  comparisons `lh_gl_point_eq`, `_is_at_least`, `_is_less` and `_is_greater`, and the
  moves `lh_gl_point_offset`, `_min` and `_max`.

- `lh_gl_rect_t` (`lh/gl/rect.h`, `lh/gl/rect/initializer.h`): an axis-aligned,
  half-open rectangle on the graphics plane: an `lh_gl_point_t` origin plus an `lh_gl_size_t`,
  with the members of `lh_math_rect_fields`. Fields are private; the methods use only the
  accessors and the `lh_gl_point_*` / `lh_gl_size_*` methods:
  `lh_gl_rect_get_origin` / `_get_origin_mut` / `_get_size` / `_get_size_mut`,
  `_set_origin`, `_set_size`, `_init`, `_init_origin_size`, `_init_empty`,
  `_from_extent`, `_from_min_max`, `_get_end`, `_get_origin_min` / `_get_origin_max` /
  `_get_end_min` / `_get_end_max`, `_is_empty`, `_contains_point`, `_eq`,
  `_is_at_least` / `_is_less` / `_is_greater`, `_intersection`, `_intersects`,
  `_union`, `_offset` and `_inset`.

- `lh_gl_size_t` (`lh/gl/size.h`, `lh/gl/size/initializer.h`): a size on the graphics
  plane. In LH terms a size is a point, so it is a direct alias of `lh_gl_point_t` (`x` is the
  width, `y` the height) with its own methods, built only on `lh_gl_point_*`:
  `lh_gl_size_get_width` / `_get_height` / `_set_width` / `_set_height`, `_init`,
  `_init_empty`, `_from_extent`, `_eq`, `_is_at_least`, `_is_less`, `_is_greater`,
  `_is_empty`, `_min`, `_max`, `_min_side` and `_inset`. The fields stay private:
  callers use the methods only.

- Container `scroll_enabled` separates native scrolling from holding children.
  Containers enable it by default; buttons disable it. Programmatic positioning
  remains available, and scroll_chain independently controls ancestor routing.

- Entity `scroll_chain` permission: pointer and wheel routing can be stopped on
  any entity in the parent path, independently of hit-test stacking. Defaults
  to enabled; selection is fixed for a pointer sequence. Drag takeover ends the
  target's press once without a click, preserving scrolling and inertia.

- `lh_gl_window_t` (`lh/gl/window.h`): native window, software screen, canvas,
  view and controller composed around a caller-owned entity tree. Standard
  input, resize cancellation, animation ticks and exposure painting are wired
  once; an optional update hook keeps application values in the application.

- `lh_gl_canvas_stroke_box`: inset rounded borders with independent corner radii,
  alpha and clipping; native entity borders with uniform widths now follow the
  same corners as their gradient or solid fill. Straight sides use bulk fills.

- `lh/core/math/fit.h`: centred aspect-preserving viewport geometry and inverse
  point mapping, shared by Windows presentation, X11 presentation and input.
- X11 `surface_present_fit` now scales with nearest-neighbour sampling and fills
  letterboxes, reusing a native surface until the destination size changes.
  Previously the 480x320 frame stayed in the corner of a 960x640 window.

- `lh_mb_batch_t` (`lh/core/net/modbus/batch.h`, with `batch/item.h` and `batch/phase.h`):
  several values at scattered holding registers written as one action with one outcome, no
  I/O of its own. `lh_mb_batch_try_begin` takes up to `LH_MB_BATCH_MAX` values at ascending
  addresses; `lh_mb_batch_try_next` hands out the next `lh_mb_job_t` and
  `lh_mb_batch_settle` takes what became of it. Values at consecutive addresses go in one
  write many, a lone value in a write one, a gap is never written; then one read-back that
  crosses gaps of at most `gap` registers (and at most `LH_MB_READ_MAX` wide). A value that
  reads back as another word is written once more, alone, up to `max_tries` writes; each
  value ends confirmed, refused (with the device's code), failed, mismatched (with the word
  the device holds) or unverified. A user that has a one-frame write for scattered registers
  replaces the write steps and keeps the rest.- `lh_mb_bus_t` (`lh/core/net/modbus/bus.h`): one line, one job at a time, without
  blocking. It takes an `lh_mb_job_t` -- a read or a write, any unit -- so requests from a
  poll, a screen and a gateway go down the same line; sends a request that timed out or
  came back broken again up to `lh_mb_bus_get_retries` times (`lh_mb_bus_is_retryable`: a
  refusal is an answer and a lost stream must be reopened, neither is retried);
  `lh_mb_bus_try_start` sends, `lh_mb_bus_poll` looks once, `lh_mb_bus_release` frees
  the line. The retry loop a master wrote around `lh_mb_link_t` itself is now here, once.
- `lh_mb_job_t` (`lh/core/net/modbus/job.h`): one request written down -- unit, function,
  first register, count, the words of a write -- with `owner` and `ticket` that belong to
  the submitter and come back with the outcome. `lh_mb_job_queue_t` (`job/queue.h`): a
  ring of jobs over lent storage that drops every job of one owner
  (`lh_mb_job_queue_discard_owner`), for a gateway client that went away.
- `lh_lanes_t` (`lh/core/lanes.h`): which of several queues gets the next turn -- the
  lowest ready lane, unless a lower one has let its patience of turns go by. Patience 1
  makes two busy lanes alternate; nothing starves.
- `lh_mb_link_set_quiet_us` (`lh/core/net/modbus/link.h`): over RTU, a question that follows
  a failed one waits until the line has been quiet for that long, and what arrives
  meanwhile is thrown away. An RTU answer has no request id, so an answer that comes after
  its question timed out was read as the answer to the next question -- same unit, same
  function, same width, the values of the one before. The wait is inside the link
  (`lh_mb_link_poll` sends the held-back question once the line is quiet, its timeout
  starting then; a line that never goes quiet ends it as a timeout), so `lh_mb_bus_t`
  and every other user of the link get it. It is off while the quiet is 0, and over MBAP,
  where the transaction id tells the late answer. A line that has just been opened may
  still carry what the last session left on it: `lh_mb_link_set_stream` makes the first
  question wait for the same quiet, and `lh_mb_link_require_quiet(link, silence_us)` asks
  for a longer one -- a device can sit on an answer for as long as the timeout, so a master
  that opens a line wants at least the timeout -- or for any line opened some other way.
- `lh_mb_image_t` says what moved: `lh_mb_image_store` and `lh_mb_image_fail` return how
  many wants changed (words or status) and mark them (`lh_mb_image_is_value_changed`,
  `lh_mb_image_clear_value_changed`), so a master can tell a screen "this value changed"
  without a second copy of every value. `lh_mb_image_try_copy_read` makes the request that
  stores an answer from outside the plan (a write's read-back, a gateway client's read)
  into the wants wholly inside it; `lh_mb_image_find_from` finds the first want at or after
  an address.

### Changed

- `LH_GL_RECTS_MAX` is `16` instead of `8`: `lh_gl_rects_t` (the canvas's drawn list, the view's
  pending damage) keeps up to sixteen rects apart before it starts squeezing; each list costs
  about 128 bytes more.

- The view's pending damage is a region, not one rect. `lh_gl_view_fields` takes a sixth
  parameter, `rects_type` (`lh_gl_rects_t`), and holds `rects_type pending` instead of
  `rect_type pending` + `has_pending`; `lh_gl_view_is_has_pending` and
  `lh_gl_view_set_has_pending` are removed (`lh_gl_view_has_damage` answers "does anything
  wait"), and `lh_gl_view_get_pending`, `_get_pending_mut`, `_set_pending` work on
  `lh_gl_rects_t`. `lh_gl_view_add_damage` adds through `lh_gl_rects_add` (touching rects
  merge, rects apart stay apart, a full list squeezes) instead of taking the hull with
  `lh_gl_rect_union`, and `lh_gl_view_take_damage` now hands out `lh_gl_rects_t *` and clears
  it. A caller that took one `lh_gl_rect_t` invalidates each rect of the list instead.

- The tests of the Modbus bricks mirror their headers: `test/src/lh/core/net/modbus/<brick>.cpp`
  (and `math/scalar/centre.cpp`) instead of names glued with `_`; the health tests left
  `image.cpp` for `health.cpp`.

- `lh_mb_plan_reads_with_gap`, `lh_mb_count_requests_with_gap`, `lh_mb_find_run_last_with_gap`,
  `lh_mb_reach_with_gap`: the gap a request may cross is an argument; the forms without it
  use `LH_MB_GAP_MAX` (8). Over Modbus TCP a request costs a round trip and the bytes
  almost nothing: on a real register map, values every second laid out ten registers
  apart took 24 requests with a gap of 8 and 8 with a gap of 16.
- `lh_mb_schedule_find_due` sends a watched request first, then the one latest **relative
  to its period** (`lh_mb_schedule_get_lateness`, `lh_mb_schedule_is_read_watched`). On a
  line that cannot carry every period, every period now stretches by the same factor;
  ordered by absolute lateness, slow requests many seconds late always beat fast ones one
  second late.

- `lh_mb_schedule_t` (`lh/core/net/modbus/schedule.h`): which request of a plan is due
  next. Each want has a period (a card's "refresh every"), a request is polled at the
  shortest period of its wants, the most overdue request goes first
  (`lh_mb_schedule_find_due`), and every attempt, answered or not, schedules the next one
  a period later (`lh_mb_schedule_mark_done`), so a dead device is not asked as fast as a
  loop can spin. What is on a screen is watched (`lh_mb_schedule_watch`, counted): polled
  at the fast period (`LH_MB_SCHEDULE_FAST_US`, 0.5 s) and due at once, so a screen that
  opens shows fresh values.

- `lh_mb_image_t` (`lh/core/net/modbus/image.h`): what a master knows of a device, want by
  want -- the registers it reads, how much each value can be trusted
  (`lh_mb_value_status_t`, `value/status.h`: unread, fresh, stale, refused) and when it was
  last stored. Built from the wants `lh_mb_plan_reads` plans from; an answer is stored by
  its request (`lh_mb_image_store`), a failed request keeps the values and marks them stale
  or refused (`lh_mb_image_fail`); `lh_mb_image_find` resolves an address to a want once.
  A master no longer blanks a value because one request waited out a busy device.
- `lh_mb_health_t` (`lh/core/net/modbus/health.h`): a device is gone after
  `LH_MB_HEALTH_LIMIT` (10) failures in a row, not on the first; any answer, a refusal
  included, starts the count again. A real controller was measured holding requests for
  a second every few seconds; one failed request is not a lost device.

- `lh_mb_want_get_end` (one past a want's last register, 32 bits) and `lh_mb_find_run_last`
  (the last want of a request: the one rule `lh_mb_plan_reads` and `lh_mb_count_requests`
  both follow, so they cannot disagree). `LH_MB_EXCEPTION_GATEWAY_PATH` (0x0A) and
  `LH_MB_EXCEPTION_GATEWAY_TARGET` (0x0B), the exceptions a Modbus gateway answers with.

- Modbus server: `lh_mb_server_t` (`lh/core/net/modbus/server.h`), the device side of
  `lh_mb_link_t` over the same streams and framings (RTU, Modbus TCP). Codes 0x03, 0x04,
  0x06, 0x10; every other code is refused as an illegal function. The register map is the
  application's, behind `lh_mb_server_read_fn` / `lh_mb_server_write_fn`
  (`server/read/`, `server/write/`); a request reaches them only after every check the
  protocol makes, and what fails one is refused with the exception the specification names
  for it. Over RTU another unit's request is stepped over, unit 0 is a broadcast (done, not
  answered), and with `lh_mb_server_set_gap_us` silence ends a frame and an unknown code is
  refused at the silence. Over Modbus TCP the answer carries the transaction id and
  requests that arrive together are served one by one. Non-blocking, one request per
  `lh_mb_server_poll`, result in `lh_mb_server_result_t`, counters in
  `lh_mb_server_counters_t`. Tested in memory (`modbus_server.cpp`, including 5 000 random
  questions from an LH link over RTU and over TCP with bytes arriving in pieces) and against
  pymodbus and a raw misbehaving master over a pseudo-terminal and TCP.
- Server wire bricks in `lh/core/net/modbus.h`: `lh_mb_is_fc_supported`,
  `lh_mb_rtu_request_length` (a request is sized differently from its answer),
  `lh_mb_build_pdu_exception`, `lh_mb_build_pdu_read_answer`, the exception codes
  `LH_MB_EXCEPTION_*`; `lh_mb_rtu_is_crc_valid`, now the one CRC check of a frame.
- `lh_mb_link_get_exception`: the exception code of the last refusal. "Server device busy"
  (ask again) and "illegal data address" (stop asking) were the same `reason` and the code
  was thrown away.
- `lh_mb_link_set_gap_us` (RTU): silence longer than the gap breaks a frame, as the
  specification says; off by default, since a USB serial adapter delivers bytes in bursts.
  `lh_mb_link_get_time_us`, `lh_mb_link_is_broadcast`, `lh_mb_link_try_flush`.
- Modbus emulator bench (`test/emu/modbus/`, `test/src/lh/os/net/modbus_emu.cpp`):
  `run.sh BUILD_DIR` starts socat pseudo-terminal pairs, a pymodbus server (the reference),
  a device that breaks one answer on request (25 faults: bad CRC, other units, late,
  duplicated, truncated, in pieces, lying byte counts, wrong codes and echoes, MBAP
  transaction and protocol faults, a closed connection) and pymodbus plus raw masters for
  the server, then runs the tests against them. Skipped when not started by it.

- `lh_gl_display_backend` (`lh/gl/display/backend.h`): a canvas backend whose context is
  the display. `begin_area` moves the display's strip to the area, `end` presents what was
  drawn, the drawing slots are the software backend's. `lh_gl_display_backend_bind` puts a
  display's canvas on it, so a view with a strip height draws a 240-row panel through a
  48-row buffer strip by strip and every strip reaches the sinks while it is still in the
  buffer. Before, the software backend had no `begin_area` and a stripped view fell back to
  one whole frame. Tested against a whole-frame render pixel for pixel.
- `lh_gl_mask_unpack_4_words` and `lh_gl_pixmap_blend_cover_16_words`: the text path in
  plain integer code. Without SSE2 a glyph's coverages went through a byte buffer and the
  span kernels for every eight pixels; now they are unpacked into a register and blended
  from it. Measured on an STM32F407 (168 MHz, RGB565): text 1 143 670 → 1 051 817 cycles a
  frame without LTO, 614 000 with it. The whole UI test suite passes on a build without SSE2
  (`-DLH_SIMD_HAVE_SSE2=0`), and the words forms match the SSE2 ones on 8 192 random rows.

- `LH_ATTRIBUTE_FAST_DATA` (`lh/core/attribute/fast_data.h`) over
  `LH_COMPILER_ATTRIBUTE_SECTION`, and the build option `LH_LIBRARY_OPTION_FAST_DATA_SECTION`:
  constant tables a hot loop reads by index go to a section the board puts in RAM (empty by
  default: nothing changes on a PC). The AES S-boxes carry it. On an STM32F407 with
  `.data.lh_fast`: SubBytes of a block 140 → 114 cycles.
- Rijndael rounds on words: `lh_crypto_rijndael_xtime_word`,
  `lh_crypto_rijndael_mix_column_word`, `lh_crypto_rijndael_inv_mix_column_word`; xtime has no
  branch; ShiftRows no division per byte; InvMixColumns is a two-doubling step before
  MixColumns instead of sixteen GF(2^8) products a column.
- `lh_crypto_rijndael_rounds` (`lh/core/crypto/rijndael/rounds.h`, force-inline): the rounds
  of one state, called by `lh_crypto_rijndael_cipher` with the literal 16 for AES and with
  the run-time size for the other Rijndael blocks, so every step specialises for AES. On an
  STM32F407 (168 MHz, no AES-NI), one AES-128 block: 8 758 → 4 080 cycles to encrypt,
  13 690 → 4 952 to decrypt, all three changes together. Running the cipher from SRAM was
  measured too and was slower (code and data share the system bus); it was not kept.

### Fixed

- `lh_mb_link_settle` no longer takes an answer of fewer words than were asked for
  (`lh_mb_status_partial`) as an answer. Over RTU, with no request id, the late answer to
  an earlier question of another width (one word to a question for nineteen) passed with a
  good CRC, was stored by its user at the first address of the new question and let the
  next question out at once. It now fails the question like any answer that is not this one:
  over RTU the next question waits for the quiet line, and `lh_mb_bus_is_retryable` is true
  for it, so the bus asks again.

- `lh_mb_plan_reads` never read register 65535 behind another want: the end of a request
  was held in 16 bits, the end of register 65535 is 65536, which is 0 there, so
  `{65530,1}, {65535,1}` became one read of one register at 65530, and
  `lh_mb_count_requests` agreed. Ends are 32 bits now (`lh_mb_reach` returns `lh_u32_t`).
  Found by an application's poller tests.
- `cmake_minimum_required` said 3.12, but the library calls `target_link_options` (3.13)
  and its GoogleTest asks for 3.13: a 3.12 configure failed. It says 3.13 now.

- Modbus RTU link: an answer that came late, or a device's answer sent twice, was taken
  for the answer to the next question asking the same function and width -- with the
  values of the one before (found by the emulator: 30 read back where 6000 was asked).
  `lh_mb_link_send` now throws away what the line delivered before the question
  (`lh_mb_link_try_flush`); Modbus TCP keeps it, the transaction id tells it apart.
- Modbus RTU link: another unit's answer followed at once by ours lost ours (everything
  held was dropped with the other frame); a whole frame with a good CRC is now stepped
  over by its length. An answer from our unit with a bad CRC failed only at the timeout,
  as `short`; it now fails at once as `lh_mb_status_crc`.
- Modbus link: a broadcast write (RTU, unit 0) waited for an answer nobody sends and was
  counted as a failure; it is done once sent, and a broadcast read is not sent.
- `lh_mb_parse_pdu`: an answer with more words than were asked for was accepted as `ok`;
  it is `lh_mb_status_garbage`.

- The rail CPU layer was chosen by `CMAKE_SYSTEM_PROCESSOR` alone, so a board whose
  toolchain file said `arm` got the PC model: interrupts were never masked, `wait for
  interrupt` did not wait, and with LTO the tick clock folded to a constant (0 ms elapsed
  over 100 ms on an STM32F407). CMake now asks the compiler (ACLE `__ARM_ARCH_PROFILE ==
  'M'`) and says which layer it took.
- `lh_gl_pixmap_blend_cover_8` declared its buffer inside the SSE2 branch and used it after:
  every build without SSE2 (any ARM target) failed to compile `ui/pixmap.c`.
- `ui/web/player/page.c` passed a byte buffer as a char string (`-Wpointer-sign`);
  `memory/std.c` had `/*` inside a comment (`-Wcomment`).

### Changed

- Modbus frames pack and read their big- and little-endian words with
  `lh_bit_pack_be16` / `lh_bit_unpack_be16` / `lh_bit_pack_le16` / `lh_bit_unpack_le16`
  instead of shifting by hand. `lh_mb_link_consume` keeps what follows the consumed bytes
  over RTU too.
- The Modbus clock is one type for the link and the server: `lh_mb_link_clock_fn` /
  `lh_mb_link_clock_cb` (`lh/core/net/modbus/link/clock/`) become `lh_mb_clock_fn` /
  `lh_mb_clock_cb` (`lh/core/net/modbus/clock/`); the server no longer borrows the link's.

- The check macros (`lh_runtime_check_fail_here`) take the origin's address with
  `lh_addr_of`; no header writes a bare address-of any more (checked in clang's AST).

- Every variable is declared where it is used (sources and tests, about 1600
  declarations): moved down to the statement that first uses it, joined with its first
  assignment, or put into its `for` header; unused locals are gone. A few functions read
  better for it: `lh_str_ptr_parse_sllong` parses once and derives the value,
  `lh_str_format_float` scopes each tier's numerator and denominator to its branch, and
  `lh_fs_path_get_segment` ends with `lh_str_view_init_empty(out)`. Behaviour is
  unchanged.

### Fixed

- `lh_str_scanf_spec_clear` wrote the whole struct before anything checked `self`; it
  now resets every field through its level-1 setter, so a null `self` dies in the
  first one before any write. `lh_str_ptr_scanf_next` calls it instead of its own copy
  of the wipe. The format benchmarks are unchanged (`BM_str_format_text_*`, Release LTO:
  15.7 / 72 / 109 ns before and after). `spec.c` / `spec.h` are ordered by level, and
  the spec has its own test (`test/src/lh/core/str/scanf/spec.cpp`); the scanf tests
  read the spec through its getters.
- A wake signal or socket pair could fail to open on Windows under load: the loopback
  `connect` waits for a dropped SYN to be resent after 1 s, and every caller passed
  `timeout_ms` 1000 (measured ~1090 ms, `WSAETIMEDOUT`; 12–19 of 48 runs failed with
  eight test processes at once). `LH_OS_SYSTEM_NET_SOCKET_PAIR_TIMEOUT_MS` and
  `LH_OS_WAKE_OPEN_TIMEOUT_MS` (5000 ms, covering two retransmissions) are the timeouts
  to pass; the web host and the tests use them, and 0 of 80 such runs failed after.
- A listening socket can own its address on every platform: `lh_os_net_socket_set_exclusive_addr` / `lh_os_system_net_socket_set_exclusive_addr` set `SO_REUSEADDR` on POSIX (a quick restart over `TIME_WAIT`; a second listener is refused there anyway) and `SO_EXCLUSIVEADDRUSE` on Windows, where `SO_REUSEADDR` lets any other socket bind the same port and take its connections. Use it for listeners instead of `_set_reuse_addr`.
- `lh_os_net_socket_set_exclusive_addr` on a UDP socket no longer opens the port on POSIX: it set `SO_REUSEADDR` there too, and on Linux two datagram sockets that both carry the flag share a port, so another process could bind next to a UDP server and read its datagrams. A datagram socket now gets the flag cleared; a stream listener keeps it for the restart over `TIME_WAIT`.
- The web host's listener (`lh_gl_web_host_try_listen`) uses it: on Windows another process could bind the host's port and take its connections.
- Work around the MSVC x86 internal compiler error C1001 (seen on 14.44.35207 and 14.51.36231) during XP test link-time code generation by compiling the memory standard test translation unit without `/GL`, for any MSVC version so that a newer toolset does not bring it back; the tests and library LTO remain enabled.

### Added

- A request target as a safe relative file path (`lh/core/http/target.h`), moved down
  from Authum's static file host: `lh_http_target_try_decode_path` (drop the query and
  fragment, require a leading `/`, decode `%XX` once — an encoded `/` or NUL never
  becomes one), `lh_http_target_get_path_error` (no empty, hidden or dot components,
  nothing Windows would trim or alias: a trailing `.` or space, `NAME~1`), and
  `lh_http_target_try_copy_path`, the two in turn. Refusals are
  `lh_http_target_error_t` (`lh/core/http/target/error.h`) with
  `lh_http_target_error_get_name` for a log line. `lh_http_is_name_char`
  (`lh/core/http/char.h`): the bytes a published name may hold, the same on every
  platform.
- `lh_char_to_lower` / `lh_char_to_upper` (`lh/core/util/char/case/map.h`): the simple
  case mapping of one `lh_char_t` (0..255) — ASCII inline, 128..255 through
  `lh_char_to_lower_nonascii` / `_upper_nonascii`, whose tables are generated into
  `src/lh/core/util/char/case/map.c` by `tools/gen_char_case_map.py` (it replaces
  `gen_str_case_map.py`, which had drifted from the file it claimed to write). The
  dense tables cover 128..255 only: 128 bytes per direction instead of 256.
  `lh_str_ptr_to_lower` / `_to_upper` are built on them: one SWAR path for ASCII words
  in both table modes (the binary-search mode used to search for ASCII too).
  Measured, `BM_str_ptr_to_lower_45B`, MinGW i686 Release, three alternating A/B rounds:
  LTO 28.6 → 27.6 ns (same within noise), no LTO 45.3 → 29.9 ns.
- `lh_char_is_ascii` (`lh/core/char/ascii.h`): 0..127 as an unsigned byte. Used by the
  case mapping and by `lh_char_fold_case`, which no longer spells out `65U` / `90U` /
  `128U`.
- `lh_str_ptr_copy_cstr(str, str_size, src, src_size)` (`lh/core/util/str/ptr.h`): copy
  up to `str_size - 1` characters and terminate the C string — `lh_str_ptr_copy` plus
  `lh_str_ptr_erase`. It returns the characters copied. It replaces the hand-written
  "cut, copy, write the NUL" in the JS lexer's error message and the web player's page,
  and in Authum's cfg, `authum_cstr_copy`, json, path, sql and the HTTP host.
- `lh_datetime_format_by(self, str, size, separator)`: a date-time with the date's
  separator chosen, as `lh_date_format_by` does for a date (`2026-09-16 09:05:00`);
  `lh_datetime_format` is it with `/`. Authum's `authum_time_format_utc` writes its
  text with it instead of placing every character by hand.
- `lh_os_fail(error)` and `lh_os_fail_lit(code, text)` (`lh/os.h`): store the error in
  the OS-layer slot and yield `lh_bool_false`, so a failing check is one
  `return lh_os_fail_lit(...)`. They replace 14 two-line "set the error, return false"
  sites in `lh/os` and its backends, and the three identical `static` helpers
  `lh_os_mutex_invalid` / `lh_os_thread_invalid` / `lh_os_condition_invalid` (now
  file-local `lh_os_error_t` data passed to `lh_os_fail`).
- `lh_array_t` over a caller's allocator: `lh_array_init_by(self, type_size, allocator)`
  (a memory tree, a sandbox, an arena); growth, sorting scratch and the final free go
  through it, and `lh_array_merge` takes the other block whole only when both arrays
  share one allocator. `lh_array_init` names the runtime allocator;
  `lh_array_get_allocator_mut` reads it. Under it, `_by` forms of the heap-owning memory
  helpers: `lh_memory_bounds_allocated_clear_by` / `_try_resize_by` / `_exchange_by` and
  `lh_memory_typed_allocated_clear_by` / `_try_resize_by` / `_resize_by` /
  `_exchange_by`; the plain forms are these over the runtime allocator.
- The INI parser has a global section: the pairs before the first header are in it
  (their section is empty, `lh_ini_entry_has_section` is false), so a plain
  `key = value` file, a sectioned file and a mix of both all read whole. Whether a
  format uses sections is its reader's business; the parser has no mode for it, and
  `lh_ini_error_no_section` is gone. A lenient reader goes past a bad line by clearing
  the error and calling `lh_ini_parser_next` again (documented and tested).
- A database failure says what kind it is: `lh_sql_error_kind_t` (`usage`,
  `unsupported`, `no_client`, `unreachable`, `denied`, `not_found`, `statement`,
  `other`), read with `lh_sql_db_get_error_kind`, and the backend's own number with
  `lh_sql_db_get_error_code` (`mysql_errno`, SQLite's extended code). Backends set
  them with `lh_sql_db_fail_as` / `_set_error_as`; `lh_os_sql_mysql_get_error_kind`
  and `lh_os_sql_sqlite_get_error_kind` sort the native numbers. `lh_sql_db_fail`
  alone now means kind `other`.
- A cutting format: `lh_str_ptr_format_text_cut_v` writes as much of the result as
  fits and returns how much, `lh_str_ptr_format_cstr_cut_v` keeps the NUL after the
  cut. The engine takes the mode as a flag (`lh_str_ptr_format_text_walk`,
  `_put_field`) and `lh_str_ptr_format_text_get_fit` says how much of a piece fits.
  `lh_os_logger_capture_try_push_v` formats into its record's size with it instead
  of through an allocated string.
- `lh/core/sql/address`: `lh_sql_address_t`, where a database is (backend, file,
  host, user, password, database, port) as owned text, with `_assign`, `_is_equal`
  and a password wiped on `_clear` / `_deinit`.
- `lh_os_sql_address_try_open` (`lh/os/sql/address.h`) opens an `lh_sql_db_t` on
  SQLite or MySQL by an address.
- `lh/os/sql/keep`: `lh_os_sql_keep_t`, the connection a thread keeps between jobs
  (`_try_get_db` uses it again for the same address, reopens for another;
  `_deinit` closes it and calls `mysql_thread_end` when MySQL was used). The piece
  of `lh_os_sql_worker_t` for a thread someone else runs.
- `lh_str_is_equal`: two strings with the same bytes.
- `lh/os/loader/image`: `lh_os_loader_image_has_ext`, `_is_named` and
  `_try_resolve` — a module named by its folder (`qproto`) becomes
  `qproto/qproto.so|.dll`, a file is taken as it is.
- `lh/os/loader/scan`: `lh_os_loader_scan` hands every module image of a folder to a
  callback. `lh/os/loader/list`: `lh_os_loader_list_try_read` reads a module list
  with `;`/`#` comments and `[any]` / `[modules]` / `[<system>]` sections.
- `lh_os_system_get_name` (`lh/os/system/name.h`): `"win32"`, `"linux"`, `"mac"` or
  `"posix"`.
- `lh_os_fs_is_kind`, `lh_os_fs_is_file`, `lh_os_fs_is_dir` (`lh/os/fs/stat.h`);
  `lh_os_fs_dir_create` uses `_is_dir`.
- `lh_os_fs_file_read_all` and `_read_all_by_path` (`lh/os/fs/file.h`) read a file to
  its end into an `lh_str_t`.
- `lh_fs_path_try_get_name`: the last segment of a path.
- `lh/core/net/cidr`: `lh_net_cidr_t`, an IPv4 block (`a.b.c.d/n` or a bare
  address), `lh_net_cidr_try_parse`, `_contains` and `lh_net_cidr_list_contains`.
- `lh/core/http/forwarded`: `lh_http_forwarded_copy_client` walks `X-Forwarded-For`
  right to left past trusted proxies to the client.
- `lh/core/http/limit`: `lh_http_limit_bucket_get_refilled` (a token bucket for a
  byte rate) and `lh_http_limit_peer_t`, a fixed table of client addresses with
  open-connection, per-second and unfinished-request counts
  (`lh_http_limit_peer_try_acquire` reuses the oldest idle peer when full).
- `lh/os/module/hook`: `lh_os_module_hook_t`, a chain of up to 16 handlers that stand
  in a call, beside the event bus. The handler added last runs first; one may stop
  the call (its owner's tag is reported); one that overruns the time budget is
  dropped; handlers go by owner. Never allocates.
- `lh/core/str/template`: `lh_str_template_try_expand` replaces every `{name}` of a
  template with the value a lookup gives (a stray brace or an unknown name fails);
  `lh_str_template_is_name`; `lh_str_template_registry_t` keeps named values with
  their owners (unique names, removal by the owner, by name or all at once) and
  serves as a lookup.
- `lh/core/char/word.h`: `lh_char_is_word` (ASCII letter, digit or `_`).
- `lh/os/logger/capture`: `lh_os_logger_capture_t` holds the lines a thread logs inside
  a capture scope (`_begin` / `_end`, per thread, nesting) in a bounded buffer over
  the caller's storage, each with an opaque target; `_replay` hands them out in order
  with capture suspended, a full buffer drops and counts.
- `lh/core/net/ip`: `lh_net_ip4_is_public` (the RFC 6890 special-purpose table),
  `lh_net_ip4_to_u32` and `lh_net_ip4_init_by_u32` (host order, big-endian octets).
- `lh_timer_start_after`: a first delay apart from the period (0 fires at the next
  handler). The group handler keeps a repeating timer's phase and starts it again
  from now after a missed period (no catch-up burst); a callback may stop or start
  any timer, the next one included, and a one-shot timer may re-arm itself.
- `lh/core/net/authority`: `lh_net_authority_try_split` cuts the host and the port out
  of `host:port`, `[ipv6]:port`, a bare host or a bare IPv6 address.
- `lh/os/debug`: `lh_os_debug_print_line` hands a line to the attached debugger
  (`OutputDebugStringW`, Visual Studio's Output; nothing on POSIX) and
  `lh_os_debug_log` is a logger sink over it.
- `lh/core/str/format/text`: length modifiers `hh h l ll j z t`, `%f` / `%F` and `%p`;
  `lh_str_ptr_format_real_fixed` (`%.Nf`), `lh_str_ptr_format_hex_ullong`, the
  spec's `length` (`lh/core/str/scanf/spec/length.h`). Parsing refuses a length
  modifier instead of writing into a target of another size.

- Handle-relative filesystem access through `lh_os_fs_file_t`: `lh_os_fs_file_try_open_root` / `_open_root` (and their `_cstr` forms) open a directory as a trusted root, `lh_os_fs_file_try_open_read_at` / `_open_read_at` open a regular file below it without following links (dot and parent components, backslashes and colons are refused), and `lh_os_fs_file_set_handle` stores a handle. Authum's HTTP server opens its sources and files with them instead of `lh_os_system_fs_file_open_root` / `_open_read_at`.
- What a program over the portable socket needs without reaching into `lh/os/system/`: `lh_os_net_socket_get_poll(socket, events, entry)` fills a poll entry that watches the socket (the web host and the rail tests used `lh_os_net_socket_poll_init` over `lh_os_net_socket_get_handle`), `lh_os_wake_get_poll(wake, entry)` one that watches a wake signal, `lh_os_net_socket_poll_init_empty(entry)` a slot the poll skips, and `lh_os_net_socket_send_file(socket, file, offset, size)` the file transfer of `lh_os_system_net_socket_send_file` on the socket's handle (Authum's HTTP server sends its files with it).
- Masked memory comparison and search, and access to the executable code span of an already loaded shared image on Windows and POSIX.
- The rail base (`lh/rail/base.h`, `lh_rail_base_t`): what rail needs from a platform, as one table of calls in four groups — the clock (`now`), the lock (`lock_open`, `lock_close`, `lock`, `unlock`), the signal a thread sleeps on (`signal_open`, `signal_close`, `signal_wait`, `signal_wake`) and the thread (`thread_start`, `thread_join`, `sleep`). Each call type states what it promises (`lh/rail/base/<call>/fn.h`); `lh_rail_base_has_clock` / `_has_lock` / `_has_signal` / `_has_thread` say which groups a platform has; `lh_rail_base_wait_forever` is the unbounded wait.
- The rail base slot (`lh/rail/runtime/base.h`: `lh_rail_runtime_base_get` / `_get_mut`), empty until the host fills it, like the core's runtime slots.
- `lh_rail_loop_pass(loop)`: one pass of a loop — fire the due timers, run the step once (`lh_rail_loop_run_step`) — returning the milliseconds until the next pass is due (`lh_rail_loop_get_next_pass_ms`: 0 when a wake or a stop is already there, else the shorter of the period and the nearest timer), LVGL `lv_timer_handler` style. The loop's thread is now nothing but passes and `lh_rail_loop_sleep`; a loop that is never started can be driven the same way by its owner, from `main` on a board without threads (`while (!lh_rail_loop_is_last_step(loop)) lh_rail_loop_sleep(loop, lh_rail_loop_pass(loop));`), and ended with `lh_rail_loop_ask_stop`.
- A critical section as the platform makes one (`lh/core/critical.h`, `lh_critical_t`): two calls, `enter` returning a token and `leave` taking it back, so sections nest and a Cortex-M can restore the PRIMASK it found (`lh/core/critical/enter/fn.h` and `leave/fn.h` state the contract). An empty record does nothing: one thread, no interrupt handler on the data. Its slot is `lh/core/runtime/critical.h` (`lh_runtime_critical_get` / `_get_mut` / `_enter` / `_leave`), empty until the host fills it.
- `LH_LIBRARY_OPTION_ATOMIC` (`COMPILER`, the default, or `CRITICAL`; `lh/core/atomic/option.h`: `LH_ATOMIC_COMPILER` / `LH_ATOMIC_CRITICAL`): with `CRITICAL` every `lh_atomic_uint_*` and `lh_atomic_ptr_*` operation is plain code inside the slot's critical section, for cores without atomic read-modify-write (Cortex-M0, M0+); `lh_atomic_uint_is_lock_free` then answers false. The test runner fills the slot with one process-wide lock in such a build.
- The rail base without an OS (`lh/rail/bare.h`, `lh_rail_bare_get`): one core, interrupts, no threads. The clock counts the board's 1 ms timer interrupt (`lh_rail_bare_tick`, called from SysTick); a critical section masks interrupts and restores the mask it found (`lh_rail_bare_critical_get`, for the core's slot); a lock is such a section; a signal is a flag an interrupt raises, waited for under the mask with WFI so no wake is lost; the thread group is empty and loops run by `lh_rail_loop_pass` from `main`. It stands on the CPU layer `lh/rail/system/cpu.h` (`lh_rail_system_cpu_mask_interrupts` / `_restore_interrupts` / `_wait_for_interrupt`): PRIMASK and WFI on a Cortex-M (`src/lh/rail/system/cortexm/`), a model elsewhere (`lh/rail/system/sim/cpu.h`: one interrupt line a test drives, so the base and its loops run on a PC in simulated time).
- `cmake/toolchain/cortex-m0.cmake`: cross-builds the library for a Cortex-M0 without an OS (arm-none-eabi GCC) with `OS=OFF`, `ATOMIC=CRITICAL`, `REAL=NONE`, `THREAD_LOCAL=OFF` and no position-independent code; the library then needs nothing beyond libgcc and `memcpy` / `memmove` / `memset` / `strlen`.
- CI: a Linux build without the OS and with critical-section atomics (tests run, rail on the bare base over the model), and a Cortex-M0 build-only job that also checks what the library needs from the firmware.
- The field of Curve25519 and Ed25519 (`lh/core/crypto/curve25519/field.h`, `lh_crypto_curve25519_field_t`): GF(2^255 - 19) in ten signed limbs — zero, one, assign, neg, add, sub, constant-time cswap / ccopy, carry, from / to bytes (canonical encoding), mul, mul_small, square, is_odd, constant-time is_equal, invsqrt, invert, and sqrt(-1). Ported from Monocypher 4 (CC0 / BSD-2), its limb bounds and carry chain unchanged; the first step of moving Ed25519 off the vendored `lib/monocypher`.
- Ed25519 scalars modulo the group order L (`lh/core/crypto/ed25519/scalar.h`): `lh_crypto_ed25519_scalar_trim` (RFC 8032 clamping), `_get_bit`, `_is_above_l`, `_remove_l`, `_multiply` (256 x 256 into 512 bits), `_mod_l` (Barrett), `_reduce` (64 bytes to a scalar), `_mul_add` (`a * b + c` mod L), `_get_l`. Ported from Monocypher 4; constant time. `lh_bit_unpack_le32_words` / `lh_bit_pack_le32_words` (`lh/core/bit/endian.h`) read and write a little-endian array of 32-bit words.
- Ed25519 points (`lh/core/crypto/ed25519/point.h`, `lh_crypto_ed25519_point_t`, with `point/cached.h` and `point/precomp.h`): neutral point, encode, decode-as-negation (variable time), cache, add, sub, madd, msub, double, the comb step, constant-time `[s]B` (`lh_crypto_ed25519_point_scalarmult_base`, twin 4-bit signed combs) and its encoding (`_scalarbase`), and the signature check `[8]([S]B - [h]A - R) = 0` (`_check_equation`, sliding windows, variable time; refuses S >= L). The precomputed multiples of B (`lh/core/crypto/ed25519/base.h`) and the sliding window walk (`lh/core/crypto/ed25519/slide.h`) are bricks of their own. Ported from Monocypher 4; the tables are copied from it by script.
- `lh_crypto_is_equal(a, b, size)` (`lh/core/crypto/is_equal.h`): compares secrets in constant time.
- `lh_bit_unpack_le24` (`lh/core/bit/endian.h`): three little-endian bytes, for a 24-bit field where a 32-bit read would run past the end.
- The OS rail base (`lh/os/rail/base.h`: `lh_os_rail_base_get` and its twelve calls) over the monotonic tick, `lh_os_mutex_t`, `lh_os_condition_t` and `lh_os_thread_t`.

### Changed

- A pointer is never used as a truth value: `!p`, `if (p)`, `p && …` on a pointer are
  `lh_ptr_is_null(p)` / `lh_ptr_is_set(p)` (40 sites, found by type in clang's AST), and
  `lh_return_ifn(p, …)` is `lh_return_if(lh_ptr_is_null(p), …)` (7). `!x` stays for
  flags.
- No C-style casts left in portable LH: 266 `(T)x` became `lh_cast_static(T, x)` — 224
  in `crypto/curve25519/field.c`, the rest in `ed25519`, `ui`, `http`, `str/parse/hex.c`.
  In C the macro is `((T)(x))`, so the code is the same; the crypto test vectors pass.
  `(void)x` stays the discard idiom (`lh/core/compiler/attribute/unused.h`). The memory
  kernel uses `lh_math_abs` / `lh_memory_set` in `ui/shadow/shape.c` instead of a
  conditional difference and a zero-fill loop.
- **No `static` functions left in LH.** The memory kernel's tiers
  (`memory/std/words.h`, `x86/cpuid.h`, `x86/sse2.h`, `x86/avx2.h`, the dispatchers in
  `memory/std.c`), the AES-NI path of `crypto/rijndael.c`, and the POSIX / Windows
  thread backends and the X11 loaders now have external linkage; `static` is left on
  file-local data only (the chosen SIMD tier, the dispatch pointers, tables). The
  kernel is still one translation unit. Measured with `bench/` (`BM_memory_std_*`,
  1 B – 16 MiB, MinGW i686 Release, LTO FAT and OFF, median of 9, both orders A/B and
  B/A): no change beyond the noise — the first A/B order showed `move` +5…+20%, the
  reversed order −0.8% on the same cases, so the difference was the run order, not
  the code. `bench/src/lh/core/memory/std.cpp` now covers copies and fills of 1, 4,
  8, 16 and 32 bytes.
- Writing a C string's terminator goes through `lh_str_ptr_erase` / `lh_str_ptr_clear`
  instead of `str[n] = nul` (the trims in `util/str/ptr.c`, `str/format/text.c`,
  `str/format/hex.c`, `ui/label.c`). `runtime/check.c` keeps its own: it sits below
  `util/str/ptr`, whose bricks check through it.
- **Breaking:** `lh_os_module_event_entry_try_create` / `_create` take the name as an
  `lh_str_view_t` instead of `(const lh_char_t *name, lh_usize_t length)`. The name
  need not be NUL-terminated any more: the entry copies it with
  `lh_str_ptr_copy_cstr`. `entry.h` includes `lh/core/str/view.h`.
- LH uses its own bricks where it open-coded them: `a < b ? a : b` is `lh_math_min` /
  `lh_math_max` in `crypto/rijndael.c`, `crypto/sha.c`, `memory/std/x86/cpuid.h`,
  `net/modbus.c`, `os/window.c`, `ui/blur.c`, `ui/shadow.c`, `ui/shadow/shape.c` and
  `ui/web/host.c`; the merge sort's buffer swap is `lh_swap`; the JS lexer terminates
  with `lh_char_map_nul`, not `'\0'`.
- `lh_os_net_socket_send_file` takes a borrowed `lh_os_fs_file_t` instead of a system file handle; socket clients can transfer files without reaching into the system backend.
- The socket type moved to the core, where data lives: `lh/os/system/net/socket/type.h` is `lh/core/net/socket/type.h`, and `lh_os_system_net_socket_type_t` / `_tcp` / `_udp` are `lh_net_socket_type_t` / `lh_net_socket_type_tcp` / `lh_net_socket_type_udp`. It is a constant of LH, not a call of the platform; `lh_os_net_socket_open` and the backends take it as before. Callers rename; the values are unchanged.
- The execution part is renamed `lh/exec` → `lh/rail`: headers `include/lh/rail/`, sources `src/lh/rail/`, functions and types `lh_exec_*` → `lh_rail_*`, macros `LH_EXEC_*` → `LH_RAIL_*`, the test executable `lh_test_exec` → `lh_test_rail`. Behaviour is unchanged; callers rename their includes and names.
- `lh_rail_thread_t` and `lh_rail_loop_t` run on the rail base instead of calling `lh/os` directly, and build without `LH_LIBRARY_OPTION_OS`; `lh/rail/loop.h` no longer requires it. Their records hold base handles: `lh_rail_thread_get_mutex_mut` / `_get_wake_mut` / `_get_end_mut` / `_get_thread_mut` become `lh_rail_thread_get_lock` / `_get_wake` / `_get_end` / `_get_thread` with setters (`lh_ptr`), `lh_rail_thread_broadcast` takes a signal handle, and `lh_rail_thread_wait` is new; `lh_rail_loop_get_thread_mut` / `_get_mutex_mut` / `_get_condition_mut` become `lh_rail_loop_get_thread` / `_get_lock` / `_get_signal` with setters, plus `lh_rail_loop_lock` / `_unlock` / `_signal`. **A host must now fill the rail base slot** before it starts a rail thread or loop (on the OS: `lh_rail_base_assign(lh_rail_runtime_base_get_mut(), lh_os_rail_base_get())`); with the slot empty `lh_rail_thread_try_start`, `lh_rail_loop_try_create` and `lh_rail_loop_try_start` refuse. This also covers what is built on the loop: the logger queue, the SQL worker and the web host. The test runner fills it.
- `lh_crypto_ed25519_key_pair` / `_sign` / `_check` run on LH's own bricks — SHA-512 (`lh/core/crypto/sha.h`), scalars modulo L, curve points and the curve25519 field — instead of the vendored Monocypher; `lh_crypto_ed25519_hash_reduce` (SHA-512 of three parts, reduced modulo L) is the new step they share. Keys, signatures and check results are bit for bit Monocypher's: a differential test compares them while the vendored copy is still in the tree, and the RFC 8032 vectors still pass. The header no longer says the `crypto_*` symbols come with lh.
- The vendored Monocypher (`lib/monocypher`) is gone: nothing in lh uses it after the port, and lh no longer carries the `crypto_*` symbols. A program that called Monocypher through lh links its own copy. `licenses/Monocypher.txt` stays for the ported code.
- SQLite moved from `lib/sqlite` to beside its driver, `src/lh/os/sql/sqlite/third_party/` (still the 3.46.1 amalgamation, built as before); `lib/` is gone.
- `lh_spsc_create` no longer refuses when the counters are not lock-free: built on the critical section (`LH_ATOMIC_CRITICAL`) each counter access is a short section, which on a single core masks interrupts, so a handler still pushes without waiting. `lh_spsc_is_lock_free` stays as a query.
- `lh/rail/loop.h` no longer brings `lh/os/thread.h` and `lh/os/condition.h` in: `lh/os/logger/queue.h` includes `lh/os/condition.h` itself.
- **`lh/os/system/megadrive`: the map backend — a rectangle of one colour is a cell of the plane's map** (`lh_os_system_megadrive_draw_map_t`, `src/lh/os/system/megadrive/draw/map.h`). The Mega Drive has no frame buffer: the picture is a map of cells, each naming a tile in VRAM. The new backend gives the cells a rectangle covers the index of the colour's solid tile and sends the map (4096 bytes for a 64 by 32 plane) to VRAM by DMA in one vertical blank, where the pixel backend sends 35 KB of tiles in five. It fills LH's backend contract, so the machine plays a list into it as into any other backend. What it cannot do, it says: a rectangle off the cell grid is rounded out to whole cells, a cell holds one colour, and nothing is cleared — the map is the screen, so what a frame does not paint keeps what was there. Two bricks come with it: `lh_os_system_megadrive_tileset_t` (`src/lh/os/system/megadrive/tileset.h`) — the solid tile of every colour of a line of CRAM and the tile index each of them has — and `lh_os_system_megadrive_upload_t` (`src/lh/os/system/megadrive/upload.h`), an upload to VRAM by DMA in vertical blank with the budget of a blank (7168 bytes in H40, NTSC) and the bytes used in it. **Breaking:** the pixel backend's `lh_os_system_megadrive_draw_get_budget` / `_set_budget` / `_get_used` / `_set_used` / `_reserve` / `_send` are gone — the budget and the bytes used now live in the upload (`lh_os_system_megadrive_draw_get_upload` / `_get_upload_mut`), which both backends use. Tests in `lh_test_megadrive`; the bench `bench/megadrive/compare.c` plays one list into both backends and compares the pictures. **Measured in BlastEm 1.0.0** (H40, NTSC, a 320 x 224 piece): a full frame takes 17 frames in the pixel backend and 5 in the map backend, a changed label 2 in both; where the rectangles are on the 8-pixel grid the two pictures are the same cell for cell (0 of 1120 cells differ), and on the cards scene, whose edges are off the grid, they differ in 462 cells — the cells an edge crosses. A cartridge now has a C runtime of its own (`cmake/platform/megadrive/memory.c`): a freestanding build has no libc, and the compiler asks for `memcpy`, `memmove`, `memset` and `memcmp` by their standard names; they delegate to lh's own memory kernels.

## [0.4.0] - 2026-11-05

### Added

- `lh/os/sql/worker.h` (`lh_os_sql_worker_t`): asynchronous SQL as a
  composition — an `lh_exec_thread_t` whose thread context holds one
  `lh_sql_db_t`. The caller's connect call opens it once on the worker's
  thread (driver and address are its choice), every task's `work` gets the
  worker as `local` (`lh_os_sql_worker_from_local`, `_get_db_mut`) and may
  reopen a lost connection (`_try_ensure_open`); after the last task the
  connection closes and the caller's release call runs on the same thread
  (`mysql_thread_end`).

- The web host serves many connections at once on an `lh_exec_loop_t`:
  `lh_gl_web_host_t` (`lh_gl_web_host_try_create` / `_try_start` /
  `_try_stop` / `_destroy`, with its loop `_step`, `_wait` and `_wake`), one
  poll of the listener, the wake signal, the websocket clients and the HTTP
  connections. New bricks it is built from: `lh/gl/web/host/conn.h` (one
  connection, step by step: head, buffered body or stream), `host/pipe.h` (a
  streaming body between steps), `host/gate.h` (a socket reader that receives
  once per readiness), `host/tap.h` (a reader that remembers its last result),
  `host/finish.h` (`lh_gl_web_host_finish_stream`: commit or abort, once),
  `host/capacity.h` (the host's sizes, moved out of `host.h`; adds
  `LH_GL_WEB_HOST_HEADER_MAX` and `LH_GL_WEB_HOST_CONN_MAX`), and
  `lh_gl_web_host_try_complete_body` (is a buffered body complete, never
  reads). A slow client no longer holds the other connections or the
  websocket clients.
- `lh_os_net_socket_poll_t` has level-1 accessors (`_get_handle`, `_set_ready`,
  ...), `_init`, `_add_ready` and `_is_readable`; both backends use them.

- A bounded end for `lh_exec_loop_t`: `lh_exec_loop_try_stop(loop, timeout_ms)`
  asks for the last step and waits at most that long; when a step is stuck in
  a call, `lh_exec_loop_try_abandon(loop, release, user)` gives the thread up —
  it runs `release` on its own thread when it ends — and
  `lh_exec_loop_try_reap` frees the loop afterwards without ever waiting for
  work. Who frees what is settled by one compare-exchange
  (`lh/exec/loop/state.h`). Authum's HTTP server stops through it instead of
  its own copy.

- `lh/exec/`, the execution part (`docs/design/execution.md`), begins with
  two bricks. `lh/exec/task.h` (`lh_exec_task_t`): one piece of work with its
  `work`, `complete` and `destroy` calls, the pointer they receive and an
  atomic queue link; the record is the caller's, `lh/exec` allocates nothing
  per task. `lh/exec/queue.h` (`lh_exec_queue_t`): an intrusive
  multi-producer / single-consumer queue of tasks (Vyukov, with a stub task):
  `lh_exec_queue_push` from any thread, wait-free; `lh_exec_queue_try_pop`
  from one consumer. Built on `lh/core/atomic/ptr.h` only.
- `lh/exec/mailbox.h` (`lh_exec_mailbox_t`): the owner's bounded box of
  finished tasks. `_try_reserve` takes a place from any thread and refuses when
  full (exact under contention), `_post` hands a finished task over, and
  `_dispatch` (`_try_take` + `_deliver`) runs `complete` then `destroy` on the
  owner's thread and gives the places back. `lh_exec_task_t` gained the
  `mailbox` it is delivered by.
- `lh/exec/executor.h` (`lh_exec_executor_t`): one interface for every kind of
  executor, a call (`accept_cb`) and its state. `lh_exec_executor_try_submit`
  takes a mailbox place, then hands the task over, and gives the place back on
  refusal; `lh_exec_executor_submit` is the checked form
  (`lh_runtime_error_code_not_accepted`, new).
- `lh/exec/inline.h`: the inline executor — `work` at once on the submitter,
  `complete` at dispatch, as on a threaded executor.
  `lh_exec_inline_get_executor()` returns its one shared record.
- `lh/exec/context.h` (`lh_exec_context_t`): state that lives as long as an
  executor's thread — `open` returns the `local` every `work` receives, `close`
  gets it back, both on that thread.
- `lh/exec/thread.h` (`lh_exec_thread_t`): the thread executor — one OS thread,
  tasks in acceptance order, a context of its own. `_try_start` fills a
  caller-owned record; `_try_stop` (`lh/exec/stop/kind.h`: drain or cancel)
  waits a bounded time for the end; `_destroy` joins. Cancelled tasks are
  marked (`lh_exec_task_is_cancelled`) and still posted, so their `destroy`
  runs on the owner's thread at dispatch.
- `lh_atomic_uint_fetch_sub_acq_rel` and
  `lh_atomic_uint_try_compare_exchange_acq_rel`; the mailbox's place count is
  built on them.
- `lh_atomic_ptr_set_relaxed` and `lh_atomic_ptr_exchange_acq_rel`: a store
  for a pointer no other thread can reach yet, and an exchange that returns the
  old value; the queue's `push` is built on them.

- `lh/atomic/ptr.h` (`lh_atomic_ptr_t`): one pointer published between
  threads, `lh_atomic_ptr_get_acquire` / `_set_release`, with a static
  initializer. Built on the compiler's atomic operations on an ordinary field
  (GCC/Clang `__atomic`, MSVC `_Interlocked`), so the struct is the same in C
  and C++; a pointer that is not lock-free fails the build.
- `lh/atomic/uint.h` (`lh_atomic_uint_t`) and `lh/atomic/bool.h`
  (`lh_atomic_bool_t`): a counter and a flag shared between threads, with
  `_get_relaxed` / `_get_acquire`, `_set_relaxed` / `_set_release`,
  `_fetch_add_relaxed` / `_acq_rel` and `_exchange_acq_rel`. The counter is
  built on the compiler's atomic operations, as `lh_atomic_ptr_t` is; the flag
  is a composition over the counter. `lh_spsc_t`, `lh_os_loop_t` and
  `lh_os_logger_queue_t` use them instead of `<stdatomic.h>`, which no LH
  source includes any more.
- `lh/runtime/terminate/handler.h` and `lh/runtime/check/handler.h`: the
  terminate and failed-check handlers as a call plus context, with getters,
  setters, `_init`, `_assign`, `_call` and static initializers.
- Allocation-free incremental DEFLATE and gzip readers with a bounded 32 KiB
  history, fragmented input, concatenated members, CRC and size validation.
  Web host streaming routes accept gzip content coding or gzip then chunked
  transfer coding, with independent encoded, decoded, and metadata limits.
  Buffered routes decode gzip content and gzip transfer coding within their
  existing capacity. Unsupported content coding receives 415. The host exposes
  its caller-owned fixed gzip workspace, encoded-content limit, and separate
  streaming decoder phase operations.

- Allocation-free DEFLATE and gzip encoding. A caller-owned hash-chain matcher
  (`lh/compress/deflate/matcher.h`) finds back-references through
  `lh_memory_std_compare` within the 32 KiB window, bounded by a chain limit.
  Separate bricks write bits, canonical codes, symbols, length/distance pairs
  and stored blocks. The stream encoder works block by block: a caller-owned
  `lh_compress_deflate_encoder_t` (`lh/compress/deflate/encoder.h`) bundles the
  matcher with a token buffer (`lh/compress/deflate/tokens.h`, 16384
  literals/matches); `lh_compress_deflate_try_collect` fills one block of at
  most 65535 bytes, `lh_compress_deflate_count_symbols` counts it,
  `lh_compress_deflate_get_codes_cost` and `lh_compress_deflate_get_stored_cost`
  price it, and `lh_compress_deflate_try_put_block` writes the cheaper of fixed
  Huffman and stored through `lh_compress_deflate_try_put_tokens`. Each block is
  matched once and written once, and mixed input keeps its compressible parts
  compressed. `lh_compress_deflate_try_bound` (input plus 5 bytes per started
  16384) sizes the output, built with `lh_compress_deflate_get_block_count` and
  `lh_compress_deflate_try_blocks_bound`, which the stored bound now uses too.
  `lh_compress_deflate_fill_fixed_lengths` and named symbol constants
  (`LH_COMPRESS_DEFLATE_END_OF_BLOCK`, `_LITERAL_SYMBOLS`, ...) replace the
  literals in the decoder as well. Gzip gains a minimal header writer, a
  trailer writer, a size bound and a member encoder.
  `lh_bit_reverse_u32` mirrors the low bits of a word. DEFLATE length and
  distance tables, the fixed code lengths, the window size and the gzip format
  bytes are public bricks that the decoders now use too.
  `lh_compress_deflate_matcher_can_improve` rejects a chain candidate by the one
  byte after the best length before the `lh_memory_std_compare` call, and the
  search stops once a match reaches the input end. `lh_memory_std_compare`
  itself was measured and is not the cost (1.4 ns for an early mismatch); the
  search spent its time comparing every one of 32 candidates sharing a prefix.
  `lh_compress_deflate_try_put_bits` places the bits with one shifted mask
  instead of dividing per byte. Output is byte-identical; `bench/` on an
  i7-3770K (-O3, 1 MiB, chain limit 32): markup 66 -> 107 MiB/s, random
  32 -> 45 MiB/s, zeros ~480 MiB/s unchanged. A 16-bit link table was also
  tried and dropped: it did not speed up the search and slowed inserts.
  `lh_compress_deflate_get_length_index` and `_get_distance_code` compute the
  index from the top set bit (`lh_bit_scan_reverse_u32`) instead of scanning the
  tables backwards, as every match now asks for both twice (count, then write).
  With block-wise pricing, same machine: markup 107 -> 125 MiB/s, random 1 MiB
  45 -> 50 MiB/s and 4 KiB 76 -> 143 MiB/s (no more encoding the block twice),
  zeros ~500 MiB/s; ratios unchanged but for zeros (0.630% -> 0.634%: a block
  boundary every 64 KiB).

- Incremental gzip member-header parsing with bounded metadata and header CRC
  validation; gzip trailers can also validate an incrementally accumulated CRC.

- Bounded raw DEFLATE decoding for stored, fixed, and dynamic Huffman blocks,
  plus gzip member decoding with CRC and size validation. Stored-block decoding
  is also exposed as a separately usable operation; gzip header and trailer
  validation can be used separately. Fixed and dynamic Huffman tables can be
  built independently, including retry after an incomplete dynamic header.
  Separate checked operations decode complete length/distance pairs and expand
  overlapping back-references.

- Reflected CRC kernels and incremental gzip CRC-32; Modbus uses the shared kernel.

- An LH reader operation drains a stream into caller-provided scratch.
- Streaming route callbacks now stage changes and provide commit and abort
  callbacks; the host validates the remaining framed body before committing.
  This changes the streaming route initializer and handler signature.

- Incremental HTTP chunk decoder and framed body reader, deadline-bounded socket
  reader, and streaming web routes with separate decoded-body, chunk-metadata
  and request-time limits. Known oversized request bodies receive HTTP 413.

- HTTP Expect field parsing and web-host 100 Continue / 417 responses before
  reading a request body, including clients that wait for the interim reply.

- HTTP chunked request framing and in-place decoding with validated, discarded
  trailers; the web host accepts one chunked coding without Content-Length.

- Named HTTP field names and common values, and web-host operations for sending
  caller-supplied structured responses and headers.
- Fallible web-host reply forms; checked replies now report failures through
  runtime checks instead of silently discarding them.

- `lh_web_xml_entity_t` and its field accessors expose the data shared
  by XML and HTML node operations without adding a second object.

- JavaScript lexer cursor accessors expose its borrowed text and position.

- HTTP request query field lookup, shared by the web host.

- ASCII JavaScript identifier-name predicates shared by the lexer and web
  serializer; available without enabling the JavaScript engine.

- XML as a tree (`lh/web/xml.h`, `lh/web/xml/`, `lh_web_xml_*`):
  `lh_web_xml_node_t` (document, element, empty element, text, raw, comment,
  CDATA, processing instruction, doctype; `lh_web_xml_kind_t`) owns its
  children and its `lh_web_xml_attr_t` attributes through `lh_list` and the
  runtime allocator. `lh/web/xml/name.h` and `char.h` hold the name and
  character rules, `comment.h` the comment rule, `entity.h` the five
  predefined entities, `escape.h` escapes text and attribute values (attribute
  TAB, LF and CR become character references, text CR becomes `&#13;`, so a
  read gives back the same characters). `lh_web_xml_writer_t` writes a tree
  (`try_write` and the checked `write`) in one of two dialects
  (`lh_web_xml_dialect_t`): XML, or HTML (`>` ends an empty element, bare
  attributes, `<!doctype ...>`, no CDATA or processing instructions).
  `lh_web_xml_reader_t` reads a document of one root element into a tree
  (references resolved, line ends and attribute whitespace normalized, nesting
  bounded by `LH_WEB_XML_READER_DEPTH_MAX`) and reports the first error as an
  `lh_web_xml_error_t` with its position.

- HTML on top of XML (`lh/web/html.h`): `lh_web_html_void_is_name` and
  `lh_web_html_rawtext_is_name` name the void and raw-text (`script`, `style`)
  elements, and `lh_web_html_reader_t` reads well-formed HTML into the same
  tree through the XML reader's steps: void elements without an end tag, bare
  and unquoted attributes, raw-text bodies, tag names in any case, any number
  of top-level nodes. No implied tags and only XML's five named references.

- `lh_str_cursor_t` (`lh/str/cursor.h`): a position over a borrowed text with
  peek, advance, word match and search (optionally ignoring case), and
  character, word and whitespace skips; the readers step through text with it.

- `lh_str_view_find_in` gives the index of the first view in a list equal to a
  view, optionally ignoring case.

- JavaScript as a tree (`lh/web/js/node.h`, `kind.h`, `op.h`, `precedence.h`,
  `writer.h`): `lh_web_js_node_t` holds one expression or statement (ESTree
  shapes: functions, `var`, `if`, `for`, `return`, `switch`, `try`, calls,
  members, operators, literals) and owns its children; operators are
  `lh_web_js_op_t` values, not text. `lh_web_js_writer_t` writes a tree,
  validating names, numbers and regular expressions, escaping strings and
  placing parentheses only where precedence or tokenization needs them
  (`try_write` and the checked `write`). Built without
  `LH_LIBRARY_OPTION_JS`.

- `LH_GL_WEB_HOST_REQUEST_CAPACITY` sets the host request buffer at LH build time.

- HTTP request framing helpers reject ambiguous lengths and unsupported transfer encodings.
- HTTP response status-line, field and head formatters with fallible and
  checked forms; `lh_http_header_set` stores both borrowed field views.
- `LH_STR_FORMAT_ULLONG_DIGITS_MAX` bounds a decimal unsigned-long-long buffer.
- Named HTTP status codes, status predicates and borrowed reason phrases.
- Named HTTP methods, their wire names and parsed-request method matching.

- `lh_http_request_get_path` returns the borrowed target before its query.

- `lh_gl_web_host_try_read_request` and its checked form read a complete HTTP
  request, including its Content-Length body, from fragmented socket input within a time limit.

- `lh_http_header_find` finds a field by its ASCII case-insensitive name.

- `lh_str_ptr_format_hex_bytes` (`lh/str/format/hex.h`): a byte span as
  hexadecimal text, two characters per byte, cut at a byte boundary when the
  room is too small.
- `lh_str_ptr_parse_hex_bytes` (`lh/str/parse/hex.h`): hexadecimal text into a
  byte span, upper and lower case accepted, the caller's bytes left alone when
  the text does not hold.

### Changed

- Web host, streaming routes: the handler is called again each time more of
  the body has arrived, and reads until `LH_IO_PENDING` (return true), 0 or an
  error — not once with a blocking reader. A handler written for one call that
  treats `LH_IO_PENDING` as a failure must return true for it instead.
- `lh_gl_web_host_accept_all` and `lh_gl_web_host_wait` take the host record
  (the latter is the loop's wait); `lh_gl_web_host_run` runs the host's loop on
  the calling thread. `lh_gl_web_host_try_serve_stream` and
  `lh_gl_web_host_handle_request_is_upgraded` keep their signatures and drive
  one socket with the step-by-step pieces.

- **Breaking: the data bricks moved under `lh/core/`.** Every part of
  `include/lh/` that stands on its own — needs no operating system, no window,
  no thread — now lives in `include/lh/core/` (sources in `src/lh/core/`,
  tests in `test/src/lh/core/`): `<lh/array.h>` is `<lh/core/array.h>`,
  `<lh/str/view.h>` is `<lh/core/str/view.h>`, and so on. Names
  do not change: the core is transparent (`lh_array_*` stays `lh_array_*`).
  `lh/spsc.h` is `lh/core/spsc.h` too (59 parts). `lh/os/`, `lh/gl/`,
  `lh/lh.h` and the generated `lh/config.h` stay where they were; `lh/sql/` is
  split (next entry). Migration: rewrite the include paths;
  the move script maps every old path to its new one.
- **Breaking: `lh/sql` is split between the core and the world.** What a
  database, a driver and a statement are — `lh_sql_db_t`, `lh_sql_driver_t`,
  `lh_sql_stmt_t`, `lh_sql_step_t` and the MySQL placeholder substitution
  (`lh_sql_mysql_query_*`) — is in `lh/core/sql/` and keeps its names. The
  drivers that reach a real database are in `lh/os/sql/` and carry the part's
  name: `lh_sql_mysql_*` (api, conn, prepared, the driver) is now
  `lh_os_sql_mysql_*`, `lh_sql_sqlite_*` is `lh_os_sql_sqlite_*`, the
  `LH_SQL_MYSQL_*` / `LH_SQL_SQLITE_*` macros are `LH_OS_SQL_*`, and the openers
  belong to their driver: `lh_sql_db_open_sqlite` is `lh_os_sql_sqlite_open`,
  `lh_sql_db_open_mysql` / `_with` are `lh_os_sql_mysql_open` / `_open_with`.
  The build conditions are unchanged (MySQL with the OS layer, SQLite with
  `LH_LIBRARY_OPTION_SQL_SQLITE`).

- `LH_LIBRARY_OPTION_GL` is now `OFF` by default, in CMake and in
  `lh/library/fallback.h`: most users want the bricks, not the widget toolkit.
  Projects that use `lh/gl` (canvas, entity tree, web host) set it `ON`. The
  window's screen (`os/render/backend/gdi.c`) is built only with both the UI
  and `LH_LIBRARY_OPTION_OS_WINDOW`; before, the default window option with the
  UI off failed to compile it. Every option set below builds and passes its
  tests on Windows: default, UI, UI + FPU, FPU, OS off, UI without a window,
  no Roboto, JS + SQLite, REAL=FLOAT, UI with OS off, thread-local off, and a
  minimal OS-off / REAL=NONE / no-thread-local build; the default set on Linux
  too. The library alone with OS off (with and without UI) references no C
  library function; the UI build only gets `memcpy` that GCC itself emits for
  large struct copies, which every GCC target must provide.
- The `lh_bench` target builds again: the HTML/JS escaping benchmark, left on
  the removed `lh/gl/web` string DSL, now measures `lh/web/xml/escape.h` and
  `lh/web/js/writer.h` (`bench/src/lh/web/escape.cpp`).
- **Breaking: every runtime slot is one object with one shape.** Allocator,
  writer, reader, logger, terminate and check are each a single object for the
  whole program (no longer thread-local), read with `lh_runtime_<slot>_get()`
  and filled or changed through `lh_runtime_<slot>_get_mut()`. The host fills
  them before the first use and before it starts other threads, so every
  thread — the host's and the ones LH starts (logger queue, worker, loop) —
  uses the same object. Before, each thread had its own copy that started from
  the compile-time default, so with the C library options off a host could not
  reach LH's own threads: the logger queue's thread found no allocator and
  spun in terminate. Migration:
  - `lh_runtime_allocator()`, `lh_runtime_writer()`, `lh_runtime_reader()`,
    `lh_runtime_logger()`, `lh_runtime_stream()` are now `..._get_mut()`;
  - `lh_runtime_allocator_init(a, d)`, `lh_runtime_writer_init(w, c)` and
    `lh_runtime_reader_init(r, c)` are gone: use the type's own `_init` on
    `..._get_mut()`;
  - the terminate and check handlers are objects with a context, like a writer:
    `lh_runtime_terminate_handler_t` (`lh_runtime_terminate_fn` now takes
    `lh_self_ptr self`) and `lh_runtime_check_handler_t`
    (`lh_runtime_check_fail_fn` now takes `self` first);
    `lh_runtime_terminate_set` / `_get` and `lh_runtime_check_set` / `_get`
    with a bare function pointer are gone.
- **Breaking: the core uses no C library and has no defaults.** Every runtime
  slot starts empty; the host installs what lh needs before its first use, as
  the README section "What the host must install before using lh" spells out.
  Gone: `LH_LIBRARY_OPTION_MEMORY_ALLOCATOR_USE_STDLIB`,
  `LH_LIBRARY_OPTION_RUNTIME_TERMINATE_USE_STDLIB`,
  `LH_LIBRARY_OPTION_RUNTIME_LOGGER_USE_STDLIB`,
  `LH_LIBRARY_OPTION_RUNTIME_IO_USE_STDLIB` and
  `LH_LIBRARY_OPTION_MEMORY_ALLOCATOR_DEFAULT_ALLOC` / `_DEALLOC` / `_REALLOC` /
  `_HAS_REALLOC` / `_INCLUDE`, with `lh_runtime_allocator_default_alloc` /
  `_dealloc` / `_realloc`, `lh_runtime_writer_stdout`, `lh_runtime_reader_stdin`
  and `lh_runtime_logger_stderr`. Migration: a hosted program wraps `malloc` /
  `free`, `abort` and, if it logs, `stderr` in the slot callbacks and publishes
  them through `lh_runtime_<slot>_get_mut()` first thing in `main` — without an
  allocator the first allocation fails its check. An empty terminate handler,
  or one that returns, now ends in `lh_compiler_trap()` instead of spinning,
  and the default failed-check report (`lh_runtime_check_fail_default`) goes to
  the runtime logger at critical level instead of `stderr`. The test runner
  (`test/src/main.cpp`), the benchmark runner (`bench/src/main.cpp`, now its
  own `main`) and the example install their own; death tests no longer depend
  on an option. `liblh.a` references no C library allocation or I/O function,
  with the OS layer as well.
- **Breaking (backend API):** the native thread, mutex and condition backends
  (`lh/os/system/concurrency.h`) allocate nothing. `lh_os_system_thread_start`,
  `lh_os_system_mutex_open` and `lh_os_system_condition_open` take
  zero-filled caller storage of `lh_os_system_thread_get_size()` /
  `_mutex_get_size()` / `_condition_get_size()` bytes, and `_join` / `_close`
  no longer free it. `lh_os_thread_t`, `lh_os_mutex_t` and
  `lh_os_condition_t` take that storage from the runtime allocator and keep a
  copy of it (`lh_os_<type>_get_allocator` / `_get_allocator_mut`), so the
  storage goes back to the heap it came from; with no memory, start / open
  fails with `lh_os_error_code_out_of_memory`. Before, both backends called
  `calloc` / `malloc` / `free` themselves, past the host's allocator.

- The JavaScript lexer and JSON headers moved under `lh/web/`: `<lh/js.h>`,
  `<lh/js/*>`, `<lh/json.h>` and `<lh/json/*>` are now `<lh/web/js.h>`,
  `<lh/web/js/*>`, `<lh/web/json.h>` and `<lh/web/json/*>`; sources and tests
  moved to `src/lh/web/` and `test/src/lh/web/`. Names follow the path:
  `lh_js_*` / `LH_JS_*` are now `lh_web_js_*` / `LH_WEB_JS_*` and `lh_json_*` /
  `LH_JSON_*` are now `lh_web_json_*` / `LH_WEB_JSON_*`.

- JavaScript object keys are treated as names rather than JavaScript source;
  ASCII identifier names are emitted directly, while other names use escaped
  ES2015 computed properties. `__proto__` is an ordinary own property. JavaScript
  string literals also escape `<` for safe embedding in an HTML script element.
  On Windows GCC 16.1 Release/LTO, a two-field object measured 132 ns with
  computed keys and 90 ns with ASCII name checks (paired medians).

- Web route callbacks receive a borrowed view of the complete request body.

- The web player page (`lh/gl/web/player/page.h`) is built as an XML tree
  (one document: the doctype and `<html>`, written in the HTML dialect) and a
  JavaScript tree and written by their writers; no part of it is held as
  code text. Every top-level script statement is its own public brick
  (`lh_gl_web_player_page_create_rgba` ... `_create_start`), composed by
  `lh_gl_web_player_page_create_script` and written by
  `lh_gl_web_player_page_try_write` / `_write`; `lh_gl_web_player_page_build`
  keeps its contract and the player still builds the page once at start. The
  served script is the same program with the redundant parentheses gone (8952
  bytes instead of 9194). `lh_gl_web_page_emit_key_table` is replaced by
  `lh_gl_web_player_page_create_key_table` (an object expression) with
  `lh_gl_web_player_page_get_key_name` and `_is_modifier`.

- JavaScript literal serialization writes ordinary spans through the existing
  string-set search instead of appending one byte at a time. On Windows GCC
  16.1 Release/LTO, 64 ASCII bytes measured 480 ns before and 95 ns after;
  with an escape every eight bytes they measured 450 ns and 256 ns (paired medians).

### Fixed

- Web buffer writes reject overflowing lengths without changing stored bytes.
  After checking capacity, they call the existing memory kernel directly rather
  than clamping the same length twice. On Windows GCC 16.1 Release/LTO, 32
  one-byte appends measured 137 ns before and 123 ns after; building the player
  page measured 18.63 and 18.04 microseconds respectively (paired medians).

- The web host omits response content and Content-Length for statuses that
  prohibit content, including 1xx, 204, 205 and 304. HEAD sends no body while
  retaining the representation length; successful CONNECT omits both.

- String view splitting and tail preserve the source address for empty results
  at either boundary, including a delimiter at the start or end.

- The web host rejects sockets when required blocking-mode changes fail and
  keeps a WebSocket only after its handshake is sent successfully.

- The web host waits for a complete HTTP head instead of routing a partial read.

- WebSocket upgrades read the key from parsed HTTP headers regardless of name case.

- Web player input routes use the shared route matcher and reject longer paths
  that only start with a registered input path.

- The JavaScript lexer recognizes logical negation and compound bitwise, shift,
  logical and nullish assignments as single tokens. Optional chaining is
  distinguished from a conditional followed by a decimal fraction.

- String view line and delimiter splitting retain the source address for
  empty results, matching the pointer forms. Empty lines no longer become
  null-backed views that violate non-null contracts in downstream copies.

- A `for` loop whose third clause was the bare `lh_math_add_one(i)` — the value
  discarded — lost its increment under GCC 16 (MSYS2 MinGW): the loop ran on
  the byte it had and stopped on some other condition, with no warning. The
  third clause assigns (`i = lh_math_add_one(i)`), as the LH sources always
  did; the rule is now in `AGENTS.md`.
- Float math on 32-bit x86 ran on the x87 stack (80-bit intermediates rounded
  wherever a value spilled), so the same expression differed in the last bit between
  lh and its caller and between 32- and 64-bit builds (`lh_test_math`). lh now builds,
  and makes its consumers build, with `-msse2 -mfpmath=sse` on x86 under GCC / Clang.
- `lh_gl_web_ws_write` encoded the 64-bit length of a frame over 64 KiB by shifting
  a 32-bit `lh_usize_t` by up to 56 bits on 32-bit builds: the length came out wrong
  and the peer rejected the frame. It is widened to `lh_u64_t` first.

### Changed

- The web host serializes ordinary and WebSocket response heads from HTTP
  response and header objects using the common HTTP formatter. The response
  helpers now accept the parsed request to honor its method. Status 500 now
  uses its standard `Internal Server Error` phrase; unknown valid statuses have
  an empty phrase instead of being labelled `Not Found`.

- Web routes match parsed HTTP request objects. `lh_gl_web_route_is_match`
  replaces `lh_gl_web_route_match`; `lh_gl_web_host_is_route` replaces
  `lh_gl_web_host_route`. Handlers receive the request, parsed headers and
  received bytes; the body may still be incomplete. Web query helpers now
  take a parsed request and search only its target query; the old `query*`
  names are replaced by `get_query_value_size`, `get_query_int`,
  `get_query_uint` and `get_query_flag` under the `lh_gl_web_host_` prefix.

- WebSocket path detection accepts a parsed HTTP request instead of raw bytes.

- Web host request reads return parsed request and header objects in
  caller-owned storage; WebSocket upgrade consumes these headers directly.

- Renamed the boolean request and input handlers to state their result:
  `lh_gl_web_host_handle_request_is_upgraded`,
  `lh_gl_web_app_handle_request_is_handled`,
  `lh_os_controller_handle_event_is_handled`, and
  `lh_gl_view_controller_handle_event_is_handled` replace their `handle` names.

- The pointer arithmetic forms follow one naming rule now: the fast form has no
  suffix and does not check (`lh_ptr_add_by_offset`, `lh_ptr_sub_by_offset`,
  `lh_ptr_add`, `lh_ptr_sub`), the validating form has `_v` (`lh_ptr_add_by_offset_v`,
  `lh_ptr_sub_by_offset_v`, `lh_ptr_add_v`, `lh_ptr_sub_v`). The `_unsafe` forms are
  gone — the fast form says it in its name by not saying anything.
- Every source mirrors its header: `os/concurrency.c` is split into `os/thread.c`,
  `os/mutex.c` and `os/condition.c`; `lh_char_fold_case_nonascii`, `lh_wchar_fold_case`,
  `lh_str_ptr_to_lower` / `_upper` and `lh_wstr_ptr_to_lower` / `_upper` are declared in
  `util/{char,wchar}/case/fold.h` and `util/{str,wstr}/case/map.h`; the `memory/std`
  pieces are private headers (`std/words.h`, `std/x86/*.h`), still one translation unit.

### Added

- `lh_os_system_fs_file_open_read_at` on Windows (`NtCreateFile` relative to each
  directory, reparse points refused) and `lh_os_system_fs_file_open_root` on both
  backends; `lh_fs_path_is_text_absolute`.
- `lh/os/loop` waiters: `lh_os_loop_try_create_waiting` sleeps in a caller's `wait`
  (a `poll` of sockets) and wakes through its `wake`; `lh_os_loop_try_start_on` sets
  the thread's CPU and flags. The private accessors of the loop, the log queue and
  the daily sink are no longer `static` (lib/lh/AGENTS.md 2).
- `lh/os/thread/group`: threads of one owner, each stopped by its own `wake`;
  stopping the group wakes every thread before joining any. `lh_str_ptr_format_cstr`
  (in `lh/str/format/text.h`): formatting into a buffer, always NUL-terminated.
- `lh/os/worker` runs on `lh/os/loop`; the loop has `lh_os_loop_wake` (never lost)
  and `lh_os_loop_hint` (lock-free). Loop, log queue, daily sink and thread group
  keep a copy of the allocator they were made with.
- `lh/os/loop`: a worker thread that sleeps until a lock-free wake, its period, the
  nearest timer of its own `lh_timer_group` or a stop, then runs one step; the last
  step sees `lh_os_loop_is_last_step`. The log queue runs on it.
- `lh/os/logger`: an optional logging submodule (needs `LH_LIBRARY_OPTION_OS`).
  `queue.h` is a bounded single-producer record queue whose own worker thread hands
  records to a sink (`sink.h`), flushes it on a period and on `sync`, and counts
  drops; `daily.h` is a sink that writes each channel to `<dir>/YYYY-MM-DD.log` by the
  local day of each line, with retention, a format callback and a clock callback;
  `record.h` is the fixed-size record, lines and channel openings alike.
- Local time: `lh_os_timestamp_try_get_zone_offset`, `_try_get_local`,
  `_try_get_utc` and `_try_get_local_now`, with daylight saving; `lh_os_timestamp_now`
  is `lh_os_timestamp_try_get_now`.
- `lh_fs_file_mode_append`, `lh_os_fs_file_remove`, `lh_os_fs_dir_create_tree`,
  `lh_os_condition_wait_for`, `lh_date_parse_by` / `lh_date_format_by`,
  `lh_logger_level_get_name` / `lh_logger_level_try_parse`.

- `lh/console`: a registry of console commands (`lh_console_t`) answering to a scope
  and a word without case, each remembering its owner (`lh_console_drop_owner`), with
  removal while a handler runs; `lh_console_call_t` carries the arguments and the
  reply sink (`lh_console_call_get_arg`, `_print`, `_printf`). Where lines come from,
  where replies go, word length and help layout stay the caller's.

- The event bus modules talk through, the level over `lh/os/shared` and
  `lh/os/module` / `lh/os/loader`: `lh/os/module/event/` (`lh_os_module_event_bus_t`,
  entries, subscriptions), built with `LH_LIBRARY_OPTION_OS`. Synchronous indexed
  delivery with stable name IDs, per-event subscriber lists, owner cleanup, context
  matching and deferred callback disposal; `_find_exact`, `_try_subscribe_once` and
  `_remove_exact` subscribe once per owner, callback and context.
- Fallible array reserve and allocated-memory resize bricks, preserving existing
  storage on allocation failure and rejecting element-count overflow.
- Level-1 accessors for the `lh/gl` structs (about 400: every field of insets, radii, rects, mask, pixmap, font, paint, pen, shadow, gradient and its sampler, style, layout and placement, text lines and blocks, canvas and its state, clip, backend table, software canvas and shadow pass, web canvas and atlas, display, entity, container, label, input, button, toggle, image, scrollbar, transition, view and its pointers and focus walk, frame and frame statistics, renderer3d and its camera, the web host client, frame, hooks and stream, the web buffer and HTML attributes), and the ui code calls them. New sources for the structs that had none: `ui/canvas/backend.c`, `ui/view/focus/walk.c`, `ui/frame.c`, `ui/web/host/client.c`, `frame.c`, `hooks.c`, `stream.c`
- `tools/list-fields.py` lists our structs' fields (through `*_fields` macros) and the accessors they lack; `tools/use-accessors.py` rewrites member chains to accessors from the variables' declared types; `tools/gen-accessors.py` kinds `view` (get / get_mut / set) and `array`
- Level-1 accessors for `lh_os_window_t`, and the window code calls them: `lh_os_window_set_handle`, `_set_app`, `_set_parent`, `_get_children` / `_mut`, `_is_modal` / `_set_modal`, `_is_closing` / `_set_closing`, `_get_frame` / `_set_frame`, `_get_corner` / `_set_corner`, `_set_placement`, `_set_maximized`, `_get_on_*_fn` / `_set_on_*_fn` and `_get_on_*_context` / `_set_on_*_context` for zone, resize, paint, input, close and tick, `_set_paint_dc`, `_get_paint_left` / `_top` / `_right` / `_bottom` and setters, `_is_controller_armed` / `_set_controller_armed`, `_set_pressed_buttons`, `_get_tick_ms` / `_set_tick_ms`. `lh_os_render_backend_gdi_context_*` accessors for the surface, the software canvas, `present_at`, the logical size, the call counters and the frame start; `lh_gl_surface_get_handle` / `_set_handle`
- The native backends keep their private state in headers of their own, reached through accessors: `src/lh/os/system/posix/window.h` (`lh_os_system_posix_window_t`), `posix/paint.c`, the posix and Win32 surfaces (`win/surface.h`), the thread and condition state (`win/concurrency/thread.h`, `win/concurrency/condition.h`, `posix/concurrency/thread.h`), the Win32 directory listing (`win/fs/dir/state.h`) and the loaded-image search (`posix/shared/search.h`)
- `tools/gen-accessors.py`: kind `flag` (`is_` / `set_`), `=<meaning>` per field and `--owner` write the full briefs
- Level-1 accessors for the portable `lh/os` layer, and the code that named the fields now calls them: `lh_os_fs_dir_set_handle`, `lh_os_net_socket_set_handle`, `lh_os_serial_get_handle` / `_set_handle`, `lh_os_thread_` / `lh_os_mutex_` / `lh_os_condition_get_handle` / `_set_handle`, `lh_os_wake_get_reader` / `_writer` and their setters, `lh_os_input_queue_get_storage` / `_head` / `_tail` and the setters, `lh_os_input_event_set_*` for every field, `lh_os_input_recognizer_pointer_get_*` / `_set_*`, `lh_os_input_recognizer_get_config_mut` / `_set_config` / `_get_pointer` / `_get_pointer_mut`, `lh_os_input_contacts_get_contact` / `_set_contact` / `_get_device_kind` / `_set_device_kind` / `_is_taken` / `_set_taken`, `lh_os_app_get_windows` / `_mut` / `_set_quit`, `lh_os_window_get_link` / `_mut`, `lh_os_module_ops_get_start_fn` / `_stop_fn` and setters (`src/lh/os/module/ops.c`)
- `lh_os_controller_dispatch_t` has its own `lh/os/controller/dispatch.h` with accessors (`src/lh/os/controller/dispatch.c`)
- `lh_os_worker_job_t` accessors (`src/lh/os/worker/job.c`): `get_next` / `_set_next` / `_get_next_mut`, `get_work_fn` / `_complete_fn` / `_destroy_fn` and setters, `get_user` / `_set_user`, `get_allocator` / `_mut`, and the bricks `lh_os_worker_job_run`, `lh_os_worker_job_complete` (Authum's task dispatch uses it). The worker stays opaque but is built from public bricks instead of static functions: its accessors, `lh_os_worker_lock` / `_unlock` / `_wake`, `_push_pending` / `_pop_pending` / `_push_done` / `_pop_done`, `_run`; records come from `lh_memory_allocator_try_alloc_zero`
- `lh_runtime_terminate_unless` (`lh/runtime/terminate.h`): terminate when an invariant breaks
- Level-1 accessors for `lh/crypto`, and the hasher and the cipher now call them: `lh_crypto_sha_get_kind` / `_set_kind`, `_is_finished` / `_set_finished`, `_get_state_word` / `_set_state_word`, `_get_bit_count_lo` / `_hi` and their setters, `_get_block_fill` / `_set_block_fill`, `_get_block` / `_get_block_mut`; `lh_crypto_rijndael_get_mode` / `_set_mode`, `_set_block_size`, `_get_round_count` / `_set_round_count`, `_get_expanded_key` / `_mut`, `_get_chain` / `_mut`, `_get_aesni_dec_key` / `_mut` (AES-NI builds). Bricks the code is now built from: `lh_crypto_sha_add_state_word` / `_add_state_word_32`, `_get_block_tail_mut`, `_fill_block`, `_zero_block_to`, `_pad` (the final padding and compressions), `_put_digest`; `lh_crypto_rijndael_get_round_key`. `lh_crypto_sha_finish` is the three of them in a row
- More level-1 accessors, and the code that bypassed them now calls them: `lh_logger_get_*_cb` / `_set_*_cb`, `_set_flags`, `_set_context`; `lh_spsc_get_*` / `_set_*` (storage, capacity, item_size, written, read — the counters with acquire / release order), `lh_spsc_init_written` / `_read`, `lh_spsc_is_*_lock_free`, `lh_spsc_is_valid_shape`, `lh_spsc_get_slot` (the one slot formula push and peek share); `lh_math_slice_set_begin` / `_set_end`; `lh_math_view_get_slice` / `_get_slice_mut` / `_get_stride` / `_set_stride` / `_set_count`; `lh_fs_stat_set_*`; `lh_real_diy_get_f` / `_get_e` / `_set_f` / `_set_e`; `lh_timer_get_*` / `_set_*` (period, last, repeat, paused, cb, context, priority). `lh_spsc_create` allocates through `lh_memory_allocator_try_alloc` instead of calling the callback itself. The formatter and the scanner use the `lh_str_scanf_spec_*` accessors, the big-number arithmetic `lh_numeric_big_get_word` / `_set_word`
- Level-1 accessors for `lh/sql` and `lh/net`, and the code that named the fields now calls them: `lh_sql_driver_get_*_fn` / `_set_*_fn` for the 14 entries of a backend's function table; `lh_sql_mysql_api_get_*` / `_set_*` for the 17 client functions (`init`, `real_connect`, `real_query`, ...) and `lh_sql_mysql_api_get_image_mut`; `lh_sql_mysql_conn_get_host_mut` / `_user_mut` / `_password_mut` / `_name_mut`, `_get_port` / `_set_port`, `_get_broken` / `_set_broken`; `lh_net_ip4_get_octets` (`lh_net_ip4_equals` compares through `lh_memory_is_equal`); `lh_net_socket_addr_set_family`, `_get_as_ip4` / `_get_as_ip4_mut`; `lh_mb_want_get_*` / `_set_*` (address, registers, `src/lh/net/modbus/want.c`), `lh_mb_read_get_*` / `_set_*` (start, count, first, last, `src/lh/net/modbus/read.c`)
- Modbus link accessors: `lh_mb_link_get_*` / `_set_*` for every field (framing, unit, asked_fc, state, reason, address, expected, got, written, held, tx, asked_tx, since_us, now_us, clock, on_change, owner), `lh_mb_link_get_stream` / `_get_stream_mut`, `_get_counters` / `_get_counters_mut`, `_get_values` / `_get_values_mut`, `_get_frame` / `_get_frame_mut`. `lh_mb_link_counters_t` moves to its own `lh/net/modbus/link/counters.h` with `src/lh/net/modbus/link/counters.c`: accessors and the bricks the link counts with, `lh_mb_link_counters_count_sent` / `_done` / `_failed` / `_refused`, `_add_bytes`, `_add_us_busy`. The clock and the change callback get their types: `lh_mb_link_clock_fn` / `_cb` (`lh/net/modbus/link/clock/`), `lh_mb_link_change_fn` / `_cb` (`lh/net/modbus/link/change/`)

- Level-1 accessors for structs that had none, so no code outside them names a field: `lh_str_list_span_get_offset` / `_get_size` / `_set_offset` / `_set_size` / `_init` (`lh/str/list/span.h`); `lh_http_request_get_*` / `_set_*` (method, target, version_minor, header_count), `lh_http_response_get_*` / `_set_*` (reason, status, version_minor, header_count), `lh_http_header_get_*` / `_set_*` (name, value), `lh_http_parser_get_*` / `_set_*` (head_size_max, line_size_max, consumed, error_offset, error). The string lists and the HTTP parser use them; the lists lose their empty-element branches

- Find bricks (`lh/memory.h`): `lh_memory_is_unbounded` (a sentinel scan with no real length), `lh_memory_find_byte_by_step`, `lh_memory_find_unit_by_step`, `lh_memory_find_unit_by_blocks` (real length only), `lh_memory_find_needle_by_step`; `lh_memory_find_step` only dispatches to them

- `lh_math_float_is_finite` (`lh/math/float/finite.h`) and `lh_math_float_tan` (`lh/math/float/tan.h`, sine over cosine of `lh_math_float_sin_cos`); `lh_math_vec3_is_finite` and `lh_math_vec3_try_normalize` (`lh/math/vec3.h`). Renderer bricks: `lh_gl_renderer3d_camera_is_usable`, `_camera_to_view` (`lh/gl/renderer3d/camera.h`), `lh_gl_renderer3d_plane_t` (`lh/gl/renderer3d/plane.h`), `lh_gl_renderer3d_clear`, `_get_plane_distance`, `_clip_plane`, `_project`, `_get_edge`, `_put_fragment`, `_raster`

- Allocator bricks (`lh/memory/allocator.h`): `lh_memory_allocator_init_tail` (the zero-initialization policy, one place), `_try_dealloc`, `_try_resize` (native realloc only), `_try_move` (alloc/copy/release), `_realloc_needs_alloc`, `_try_alloc_zero` / `_alloc_zero`; runtime forms `lh_runtime_allocator_try_alloc`, `_try_alloc_zero`, `_try_free`, `_try_realloc`, `_alloc_zero`

- OS thread, mutex and condition primitives with POSIX/Windows backends; 64-bit monotonic milliseconds and finite sleep.

- Portable HTTP/1 message-head parser (`lh/http.h`): caller-owned byte views and
  header storage, request and response syntax, complete/incomplete/error results,
  strict CRLF, configurable head/line budgets and error offsets. No allocation,
  locale, global state or OS call. Built from public bricks: `lh_http_parser_begin`,
  `_find_line`, `_parse_request_line`, `_parse_status_line`, `_parse_field`,
  `_parse_fields`, `_fail`, `lh_http_parse_version` (`lh/http/version.h`) and the
  byte classes `lh_http_is_token_char`, `_is_target_char`, `_is_field_char`
  (`lh/http/char.h`), on `lh/char` and `lh/str/view`. Body framing and server
  policy remain outside this brick

- `lh_os_fs_dir_create` (`lh/os/fs/dir.h`): creates one directory level; true when the path is a directory afterwards, created now or already there
- Page protection (`lh/os/memory.h`): `lh_os_memory_protect` gives a range's pages `lh_os_memory_access_read` / `_write` / `_execute` (`lh/os/memory/access.h`), widened to page boundaries — `mprotect` / `VirtualProtect`. New `lh_os_error_code_empty_range` for a null or zero-length range
- `lh_os_shared_bind_name` (`lh/os/shared.h`): takes an image that is already loaded by its file name (`cs.so`, `mp.dll`) and never loads it; on POSIX an image loaded by a full path without that SONAME is still found, by its file name among the loaded ones
- `lh_os_shared_get_local_sym`: a symbol from the image's own ELF `.symtab` — static and hidden symbols, which `dlsym` cannot see; the file must not be stripped. Always null on Windows (locals live in the `.pdb`)
- `lh_os_net_interface_each_ip4` (`lh/os/net/interface.h`): every IPv4 address of the machine's interfaces as `lh_net_ip4_t`, loopback and aliases included — `getifaddrs` / `GetIpAddrTable` (links `iphlpapi` on Windows)
- Ed25519 signatures (`lh/crypto/ed25519.h`, RFC 8032): `lh_crypto_ed25519_key_pair` (derives the pair from a 32-byte seed and wipes the seed), `lh_crypto_ed25519_sign` (deterministic), `lh_crypto_ed25519_check`. The arithmetic is Monocypher 4.0.2, vendored in `lib/monocypher` (BSD-2-Clause / CC0-1.0 — `licenses/Monocypher.txt`) and compiled into lh; dependents get the `crypto_*` symbols from lh and must not link a second Monocypher. RFC 8032 known answers in `test/src/lh/crypto/ed25519.cpp`
- `lh_crypto_wipe` (`lh/crypto/wipe.h`): zeroes a secret through a volatile pointer, so the stores are not dropped as dead
- Pull INI parser `lh_ini_parser_t` (`lh/ini/parser.h`, umbrella `lh/ini.h`): one entry at a time as `lh_ini_entry_t` (section header or key/value), dialect with `;`/`#` full-line comments, `[section]`, `key = value`, UTF-8 BOM skip; `lh_ini_error_t` / `lh_ini_parser_get_line` on a bad line
- JSON tree and reader (`lh/json.h`), a port of cJSON's parse side to lh bricks: `lh_web_json_node_t` (`lh/json/node.h`, fields in `node/fields.h`) is one value — null / bool / number / string / array / object — owning its key, text and children (`lh_web_json_node_init` / `_deinit` / `_create` / `_destroy`, `_push_back`, `_get_first` / `_get_next` / `_get_at` / `_get_member`, `_get_bool` / `_get_str` / `_get_sint` / `_get_uint` and their `_or` forms, which also take a null node). Numbers keep the text they were written as, so nothing is lost on the way in. `lh_web_json_reader_t` (`lh/json/reader.h`) reads RFC 8259 strictly (no `01` / `1.` / raw control characters / lone surrogates; `\u` escapes decoded to UTF-8, pairs joined), up to `LH_WEB_JSON_READER_DEPTH_MAX` (1000) levels, and stops on the first `lh_web_json_error_t` with its offset
- JSON writing and editing, the rest of cJSON: `lh_web_json_writer_t` (`lh/json/writer.h`) appends a tree to an `lh_str_t`, compact or indented by N spaces, escaping `"`, `\` and control characters and writing numbers back with their own digits; `lh_web_json_minify` (`lh/json/minify.h`) squeezes a text in place, `//` and `/* */` comments included. Nodes gain `lh_web_json_node_set_null` / `_bool` / `_sint` / `_uint` / `_number` (grammar-checked) / `_str` / `_array` / `_object` / `_key`, `_clear`, `_add_member`, `_insert_before`, `_detach`, `_remove_member`, `_replace`, `_assign` (deep copy), `_equals` and `_has_key`; `lh_web_json_node_destroy` now takes a child out of its parent first
- `lh_str_ptr_format_sllong` (`lh/str/format/sllong.h`): 64-bit signed decimal formatting, the minimum included
- Decimal text ↔ `lh_real_t` without libc or FPU arithmetic (`LH_REAL_ENABLED` only; binary64 or binary32 to match `LH_LIBRARY_OPTION_REAL`): `lh_str_ptr_parse_real` (`lh/str/parse/real.h`) rounds correctly to nearest (Eisel–Lemire, as in fast_float; exact up to 19 significant digits), `lh_str_ptr_format_real` (`lh/str/format/real.h`) writes the shortest text that reads back as the same number (Grisu2, as in RapidJSON) in JavaScript's layout (`0.1`, `1e+21`, `-0`). The bricks are public in `lh/real/`: `bits.h` (IEEE 754 fields), `decimal.h` (`lh_real_decimal_t`, the text taken apart), `power5.h` / `lemire.h`, `diy.h` (`lh_real_diy_t`), `cached.h`, `grisu.h`; plus `lh_numeric_mul_u64_full` (`lh/numeric/mul.h`, the 128-bit product). JSON numbers gain `lh_web_json_node_get_real` / `_get_real_or` / `_set_real`
- SQL databases (`lh/sql.h`): `lh_sql_db_t` (`lh/sql/db.h`) is a connection — exec a whole script, last insert id, prepare — with the last failure kept as owned text (`lh_sql_db_get_error`); `lh_sql_stmt_t` (`lh/sql/stmt.h`) binds `?` parameters (null / 64-bit integer / text with its length), steps through rows (`lh_sql_step_t`: row / done / error) and reads columns. Every operation dispatches through a backend's function table, `lh_sql_driver_t` (`lh/sql/driver.h`), so a host can plug in its own
- CMake `LH_LIBRARY_OPTION_SQL_SQLITE` (`OFF`): compiles SQLite 3.46.1 (vendored in `lib/sqlite`, public domain — `licenses/blessing.txt`) into lh, with the `lh/sql/sqlite.h` backend (`lh_sql_db_open_sqlite`, a file or `:memory:`). Dependents then get the `sqlite3_*` symbols from lh and must not link a second SQLite
- MySQL / MariaDB backend of `lh/sql` (`lh/sql/mysql.h`, with `LH_LIBRARY_OPTION_OS`): `lh_sql_db_open_mysql` on the host's client library, loaded at run time through `lh_os_shared_t` (`lh/sql/mysql/api.h`: `lh_sql_mysql_api_t`, the dozen `mysql_*` functions; `lh_sql_db_open_mysql_with` takes a table filled by hand). The connection speaks utf8mb4 (utf8 on old servers). Prepared statements run as text: a bound value becomes an escaped literal (`mysql_real_escape_string`) and replaces its `?` — only a `?` MySQL would read as a placeholder, not one in a quoted string, a backquoted name or a comment (`lh/sql/mysql/query.h`). Unlike the wrapper it replaces in Authum: 64-bit integers, text of any length with embedded NULs, no fixed-size query buffers, column indices checked, server errors kept for every step
- MySQL reconnect: the server drops a connection without a word (idle past `wait_timeout`, restarted), so the backend learns it from the statement that hits it. When the client says that statement never reached a live server (`LH_SQL_MYSQL_ERROR_SERVER_GONE` 2006, `LH_SQL_MYSQL_ERROR_IDLE_TIMEOUT` 4031), it connects again to the same address and sends the statement once more — the caller sees one statement that ran, prepared statements stay usable. A connection lost while a statement ran (`LH_SQL_MYSQL_ERROR_SERVER_LOST` 2013) is reported and not resent, as the statement may have taken effect. Bricks: `lh_sql_mysql_send`, `lh_sql_mysql_reconnect`, `lh_sql_mysql_connect` (`lh/sql/mysql.h`); the connection record keeps its address (`lh_sql_mysql_conn_get_host` / `_user` / `_password` / `_name` / `_port`, `lh_sql_mysql_conn_create` takes them); the client table gains `error_code` (`mysql_errno`, `lh_sql_mysql_api_error_code`), which a table filled by hand must now set
- `lh_os_shared_get_fn` / `lh_os_shared_fn_t` (`lh/os/shared.h`): an exported function, converted from the symbol address the way POSIX specifies for `dlsym`
- `tools/gen_real_tables.py`: regenerates the `lh/real` power tables
- `lh_str_ptr_parse_ullong` / `_ullong_digits` (`lh/str/parse/ullong.h`), `lh_str_ptr_parse_sllong` (`lh/str/parse/sllong.h`, the whole range including the minimum) and `lh_char_digit_accumulate_ullong` (`lh/char/digit.h`): 64-bit decimal parsing next to the 32-bit `lh_str_ptr_parse_uint`
- `lh_value_t` (`lh/value.h`): tagged none / bool / sint / uint / real / str / ptr; `lh_pair_t` (`lh/pair.h`) of two values for INI keys
- `LH_LIBRARY_OPTION_REAL` (`DOUBLE` / `FLOAT` / `NONE`): chooses `lh_real_t` in `lh/real.h`; `NONE` drops the real kind from `lh_value_t` so soft-float stays out of the image
- Line helpers: `lh_str_view_split_next_line` / `lh_str_view_split_once` (`lh/str/split/`), `lh_str_line_reader_t` (`lh/str/line/reader.h`)
- `lh_str_view_trim` / `_ltrim` / `_rtrim`, `_skip_bom`, `_contains_of`, `_get_whitespace` (`lh/str/view.h`); `lh_char_is_whitespace` (`lh/char/space.h`); whitespace accessors on `lh/util/str/ptr.h` (set includes `\f`)
- `lh_bool_eq` (`lh/bool.h`)
- CMake `LH_STATIC_LIBGCC` (`OFF`): INTERFACE `-static-libgcc` / `-static-libstdc++` for GCC/Clang dependents (hosts with an old `libgcc_s`, e.g. HLDS)
- `lh_numeric_big_t` (`lh/numeric/big.h`, fields in `big/fields.h`): a 256-bit unsigned number with `lh_numeric_big_get_word` / `_set_word`, `_set_u32`, `_mul_u32`, `_shl`, `_compare`, `_sub` — the arithmetic `lh_str_ptr_format_float` used to keep to itself
- `lh_str_ptr_format_put` (`lh/str/format/put.h`), the all-or-nothing write the formatters finish with; `lh_str_format_float_floor_log10_pow2` (`lh/str/format/float.h`); `lh_str_ptr_format_text_walk` (`lh/str/format/text.h`); `lh_str_ptr_format_bytes_hex_dump_line_size` (`lh/str/format/bytes.h`); `lh_str_ptr_fill_char_set` (`lh/util/str/ptr.h`) — public instead of file-local
- Getters and setters for every field of `lh_str_scanf_spec_t` (`lh_str_scanf_spec_get_kind` / `_set_kind`, … `_literal_size`), `lh_str_scanf_spec_clear`, `_get_limit`, `_set_conversion` (`lh/str/scanf/spec.h`, fields in `spec/fields.h`), and the walker's steps `lh_str_ptr_scanf_next_literal`, `_flags`, `_number` (`lh/str/scanf/next.h`)
- Public bricks that used to be file-local: `lh_str_write_terminator` / `lh_str_terminate` (`lh/str.h`) and the `lh_wstr_*` pair; `lh_str_list_get_chars`, `_get_chars_as_const`, `_get_spans`, `_get_spans_as_const`, `_get_span` (`lh/str/list.h`) and the `lh_wstr_list_*` ones; `lh_str_list_span_t` (`lh/str/list/span.h`, fields in `span/fields.h`), the one span type both lists share
- `lh_array_set_size` and `lh_array_get_size_of_bytes` (`lh/array.h`): the raw element-count setter every `lh_array_*` function writes through, and the bytes in use
- `lh_memory_tree_get_block_size` and the tree allocator callbacks `lh_memory_tree_allocator_alloc` / `_dealloc` / `_realloc` (`lh/memory/tree.h`), public instead of file-local; the tree header's fields go through library-private getters and setters (`src/lh/memory/tree/header.c`)
- Public bricks that used to be file-local: `lh_memory_raw_get_size` (`lh/memory/raw.h`), the size of `[begin, end)`; `lh_memory_sized_allocator_get_block`, `_get_data`, `_get_block_size`, `_set_size` (`lh/memory/sized/allocator.h`); `lh_memory_view_find_offset_from_ptr`, `lh_memory_view_swap_v_other`
- `lh_memory_typed_set_type_size` (`lh/memory/typed.h`)
- `lh_memory_view_get_size_v` / `lh_memory_bounds_get_size_v`, the validating size getter next to `_get_begin_v` / `_get_end_v`; `lh_memory_view_set_begin` / `_set_size` and `lh_memory_bounds_set_begin` / `_set_size`, the field setters every other function writes through
- Sized bricks the range and view-operand forms are built on: `lh_memory_view_find_by_size`, `_rfind_by_size`, `_compare_by_size`, `_rcompare_by_size` and the same `lh_memory_bounds_*`, plus `lh_memory_bounds_copy_by_size` / `_move_by_size`: `(self, data, size)` instead of `(self, begin, end)`
- AES-NI for `lh_crypto_rijndael_t` (`lh/crypto/rijndael.h`): 16-byte (AES) blocks encrypt and decrypt with `AESENC` / `AESDEC` when the CPU has AES-NI, in every mode and for 16/24/32-byte keys; 24/32-byte Rijndael blocks and CPUs without AES-NI keep the table path, same bytes. `lh_crypto_rijndael_init` also prepares the `AESDEC` round keys (`AESIMC`) once, so decrypt runs as fast as encrypt; the session gains `aesni_dec_key` (240 bytes) when `LH_LIBRARY_OPTION_SIMD_HAVE_AESNI` is on, so library and caller must share one `lh/config.h`. About 32x faster encrypt and 70x faster decrypt per block on an i7-3770K (AES-128: 765 → 24 ns, 1661 → 24 ns)
- `lh_cpu_simd_has_aesni` (`lh/cpu/simd.h`) and `LH_LIBRARY_OPTION_SIMD_HAVE_AESNI` (`lh/config.h`, compile-only probe in `cmake/check_simd.cmake`): runtime and toolchain checks for AES-NI
- FIPS-197 known answers for AES-128/192/256 (encrypt and decrypt) and SP 800-38A first blocks for CBC and CFB in `test/src/lh/crypto/rijndael.cpp`
- Third-party notices in `LICENSE.md` with license texts in `licenses/` (`Apache-2.0.txt` for the Roboto font compiled into `lh/gl/font/roboto.c`, `Unicode-3.0.txt` for the Unicode Character Database 16.0.0 under `tools/data/unicode/`); `requirements.txt` pins Pillow for the `scripts/` generators
- CI: Windows legacy jobs build and test through `scripts/build-windows-xp.bat` (x86) and `build-windows-vista.bat` (x64) at the XP / Vista API level on a modern MSVC (compile and test only, not XP / Vista-deployable binaries)
- `lh_test_gl` checks `lh/gl.h` from C++ and as C11 (`test/src/lh/gl/umbrella.cpp`, `umbrella.c`)
- `lh_gl_layout_run` and its bricks (`lh/gl/layout.h`): `lh_gl_layout_run_t` / `lh_gl_layout_cross_t`, `lh_gl_layout_run_init`, `lh_gl_layout_run_measure_child`, `lh_gl_layout_run_measure`, `lh_gl_layout_justify_lead`, `lh_gl_layout_run_justify`, `lh_gl_layout_run_length`, `lh_gl_layout_run_place_child`, `lh_gl_layout_run_place`, `lh_gl_layout_cross_fit`, `lh_gl_layout_cross_at`, `lh_gl_layout_child_line`: one line of the flow measured, justified and placed a child at a time
- `lh_gl_canvas_box_frame_t`, `lh_gl_canvas_box_frame_init`, `lh_gl_canvas_box_corners_init`, `lh_gl_canvas_box_row_is_upper`, `lh_gl_canvas_box_zone`, `lh_gl_canvas_box_row_reach`, `lh_gl_canvas_box_rows` (`lh/gl/canvas/box.h`): the shown edges of a box and its rows, corners and bands
- `lh_gl_blur_pass_t`, `lh_gl_blur_pass_init`, `lh_gl_blur_column`, `lh_gl_blur_window_span`, `lh_gl_blur_window_take_samples`, `lh_gl_blur_window_drop_samples`, `lh_gl_blur_window_average_color`, `lh_gl_blur_sample_color` (`lh/gl/blur.h`): the column pass one column at a time
- `lh_gl_canvas_sw_shadow_pass_t`, `lh_gl_canvas_sw_shadow_pass_init`, `lh_gl_canvas_sw_shadow_row`, `lh_gl_canvas_sw_shadow_span` (`lh/gl/canvas/sw.h`): the software box shadow a row at a time
- `lh_math_quat_axis_x` / `_y` / `_z` and `lh_math_quat_axis_cyclic` (`lh/math/quat.h`): where a unit quaternion takes each axis; `lh_math_mat4_set_column_vec3` (`lh/math/mat4.h`)
- `lh_gl_gradient_sampler_lerp_t` with `lh_gl_gradient_sampler_lerp_init` / `_next` / `_color`, `lh_gl_gradient_sampler_stop_frac`, `lh_gl_gradient_sampler_segment_at`, `lh_gl_gradient_sampler_is_flat`, `lh_gl_gradient_sampler_flat_run`, `lh_gl_gradient_sampler_linear_run`, `lh_gl_gradient_sampler_radial_row` (`lh/gl/gradient/sampler.h`)
- `lh_math_scalar_slack`, `lh_math_scalar_centre` (`lh/math/scalar/centre.h`): non-negative leftover room and half-up centre offset `(room - own + 1) / 2` on discrete scalars
- `lh_math_div_round` (`lh/math/ops.h`): half-up integer division `(numer + denom / 2) / denom` for non-negative values
- `lh_math_size_min`, `lh_math_size_max`, `lh_math_size_min_side` (`lh/math/size.h`) and `lh_math_fsize_*` counterparts: component-wise min/max and the shorter side
- `lh_gl_scalar_slack`, `lh_gl_scalar_centre` (`lh/gl/scalar.h`): UI leftovers and half-up centring through `lh_gl_scalar_trunc`, same pixels with FPU on or off
- `lh_math_slice_t` (`lh/math/slice.h`) and `lh_math_view_t` (`lh/math/view.h`): read-only closed slice and strided view of `lh_float_t` values, built on `lh_interval_bounds_fields` and `lh_interval_closed_*`
- `LH_FLOAT_T_MIN`, `LH_FLOAT_T_MAX` and `LH_FLOAT_T_EPS` (`lh/numeric/float.h`): `FLT_MIN` (smallest positive normalized value), `FLT_MAX` and `FLT_EPSILON` limits for `lh_float_t`
- `lh_math_vec4_madd` (`lh/math/vec4.h`) and `lh_math_vec3_madd` (`lh/math/vec3.h`): multiply-accumulate `a + b * s` into `out`; `out` may be the storage `a` or `b` was copied from
- Unified input (`lh/os/input/`): one event type `lh_os_input_event_t` (`event.h`) for mouse, touch, pen, keyboard, text, controller, device and focus input and for gestures, with its kinds, device kinds, buttons (`lh_os_input_button_to_mask`), axes, modifiers (`LH_OS_INPUT_MODS_*`), flags (`LH_OS_INPUT_FLAG_*`), Q24.8 coordinates (`coord.h`, `LH_OS_INPUT_WHEEL_NOTCH` 120) and `LH_OS_INPUT_POINTER_MAX`; one sink callback `lh_os_input_sink_fn` / `_cb`; an allocation-free single-producer ring `lh_os_input_queue_t` (`queue.h`) that folds moves when full and counts what it dropped; and the gesture recognizer `lh_os_input_recognizer_t` (`recognizer.h`, config in `recognizer/config.h`): click with a count, double click, long press, drag begin / drag / drag end, cancel on focus loss, optional Shift+wheel sideways. Needs no OS; tested in `lh_test_os_input`
- `lh_tick_elapsed` and `lh_tick_is_after` (`lh/timer/tick.h`): wrap-safe distance and order of two ticks
- `lh_os_window_set_on_input`, `lh_os_window_get_pressed_buttons` and `lh_os_window_on_native_input` (`lh/os/window.h`): every input of a window as one event to one sink, and the buttons the last pointer event left held
- `lh_gl_view_input`, `lh_gl_view_cancel` and `LH_GL_VIEW_WHEEL_STEP` (`lh/gl/view.h`): one input event to the right view call, and a press abandoned without a click
- `lh_os_input_get_wheel_step` (`lh/os/input.h`, needs `LH_LIBRARY_OPTION_OS`): how far one wheel notch scrolls, in content units, as the system is set up now - Windows (with the window backend) asks `SystemParametersInfoA(SPI_GETWHEELSCROLLLINES)` on each call, Linux and macOS answer the default (the driver's increment needs libinput / evdev, which lh does not use), every other platform `LH_OS_INPUT_WHEEL_STEP_DEFAULT`
- `lh_os_input_wheel_step_of` and `LH_OS_INPUT_WHEEL_STEP_DEFAULT` (40), `LH_OS_INPUT_WHEEL_LINES_DEFAULT` (3), `LH_OS_INPUT_WHEEL_LINES_PAGE` (20), `LH_OS_INPUT_WHEEL_LINES_MAX` (100) (`lh/os/input/wheel.h`, no OS needed, all `#ifndef`): a system's lines a notch as content units, one line 40 / 3 units so the default 3 lines stay exactly 40; tested in `lh_test_os_input`
- Kernels behind it: `lh_os_system_win_input_wheel_lines_of` / `_get_wheel_lines` (Win32, with `SystemParametersInfoA`, `SPI_GETWHEELSCROLLLINES` and `WHEEL_PAGESCROLL` declared in `src/lh/os/system/win/user32.h`), `lh_os_system_posix_input_wheel_increment_of` (X11: a core wheel press is one whole notch; XInput2 is not used) and the new Unix kernel `src/lh/os/system/unix/input.c` (`lh_os_system_unix_input_get_wheel_lines`)
- Win32 and X11 windows deliver the right, middle, back and forward buttons, the horizontal wheel on Windows, modifiers on every event, auto-repeat as `LH_OS_INPUT_FLAG_REPEAT`, `focus_in` / `focus_out`, and a `pointer_cancel` when Windows takes the mouse capture away mid-press
- `lh_os_controller_t` (`lh/os/controller.h`): the controller between an input source and the object its events are for. It runs `lh_os_input_recognizer_t` and hands raw and synthesized events to one handler with its context as `self` - no vtable: `handle_cb` / `update_cb` / `cancel_cb` of `lh_os_controller_handlers_handle_fn` / `_update_fn` / `_cancel_fn` (`lh/os/controller/handlers/`), `lh_os_controller_fields`, `lh_os_controller_initializer` / `_default_initializer` / `_empty_initializer`, `lh_os_controller_ptr`, flags `lh_os_controller_flags_t` with `lh_os_controller_flags_none` / `_enabled` / `_gestures` (`flags/value.h`); `lh_os_controller_init`, `_feed`, `_handle`, `_update`, `_cancel`, the flag and handler accessors, and `lh_os_controller_sink`, an `lh_os_input_sink_fn` that plugs a controller into `lh_os_window_set_on_input` or `lh_os_input_queue_drain`. Needs no OS; tested in `lh_test_os_controller`
- `lh_gl_view_controller_handle` and `lh_gl_view_controller_cancel` (`lh/gl/view/controller.h`): `lh_gl_view_input` and `lh_gl_view_cancel` as the handlers of an `lh_os_controller_t`, the view as `self`
- `lh_os_window_set_controller` and `lh_os_window_get_controller` (`lh/os/window.h`): the controller as the standard input path of a window. The window feeds it every event (after the `lh_os_window_set_on_input` sink, which stays as the low-level tap), cancels it on `focus_out`, and calls `lh_os_controller_update` on every tick before `on_tick`; with no `on_tick` period it arms its own timer for the recognizer's next deadline only, so a long press arrives on time. Win32 and X11 both go through `lh_os_window_on_native_input`
- `controller` (`lh_os_controller_t *`) in `lh_gl_web_host_hooks_t` (`lh/gl/web/host.h`): fed after the `input` hook and updated every pass of the host; with neither `input` nor `controller` the host feeds a controller of its own with `lh_gl_view_controller_handle` / `lh_gl_view_controller_cancel` on the served view
- Several pointers in one view (`lh/gl/view.h`): every pointer id below `LH_OS_INPUT_POINTER_MAX` has a session of its own, `lh_gl_view_pointer_t` (`lh/gl/view/pointer.h`, `pointer/fields.h`, `pointer/initializer.h` with `lh_gl_view_pointer_initializer` / `_idle_initializer`; `lh_gl_view_pointer_init`, `_start`, `_reset`, `_is_active`, `_track`, `_is_past_threshold` and the field accessors), kept inside the view, no heap: its pressed entity, thumb grab, content drag and click. `lh_gl_view_press_pointer`, `lh_gl_view_move_pointer`, `lh_gl_view_release_pointer`, `lh_gl_view_cancel_pointer` and `lh_gl_view_get_pointer` take the id; `lh_gl_view_input` routes each pointer to its own. Two fingers on two buttons press and click both; a container one pointer drags (or whose thumb it holds) is not taken over by another; an entity two pointers press stays pressed until the last lets go
- `lh_os_input_pointer_id_t` (`lh/os/input/pointer/id.h`): which pointer an event is about, `0` the mouse, touch contacts and pens from `1`
- `lh_os_input_contacts_t` (`lh/os/input/contacts.h`, `contacts/fields.h`, `contacts/initializer.h` with `lh_os_input_contacts_initializer` / `_empty_initializer`, `contacts/ptr.h`) and `lh_os_input_contact_id_t` (`lh/os/input/contact/id.h`): the pointer id each live contact of a native pointer API goes by; `lh_os_input_contacts_init`, `_take` (the lowest free id from `1`), `_find`, `_get_device_kind`, `_get_count`, `_release`. Needs no OS; tested in `lh_test_os_input`
- Touch and pen on Windows 8 and later: the Win32 window handles `WM_POINTERDOWN` / `UPDATE` / `UP` / `CAPTURECHANGED` (`GetPointerType` / `GetPointerInfo` looked up at run time, so XP and 7 still start) as pointers `1` and up with device kind `touch` / `pen`, client coordinates and `pointer_cancel` on a cancelled or lost contact, and skips the mouse messages made out of them (`MI_WP_SIGNATURE`); on Windows 7 and XP those mouse messages stay pointer `0` with device kind `touch` / `pen`. Kernels `lh_os_system_win_input_device_kind_of_pointer_type`, `_pointer_flags_of`, `_pointer_kind_of`, `_is_promoted_mouse`, `_device_kind_of_mouse`, tested in `lh_test_os`
- `lh_os_window_corner_inset`, `lh_os_window_corner_clamp` and `LH_OS_WINDOW_CORNER_MAX` (`lh/os/window/corner.h`): the half-pixel circle cut shared by every window backend, so POSIX SHAPE and Win `CreateRoundRectRgn` stay matched
- `lh_os_input_mods_if` (`lh/os/input/mods.h`) and `lh_os_input_button_mask_if` (`lh/os/input/button.h`): fold a platform "held" bit into an `lh_os_input_mods_t` / button mask; every backend uses the same helpers
- Backend-private window kernels lifted out of file-`static` scope: POSIX `lh_os_system_posix_corner_rows` / `_corner_outside` (`src/lh/os/system/posix/window/corner.h`), `lh_os_system_posix_input_buttons_held`, glue / pump headers; Win `lh_os_system_win_input_vk_held`, map / glue headers; POSIX RGB565 → `0x00RRGGBB` helper (`src/lh/os/system/posix/surface/rgb565.h`)
- `scripts/audit_headers.py`: reads the public headers and reports every declaration that carries no Doxygen comment. Doxygen cannot be the only check: a header without a file documentation block is not extracted at all, and where an `#if` chain carries a doc block in each branch, Doxygen sees one branch only. The count must be zero
- `docs/index.md`: the index of every guide — integration by target (microcontroller / desktop window / web host), subsystem (UI, modules, OS threads, HTTP, 3D renderer), project files — linked from the README
### Changed

- ui: a name that is a level-1 accessor now stores or reads the field and nothing else; the forms that did more keep their behaviour under another name. Safe forms (a check, a side effect): `_v` — `lh_gl_label_set_text_v`, `lh_gl_view_set_focus_v` / `_set_root_v`, `lh_gl_entity_set_rect_v` / `_set_hidden_v` / `_set_class_v` / `_set_style_v` / `_set_place_v`, `lh_gl_toggle_set_checked_v`, `lh_gl_button_set_hot_v` / `_set_hot_style_v`, `lh_gl_input_set_caret_v`, `lh_gl_surface_set_format_v` / `_set_size_v`, `lh_gl_display_set_panel_v`, `lh_gl_pen_set_width_v` / `_set_paint_v`, `lh_gl_shadow_set_spread_v`, `lh_gl_style_set_radius_v` / `_set_hit_radius_v` / `_set_radii_v` / `_set_shadow_v` / `_set_border_v` / `_set_padding_v`, `lh_gl_image_set_tint_v`, `lh_gl_container_set_scroll_v`, `lh_gl_gradient_stop_set_color_v`, `lh_gl_canvas_get_damage_v`, `lh_gl_canvas_state_get_clip_v`, `lh_gl_paint_get_color_v` / `_get_gradient_v`, `lh_gl_canvas_web_get_glyphs_v` / `_set_glyphs_v`. Copies into an out parameter: `copy_` — `lh_gl_entity_copy_rect`, `lh_gl_shadow_copy_color`, `lh_gl_entity_transform_copy_offset`, `lh_gl_canvas_sw_copy_limit`, `lh_gl_view_pointer_copy_velocity` / `_copy_press_point` / `_copy_last_point`, `lh_gl_surface_copy_size`, `lh_gl_canvas_copy_size`, `lh_gl_place_copy_min` / `_copy_max`; `lh_gl_container_get_clamped_scroll`. Two fields at once: `lh_gl_canvas_use_scratch`, `lh_gl_canvas_sw_use_pixmap` / `_use_clip`, `lh_gl_toggle_set_on_styles` / `_set_off_styles`, `lh_gl_layout_set_wrapping`, `lh_gl_view_pointer_grab`, `lh_gl_place_set_sizing` / `_set_min_size` / `_set_max_size`. Copies from a pointer: `lh_gl_style_assign_fill` / `_assign_text` / `_assign_border_fill`, `lh_gl_place_assign_margin`; `lh_gl_style_set_padding_all` sets the four sides. `scripts/css2decl.py` generates the new names
- `lh_os_window_set_maximized` (the window-system command) is `lh_os_window_maximize`; `lh_os_window_set_frame` and `lh_os_window_set_placement`, which accept a value only while the window is closed, are `_set_frame_v` and `_set_placement_v`; the plain names are the level-1 setters
- `lh_os_input_contacts_get_device_kind` is the fast level-1 getter; the checked form that answers `lh_os_input_device_kind_none` for a free slot or a bad id is `lh_os_input_contacts_get_device_kind_v`
- `lh_mb_link_init` takes the clock as `lh_mb_link_clock_cb` (the same function type as before)
- `lh_timer_set_priority(group, timer, priority)` is `lh_timer_group_set_priority` (`lh/timer/group.h`): it re-links the timer in its group. `lh_timer_set_priority(timer, priority)` is now the plain level-1 setter

- `lh_str_init_by_size` is `lh_str_view_init_by_size`: it builds an `lh_str_view_t`, declared in `lh/str/view.h`, beside `lh_wstr_view_init_by_size`. `lh_str_view_init`, `lh_wstr_view_init`, `lh_str_as_view` and `lh_wstr_as_view` lose their empty-string branch: a zero size is the empty view now. `lh_memory_*`, `lh_str_view_*` and `lh_wstr_view_*` are ordered by level in their headers and sources

- `lh_memory_view_*` / `lh_memory_bounds_*` are built on `begin + size`, the layout they already had: `set`, `set_v` and `init` take `(begin, size)` instead of `(begin, end)` (no end is computed and turned back into a size), `set_by_size` / `init_by_size` are gone (`set` / `init` are those now), and `equals` / `contains` / `overlaps` work on the operand view directly. An empty view is valid wherever it points, null included; a null begin with a non-zero size is invalid. `lh_memory_typed_set` / `_set_v` / `_init` take an element count: `(begin, count, type_size)`

- `lh/gl/renderer3d` runs on the LH math bricks: its private `vertex` type, ten `static` helpers and the libm calls (`isfinite`, `tanf`, `floorf`, `fminf`, ...) are gone; `lh_gl_renderer3d_triangle` and `_box` only compose the bricks above. The camera lives in `src/lh/gl/renderer3d/camera.c`. Output is bit-identical

- One file — one entity: enums and helper structs that shared a header with another entity now have their own, included by the old header so no include breaks. Enums: `lh_gl_entity_event_code` (`ui/entity/event/code.h`), `lh_gl_decl_kind` / `_error` (`ui/decl/`), `lh_gl_gradient_shape`, `lh_gl_input_caret_shape` (`ui/input/caret/shape.h`), `lh_gl_text_wrap` (`ui/text/wrap.h`), `lh_gl_text_align_h` / `_v` (`ui/text/align/`), `lh_gl_place_size` / `_align` (`ui/layout/place/`), `lh_gl_justify` (`ui/justify.h`), `lh_gl_web_x_kind`, `lh_gl_web_html_kind`, `lh_mb_status`, `lh_mb_framing`, `lh_mb_link_state`. Structs with their functions and sources: `lh_gl_blur_window`, `lh_gl_blur_pass`, `lh_gl_layout_cross`, `lh_gl_layout_run`, `lh_gl_canvas_clip_round`, `lh_gl_canvas_sw_shadow_pass`, `lh_gl_gradient_sampler_lerp`, `lh_gl_canvas_web_glyphs`; header only: `lh_gl_renderer3d_camera`, `lh_gl_view_focus_walk`, `lh_gl_web_host_frame` / `_client` / `_stream` / `_hooks`, `lh_mb_want`, `lh_mb_read`

- `lh_memory_allocator_try_realloc` only dispatches to the bricks above; `lh_memory_allocator_alloc` / `_dealloc` / `_realloc` are their `try_` form plus a runtime check. `try_realloc` to zero size no longer dies on a missing release callback

- Every public header under `include/lh/` documents its symbols: a `@brief` plus prose, a `@param` for every parameter, a `@return` for a value, and a short brief per struct member. The API reference is built from those headers, and `lh_docs` now builds with no warning at all
- Every public header carries a file documentation block (`@file` plus `@brief`). Without it Doxygen does not extract the header at all: no file page, no members, no warning. `include/lh/memory/typed.h` had none, so its 46 functions were in no reference and Doxygen never reported them; `include/lh/http.h`, `include/lh/os/fs.h` and `include/lh/gl/font/roboto.h` had none either
- `include/lh/memory/typed.h` documents its 46 functions: the bounds of a typed range, the element size, the index and offset conversions, the value and range accessors, the set / assign / swap operations, all read from the implementation and matching the contracts of the sibling `lh_memory_bounds_*` and `lh_memory_view_*` headers
- Headers whose `#if` branches each carried their own copy of a doc block now carry it in every branch: `include/lh/os/str.h` (the non-wide branch), `include/lh/real.h`, `include/lh/real/bits.h`, `include/lh/real/lemire.h` and `include/lh/real/power5.h`. Doxygen sees one branch only, so the undocumented one was the one that reached the reference
- `scripts/font.py` writes a file documentation block into the font headers it generates, and `include/lh/gl/font/roboto.h` is updated to match: without it the built-in font was in no reference
- Doxygen expands the pointer macros (`PREDEFINED`): a header may spell a parameter `const lh_os_input_event_ptr` while its definition spells it `lh_os_input_event_cptr` — the same type in C, since the `const` binds to the struct — but Doxygen read the two spellings as two signatures, never merged a declaration with its definition, and reported the definition as undocumented. The same for `lh_byte_ptr` / `lh_byte_cptr`, `lh_str_ptr` / `lh_str_cptr`, `lh_wstr_ptr` / `lh_wstr_cptr` and the `lh_os_input_*` pairs
- The implementation-only types are out of the reference (`EXCLUDE_SYMBOLS`): `lh_os_native_thread`, `lh_os_native_condition`, `lh_os_system_shared_search`, `lh_os_controller_dispatch`, `lh_os_system_win_mib_ipaddrrow` / `_ipaddrtable` and `lh_os_system_win_window_proc` are declared in no public header
- `docs/ui.md`, `docs/http.md`, `docs/concurrency.md`, `docs/renderer3d.md` and `bench/lvgl/RESULTS.md` are back in the Doxygen input: they were missing and never reached the HTML
- Doxygen draws the "included by" graph of a header up to 200 nodes (`DOT_GRAPH_MAX_NODES`). The default is 50, and this library is wider than that — `lh/bool.h` is included by 92 headers, `lh/compiler/extern/c.h` by 143 — so six of those graphs were dropped without being drawn
- `src/lh/math/fpoint.c` and `src/lh/math/point.c` are out of the Doxygen input: their `@copydoc` points at a signature Doxygen cannot resolve (the header spells the parameter `const struct lh_math_fsize *`, the definition `const lh_math_fsize_t *`). Every public function of both files is declared and documented in `include/lh/math/fpoint.h` and `include/lh/math/point.h`
- The guides are split into sections: `docs/http.md`, `docs/concurrency.md` and `docs/renderer3d.md` were one wall of prose each and are now navigated by heading
- `LICENSE.md` starts with a heading, and every include guard closes with its own name (`#endif /* LH_HTTP_ERROR_H */`)
- The UTF-8 encoder left the UI module for `lh/str/utf8.h`, where non-UI code (JSON `\u` escapes) can use it: `lh_gl_text_encoded_size` → `lh_str_utf8_get_encoded_size`, `lh_gl_text_lead_size` → `lh_str_utf8_get_lead_size`, `lh_gl_text_encode_code` → `lh_str_utf8_encode`. `lh_gl_text_next_code` stays in `lh/gl/text.h`: it reads leniently for drawing
- Getters that hand out a pointer into the object are named for the read-only case: `get_X` returns a const pointer and `get_X_mut` the mutable one (was `get_X` / `get_X_as_const`). Renamed everywhere `_as_const` was used: `lh_array_get_typed`, `lh_math_rect_*` / `lh_math_frect_*` / `lh_gl_rect_*` `get_origin` and `get_size`, `lh_memory_typed_get_bounds`, `lh_os_fs_file_get_handle` / `_get_path`, `lh_os_loader_get_modules`, `lh_os_module_get_image` / `_get_path`, `lh_os_shared_get_path`, `lh_str_list_*` / `lh_wstr_list_*` `get_chars` and `get_spans`, `lh_timer_get_node` / `_get_by_node`, `lh_timer_group_get_timers`, `lh_gl_gradient_get_stop`, `lh_gl_gradient_stop_get_color`, `lh_gl_rects_get`. Code calling the old mutable `get_X` must switch to `get_X_mut`; a `get_X` result passed where a non-const pointer is expected now warns about discarding `const`
- `lh_memory_typed_t` holds the fields of `lh_memory_bounds_t` and `type_size`, nothing else: `lh_memory_typed_fields(elem_type)` is `lh_memory_bounds_fields(elem_type)` plus `type_size` instead of a nested `bounds` and a cached element count, so a typed value is its own bounds (`lh_memory_typed_get_bounds` returns it) and `lh_memory_typed_get_size` is the byte size divided by `type_size`. `lh_memory_typed_initializer(begin, size, type_size)` fills the three fields; `lh_memory_typed_retype` is gone: with nothing cached it was `lh_memory_typed_set_type_size` under a second name. `lh_memory_typed_get_ptr` with the minimum `lh_sindex_t` fails as out of range instead of overflowing the negation
- `lh_memory_view_get_size` / `lh_memory_bounds_get_size` (and `lh_str_view_get_size`, `lh_wstr_view_get_size`, `lh_memory_typed_get_size_of_bytes` on top of them) return the stored `size` without validating, like `_get_begin`; `_get_size_v` validates. `_is_empty` no longer fails on an invalid view. The `[begin, end)` forms of find, rfind, compare, rcompare, copy and move now check that range (`invalid_range` for a null or backward end) instead of only a null `end`
- `lh_memory_view_is_uninitialized` / `lh_memory_bounds_is_uninitialized` are true when `begin` is null, and `_is_valid` when `begin` is set and `begin + size` does not wrap past the address space; for every pair the old endpoints could hold this is the same answer as before, except a null `begin` with a non-null end, which used to be half-initialized and is now uninitialized
- An empty sub-range keeps its place instead of becoming uninitialized `(lh_null, 0)`: `lh_memory_view_take_first` / `_take_last` with `n == 0` return `[begin, begin)` / `[end, end)`, `lh_memory_view_from_offset` with `size == 0` returns `[begin + offset, begin + offset)` (`offset` may equal the size), and so `_from_begin`, `_from_end`, `_drop_first`, `_drop_last`, `_trim` and their `lh_memory_bounds_*` and string-view counterparts. `take_first` / `take_last` with `n == 0` now check `[begin, end)` like any other `n`
- `lh_memory_bounds_fields` (and so `lh_memory_view_fields`, `lh_str_view_fields`, `lh_wstr_view_fields`) is no longer the `first` / `second` pair of `lh_interval_bounds_fields`: it holds `begin` and `size`, the length in bytes whatever the element type. The end is `begin + size`, computed on the address, so every state the pair could hold, backward or half-set included, reads back the same and every view, bounds and string-view function returns what it did. The initializers take `(begin, size)` instead of `(begin, end)`: `lh_memory_view_initializer`, `lh_memory_bounds_initializer`, `lh_str_view_initializer`, `lh_wstr_view_initializer` (size in bytes, not in `lh_wchar_t`) and `lh_memory_typed_initializer(begin, size, type_size)`; the empty initializers are `(lh_null, 0)`. `lh_str_view_initializer_lit` / `lh_wstr_view_initializer_lit` take the size from the array, as before
- `lh_memory_view_t` is its own `struct lh_memory_view` over `lh_memory_view_fields` instead of a typedef of `lh_memory_view_slice_t`, same layout, and `view.c` does its half-open work itself instead of going through the closed slice. Results stay the same, except that `lh_memory_view_get_ptr` / `_get_value` with `LH_SOFFSET_T_MIN` now fail as out of range instead of overflowing the negation
- Test / bench dependencies updated to the newest releases that still build as C++14: GoogleTest v1.13.0 → v1.16.0; Google Benchmark moved from the `darwin128k/benchmark` fork (v1.7.1 + a `<cstdint>` fix) back to upstream v1.8.5, which no longer needs the fix
- CI pinned: `actions/checkout` v4 → v7.0.1 and `ilammy/msvc-dev-cmd` v1.13.0 by commit SHA; runners `ubuntu-24.04` and `windows-2025-vs2026` instead of `-latest` (the images `-latest` points to today)
- CI runs a `Linux GCC Debug` job, so the contract death tests (`LH_EXPECT_DEATH`) actually run in CI — every other job is Release, where they are skipped; the workflow's token is read-only (`permissions: contents: read`)
- `WINVER` / `_WIN32_WINNT` come from the new CMake cache variable `LH_OS_WINDOWS_VERSION` (default `0x0501`, XP) for C and C++ alike; `scripts/build-windows-legacy.bat` passes `-DLH_OS_WINDOWS_VERSION` instead of overwriting `CMAKE_C_FLAGS`, which used to drop the toolchain's default C flags and leave C++ (the tests) on `0x0501` in the Vista build
- `LH_OS_WINDOWS_VERSION` is checked at configure time (four hex digits, `0x0501` or newer; a typo such as `0x500` or `600` stops CMake) and listed in README's CMake options; `docs/usage-desktop.md` sets `LH_OS_WINDOWS_VERSION` before `add_subdirectory(lh)` and gives the app the same value, instead of adding its own `WINVER` definitions that lh's sources would also get
- CI runs a `Linux GCC no AES-NI` job (`-DLH_SIMD_HAVE_AESNI=0`) so AES's table path stays under the known-answer tests on runners that all have AES-NI; the Build and Test steps take `--config` from the job's build type. README, `cmake/check_simd.cmake` and `lh/config.h` say that `-DLH_SIMD_HAVE_<TIER>=0` skips that probe and turns the tier off
- `lh/crypto/rijndael.h` stops with `#error` when `lh/config.h` does not define `LH_LIBRARY_OPTION_SIMD_HAVE_AESNI`, which `lh_crypto_rijndael_t`'s layout depends on; `rijndael.c` includes `lh/math/ops.h` instead of the `lh/math.h` umbrella and computes the AES-NI round-key offset in one place
- `lh/bit/endian.h` and `lh/char/digit.h` include `lh/assert/runtime.h` instead of the `lh/assert.h` umbrella
- The docs of `lh_str_len`, `lh_str_ptr_len`, `lh_wstr_ptr_len`, the comment in `src/lh/str/cstr.c` and README's safety conventions say that the null / no-terminator checks are contract checks: in Release (no `LH_RUNTIME_ASSERT_ENABLED`) a broken contract is undefined behaviour, and pointer parameters must be non-null even when their size is `0`
- Death tests in `test/src/lh/memory/tree.cpp`, `memory/sized/allocator.cpp`, `util/str/ptr.cpp` and `util/wstr/ptr.cpp` are guarded by `LH_TEST_EXPECT_DEATH_ENABLED` like the rest, so where death tests cannot run they are left out instead of passing with nothing checked
- `scripts/build-linux.sh` and `scripts/build-windows-legacy.bat` no longer take `--shared` / `--static`: they passed `LH_BUILD_SHARED`, which no CMake option reads (lh builds as a static library)
- `LH_EXPECT_DEATH` / `LH_EXPECT_CHECK_DEATH` (`test/include/lh/expect/death.h`) are defined where death tests cannot run too, compiling their statement without running it, so tests that use them without an `LH_TEST_EXPECT_DEATH_ENABLED` guard build with `LH_LIBRARY_OPTION_RUNTIME_TERMINATE_USE_STDLIB=OFF`
- `lh/gl.h` is now a complete umbrella: it also includes `lh/gl/canvas/box.h`, `canvas/web.h`, `display.h`, `display/fields.h`, `gradient/sampler.h`, `gradient/sampler/fields.h`, `gradient/sine.h`, `present.h`, `present/sink.h`, `present/sink/fields.h`, `viewport3d.h`, `web/buf.h`, `web/html.h`, `web/html/attr.h`, `web/js.h`, `web/js/x.h`, `web/page.h`, `web/ws.h`, `web/x.h`, plus `font/roboto.h` when `LH_LIBRARY_OPTION_GL_FONT_ROBOTO` is on and `web/host.h` when `LH_LIBRARY_OPTION_OS` is on
- `lh_byte_ptr` / `lh_byte_cptr` moved to `lh/util/byte/ptr.h`; `lh/byte/ptr.h` stays as a compatibility header that only includes it, and the new `lh/util/byte.h` pulls in the pointer and byte-pointer helpers in one include
- `lh_ptr_of` / `lh_cptr_of` live in `lh/util/ptr.h`; `lh/byte/ptr.h` includes `lh/util/ptr.h` one-way (`lh/util/ptr.h` no longer includes `lh/byte/ptr.h`), breaking the include cycle; files using `lh_byte_ptr` / `lh_byte_cptr` include `lh/byte/ptr.h` directly
- `lh_bit_*` operator macros (`lh_bit_mask`, `_and`, `_disjoint`, `_or`, `_set`, `_xor`, `_not`, `_shl`, `_shr`) moved from `lh/bit.h` to their own `lh/bit/ops.h`; `lh/bit.h` is now a pure umbrella over `lh/bit/bswap.h`, `endian.h`, `ops.h`, `packed.h`, `rotate.h` and `scan.h`. `lh/fs/attr.h`, `lh/fs/perm.h`, `lh/logger/level/flags.h`, `lh/memory/view/slice/flags.h` and `lh/util/type.h` include `lh/bit/ops.h` instead of the umbrella
- Operator macros (arithmetic, comparison / selection, bitwise, overflow checks, `lh_math_div_round`) moved from `lh/math.h` to their own `lh/math/ops.h`; `lh/math.h` is now a pure umbrella and also pulls in `lh/math/floor.h` and `lh/math/rescale.h`. Headers under `lh/math/` include `lh/math/ops.h` instead of the umbrella, which removes the include cycle; `lh/math/div_round.h` is gone (`lh_math_div_round` lives in `lh/math/ops.h`)
- One formula, one place: removed `lh_math_div_round_u32` (it only forwarded to `lh_math_div_round`; pass `lh_u32_t` operands for unsigned semantics); `lh_math_rescale_u32` and `lh_gl_color_blend_channel` now use `lh_math_div_round` instead of open-coding the half-add; new generic `lh_math_slack` / `lh_math_centre_half` (`lh/math/scalar/centre.h`) back both `lh_math_scalar_slack` / `_centre` and `lh_gl_scalar_slack` / `_centre`; the layout cross slot uses `lh_gl_scalar_slack`; `lh_math_size_*` and `lh_math_fsize_*` min / max / min_side share `lh_math_size_pairwise` / `lh_math_size_min_side_of` (`lh/math/size/ops.h`). Results are bit-identical with FPU on and off

- Heavy functions split into the bricks above, same pixels and results with `LH_LIBRARY_OPTION_MATH_FPU` on and off: the layout pass (`layout_run`, 32 locals → `lh_gl_layout_run`, 2), `lh_gl_canvas_fill_box` (21 → 7), `lh_gl_blur_columns` (23 → 2), `lh_gl_canvas_sw_shadow` (19 → 3), `lh_math_mat4_from_quat` (13 → 1), the gradient sampler's table fill (21 → 8) and row / column (13 → 2, 8 → 3, one shared linear walk)
- Layout / text centring and end-align leftover use `lh_gl_scalar_centre` / `lh_gl_scalar_slack` (`lh/gl/layout`, `lh/gl/text/align`, `lh/gl/text/line`, justify-center lead); blur / shadow / radius coverage use `lh_math_div_round`; gradient length and byte clamp use `lh_math_abs` / `lh_math_clamp`; radius max and insets shrink use `lh_gl_size_min_side` / `lh_gl_scalar_slack`
- `lh_gl_scalar_trunc` (`lh/gl/scalar.h`): on the int path (`LH_LIBRARY_OPTION_MATH_FPU` off) it is now a force-inline copy in the header, so call sites pay no function call in Debug or without LTO; same signature, null check and address-takeable; the float path stays an exported function. Covered by new tests in `test/src/lh/gl/scalar.cpp`
- Pure forward wrappers no longer assert `out` themselves when the function they forward it to already does (40 functions in `lh/math`, `lh/memory`, `lh/str`, `lh/wstr`, `lh/os`, `lh/runtime`, `lh/werror`, `lh/timestamp`, `lh/gl`); a null `out` is still caught, by the callee
- `lh_math_mat4_mul_vec4`, `lh_math_mat4_mul`, `lh_math_quat_rotate` and `lh_math_quat_nlerp` use fewer temporaries (10 → 1, 5 → 1, 7 → 2, 4 → 2), built from `lh_math_vec4_madd` / `lh_math_vec3_madd`; `lh_math_mat4_mul` stays safe when `out` is where `a` or `b` came from

- `lh/float/*` (`lh_float_sqrt`, `lh_float_sin_cos`, `lh_float_floor_to_int`, `lh_float_ceil_to_int`) became public functions in `.c` with headers in `include/lh/float/`
- `lh/float` moved to `lh/math/float`; `lh_float_sqrt`, `lh_float_sin_cos`, `lh_float_floor_to_int`, `lh_float_ceil_to_int` renamed to `lh_math_float_sqrt`, `lh_math_float_sin_cos`, `lh_math_float_floor_to_int`, `lh_math_float_ceil_to_int`
- `lh_math_vec2/3/4_dot`, `_length_sq` and `_length` compute through `lh_math_view_*` over the vector components (same results, bit for bit)
- RGB565 and ARGB8888 alpha blending without SSE (ARM) works on words: two channels per multiply in `0x00FF00FF` lanes, an exact divide-free `/255`, `SMLAD` on cores with the DSP extension, and RGB565 pixels are processed in pairs (two 16-bit accesses, which the compiler may merge); results unchanged bit for bit
- Window backends (Win32, X11) and the web host hand every input over as one `lh_os_input_event_t`; wheel distances are 1/120 notch, positive up / left, and the backends no longer turn Shift+wheel sideways (the recognizer does when configured). The web host's `input` hook takes the window sink's signature, so one handler serves both; without it every event goes to `lh_gl_view_input`, which scrolls `LH_GL_VIEW_WHEEL_STEP` per notch toward where the wheel turned (the old fallback passed the notch count straight to `lh_gl_view_wheel`, one unit the wrong way)
- X11 keeps auto-repeat: the release X sends between repeats is dropped and the press after it is flagged `LH_OS_INPUT_FLAG_REPEAT`, instead of the press arriving as a fresh one
- `lh_gl_view_input` scrolls a wheel notch by the system's step (`lh_os_input_get_wheel_step`, asked once a wheel event) instead of a fixed `LH_GL_VIEW_WHEEL_STEP`; the constant is now the fallback for builds without `LH_LIBRARY_OPTION_OS`, `#ifndef`, and defaults to `LH_OS_INPUT_WHEEL_STEP_DEFAULT` (still 40). A Windows user with 6 lines a notch now scrolls 80 units, one with scrolling turned off none. The web host's view scrolls by the host machine's step too
- `lh_os_window_fields` takes a fourth parameter, the controller type; `lh_os_window_get_pressed_buttons` keeps the mask of pointer 0 (the mouse) only, so a touch contact no longer overwrites it
- The web host without an `input` hook reaches the view through its own `lh_os_controller_t` instead of calling `lh_gl_view_input` directly: the same events, with the recognizer's Shift+wheel sideways (the default config)
- `lh_gl_view_input` follows every pointer below `LH_OS_INPUT_POINTER_MAX`, not only pointer 0; `pointer_cancel` ends that pointer's press only (`lh_gl_view_cancel_pointer`), `focus_out` and `lh_gl_view_cancel` end all of them. `lh_gl_view_press` / `_move` / `_release` stay, as pointer 0. A release is a click only over the entity its press went down on (it used to click whatever was under the release point)
- `lh_gl_view_fields` takes a fifth parameter, the pointer slot type, and holds `pointers[LH_OS_INPUT_POINTER_MAX]` instead of `grab`, `grab_offset`, `pressed`, `dragged`, `target`, `drag`, `press_point` and `last_point`; `velocity` is now only the glide's. The pointer bricks take the slot: `lh_gl_view_start_pointer`, `lh_gl_view_press_on`, `lh_gl_view_grab_thumb`, `lh_gl_view_drag_thumb`, `lh_gl_view_drag_content` and `lh_gl_view_finish_gesture` gain an `lh_gl_view_pointer_t *pointer` parameter; `lh_gl_view_track` and `lh_gl_view_is_past_threshold` are replaced by `lh_gl_view_pointer_track` and `lh_gl_view_pointer_is_past_threshold`; `lh_gl_view_reset_pointer` clears every slot
- `lh_os_input_sink_fn` / `_cb` (`lh/os/input/sink/fn.h`) take the object first, like `lh_memory_allocator_alloc_fn` and `lh_io_reader_read_fn`: `(lh_self_ptr self, const lh_os_input_event_ptr event)`, where `self` is the context the sink was given (`lh_os_window_set_on_input`, `lh_os_input_queue_drain`, `lh_os_input_recognizer_feed` / `_update` / `_reset`, the web host's `ctx`); `lh_os_controller_sink` follows. A sink written as `(event, context)` swaps its parameters
- Window corner math and the Win/POSIX input mask folds go through `lh_math_*` / `lh_bit_*` (same results; no raw `&` / `|` / `>>` on those paths)
- `lh_wchar_case_pair_t` (`lh/wchar/case/pair.h`) holds two `lh_wchar_t` instead of two `lh_uchar32_t`, like `lh_char_case_pair_t` holds `lh_char_t`: 4 bytes a row instead of 8 on a 16-bit `wchar_t` (Windows), unchanged on a 32-bit one. The supplementary-plane rows (above `0xFFFF`) of the fold table and of the sparse case-map tables are compiled only when `LH_WCHAR_T_MAX > 0xFFFF`; a 16-bit `wchar_t` never reached them, so `lh_wchar_fold_case` and `lh_wstr_ptr_to_lower` / `_to_upper` give the same results. With `LH_LIBRARY_OPTION_WSTR_CASE_MAP_USE_TABLE` `OFF` the case maps now take about 9.5 KB instead of 23 KB on Windows

### Removed

- `lh/os/loop.h` (`lh_os_loop_*`, `lh/os/loop/{step,wait,wake}`): moved to
  `lh/exec/loop.h` as `lh_exec_loop_*` — the worker loop is execution, not
  world. Same functions, same behaviour; rename the prefix and the include.
  `lh_os_logger_queue_t` uses it under the new name.
- `lh/os/worker.h` (`lh_os_worker_t`, `lh_os_worker_job_t`, `lh/os/worker/*`):
  the bounded serial worker. `lh/exec` does its job — `lh_exec_thread_t` runs
  the tasks on one thread, `lh_exec_mailbox_t` bounds them and delivers
  `complete` / `destroy` on the owner's thread — and Authum's tasks, its only
  user, moved onto it. `docs/subsystems/worker-queue.md` is now `spsc.md`.
- The string-built web DSL: `lh/gl/web/html.h` (`lh_gl_web_html_*`, with
  `html/attr.h` and `html/kind.h`), `lh/gl/web/js.h` (`lh_gl_web_js_*`
  statement emitters taking code strings), `lh/gl/web/x.h` and
  `lh/gl/web/js/x.h` (`lh_gl_web_x_*` expressions, with `x/kind.h`). Use
  `lh/web/xml/` (HTML dialect) and `lh/web/js/node.h` with their writers.

- The `[begin, end)` forms of `lh_memory_view_*` and `lh_memory_bounds_*` (`_equals_of`, `_contains_of`, `_overlaps_of` and their `_range` aliases; `_find_range`, `_rfind_range`, `_compare_range`, `_rcompare_range`, `_copy_range`, `_move_range`, `_fill_pattern_range`; `_take_first`, `_take_last`, `_between`), `lh/memory/raw.h` (`lh_memory_raw_*`, pointer-pair byte operations) and `lh/util/memory.h`'s `lh_memory_bytes_*` (a second word-at-a-time kernel beside `lh_memory_std_*`). The view-operand forms, `_by_size` operand forms, `from_begin` / `from_end` / `from_offset` and the std kernel cover them

- `lh/str/view/fields.h` and `lh/wstr/view/fields.h` (`lh_str_view_fields`, `lh_wstr_view_fields`): nothing used them — both views are typedefs of `lh_memory_view_t`
- `lh_memory_bounds_make_v`, `_make_by_size`, `_make_empty` and the out-parameter `lh_memory_bounds_return_v` / `_return_by_size` / `_return_empty` they had turned into: the same as `lh_memory_bounds_init` / `_init_by_size` / `_init_empty` with the arguments reordered. `lh_memory_bounds_from_*`, `_take_*`, `_drop_*`, `_trim` and `_between` write straight into `out` through the view functions, so nothing turns a read-only view back into writable bounds
- `lh_memory_bounds_allocated_get_size` (`lh/memory/bounds/allocated.h`): it only existed to get `0` for uninitialized bounds past the validating `lh_memory_bounds_get_size`, which now returns the stored `0` itself
- Endpoint flags and direction, which `begin` + `size` has no use for: `lh_memory_view_get_flags`, `_get_direction`, `_is_initialized`, `_is_forward`, `_is_backward` and the same `lh_memory_bounds_*` functions, and the types `lh_memory_view_slice_flags_t` / `lh_memory_view_slice_direction_t` with their `lh_memory_view_slice_flags_*` / `_direction_*` values and headers `lh/memory/view/slice/flags.h` / `direction.h`. Use `_is_uninitialized` and `_is_valid`
- `lh_memory_bounds_slice_t` (`lh/memory/bounds/slice.h`, with `slice/fields.h` and `slice/initializer.h`) and all of its `lh_memory_bounds_slice_*` functions, and `lh_memory_bounds_to_slice`: a closed mutable slice nothing in the library used. `lh_memory_bounds_t` is now its own `struct lh_memory_bounds` over `lh_memory_bounds_fields`, same layout
- `lh_memory_view_slice_t` (`lh/memory/view/slice.h`, with `slice/fields.h` and `slice/initializer.h`) and all of its `lh_memory_view_slice_*` functions, and `lh_memory_view_make_slice`: the closed `[first, second]` form has no empty value in place, so every half-open caller had to special-case `[x, x)`; `lh_memory_view_t` and `lh_memory_bounds_t` cover the same ground
- The per-event window input API, replaced by one input sink (`lh_os_window_set_on_input`), with no deprecation period: `lh_os_window_set_on_press`, `_set_on_move`, `_set_on_release`, `_set_on_wheel`, `_set_on_key`, `_set_on_text`, `_set_on_click`; `lh_os_window_on_native_press`, `_on_native_move`, `_on_native_release`, `_on_native_wheel`, `_on_native_key`, `_on_native_text`, `_on_native_click`; the callback types `lh_os_window_on_{press,move,release,wheel,key,text,click}_fn` / `_cb` with their headers `lh/os/window/on/{press,move,release,wheel,key,text,click}/fn.h` and `cb.h`; and the fourteen `on_*` / `on_*_context` fields of `lh_os_window_t`. A window click was never fired by any backend; the click is made by `lh_gl_view_release`, as before
- The `press`, `release`, `wheel`, `key` and `text` hooks of `lh_gl_web_host_hooks_t` (`lh/gl/web/host.h`), replaced by one `input` hook
- `lh/uchar.h` with `lh_uchar16_t` / `lh_uchar32_t`: nothing used them once `lh_wchar_case_pair_t` moved to `lh_wchar_t`. Use `lh_u16_t` / `lh_u32_t` (`lh/numeric/fixed/types.h`)

### Fixed

- Out-of-bounds reads found by AddressSanitizer: `lh_memory_scan` / `lh_memory_scan_step` read whole blocks past their match (the strlen-style page-safe walk), and `lh_memory_bytes_eq_cstr` (behind `lh_str_ptr_equals`) read machine words past the NUL. A sentinel scan now reads nothing past its match, and C-string equality goes byte by byte; a scan of known length still takes `lh_memory_std_find` and the block walk

- 32-bit Unix builds define `_FILE_OFFSET_BITS=64`: `readdir()` / `stat()` failed with `EOVERFLOW` on file systems with 64-bit inode numbers (XFS inode64, btrfs, NFS, WSL drvfs), so `lh_os_fs_dir_read` returned an error on the first entry and a directory looked empty

- `lh_os_controller_update` on a disabled controller advanced the recognizer and then dropped the gesture, so a long press that came due while muted was lost and the later release was no click. It now leaves the recognizer where it is, as `lh_os_controller_feed` does; `update_cb` still runs. A window does not keep a timer armed for a deadline that controller cannot meet yet
- A Win32 touch or pen contact gave its pointer id back before the up or cancel was delivered. A handler that pumped messages could hand that id to the next contact, and the outer up released the new one. The id is freed after `lh_os_window_on_native_input` returns
- Roboto copyright year in `lh/gl/font/roboto.h`, `src/lh/gl/font/roboto.c` and the `scripts/README.md` font example: 2015, matching the font file (was 2011)
- Building with `LH_LIBRARY_OPTION_MATH_FPU=ON` failed: `lh_gl_scalar` (a literal-only macro that pastes `e0f`) was given variables and calls in `lh/gl` and its tests; those sites now use the new `lh_gl_scalar_of` (`lh/gl/scalar.h`), a cast for any arithmetic expression on both paths. `lh_gl_view_t::whole_count` and its loop index are `lh_u32_t` instead of `lh_gl_scalar_t` (a float cannot index an array)
- `lh_gl_point_to_point` / `lh_gl_point_from_point` and `lh_gl_rect_to_rect` / `lh_gl_rect_from_rect` take an out-parameter on the `MATH_FPU=OFF` path too, matching the float path
- `test/src/lh/os/serial.cpp` called `lh_os_serial_get_stream` with its old by-value signature
- With `LH_LIBRARY_OPTION_MATH_FPU=ON`, alignment and layout landed on half pixels where the int path truncates (centring in `lh_gl_text_align_get_origin` and `lh_gl_text_line_get_shift`, `justify` center / space-*, fill shares by weight and the cross room shared between wrapped lines in `lh/gl/layout`). Those divisions now go through the new `lh_gl_scalar_trunc` (`lh/gl/scalar.h`), which drops the fraction toward zero on the float path and copies on the int path, so both paths place the same pixels

## [0.3.0] - 2026-09-14

### Added

- Read-only closed-byte-slice type `lh_memory_view_slice_t` (`lh/memory/view/slice.h`) with full API: unpack, flags, direction, size, containment, offset distance, overlap, alignment checks, indexed byte access, and slicing
- Supporting headers for view slice: `lh/memory/view/slice/direction.h`, `flags.h`, `fields.h`, `initializer.h`
- `lh/attribute/static.h` and `lh/compiler/attribute/static.h` — static attribute helpers
- `lh/str/view/initializer.h` — brace-enclosed initializer macros for `lh_str_view_t`
- String view search API: `lh_str_view_find_char`, `lh_str_view_find`, `lh_str_view_rfind` (with optional case-ignore flag)
- String view character-set search: `lh_str_view_find_of`, `lh_str_view_rfind_of`, `lh_str_view_find_not_of`, `lh_str_view_rfind_not_of`
- String view comparison API: `lh_str_view_compare`, `lh_str_view_rcompare`, `lh_str_view_equals` (with optional case-ignore flag)
- `lh_str_view_find_null_terminator`, `lh_str_view_is_null_terminated` — null-terminator detection
- `lh_str_view_clear`, `lh_str_view_swap` — mutating helpers for string views
- Raw string character-set search: `lh_str_ptr_find_of_chars`, `lh_str_ptr_rfind_of_chars`, `lh_str_ptr_find_not_of_chars`, `lh_str_ptr_rfind_not_of_chars`
- Member-offset utility macro (`lh_offset_of`) for compile-time layout checks
- Runtime check option (`LH_LIBRARY_OPTION_RUNTIME_CHECK_REF`) to enable null-pointer checks in `lh_runtime_check_ref`
- Bounds convenience/fallback APIs: `lh_memory_bounds_init_by_empty`, `lh_memory_bounds_make_by_empty`, `lh_memory_bounds_make_or_empty`, and `lh_memory_bounds_slice_or_empty`
- Expanded test coverage for bounds validated and fallback flows (`*_v`, `*_or_empty`, slice geometry and death cases)
- Subsystem detection macros for Windows-specific visibility attributes (`lh/subsys.h`)
- Macro utilities (`lh/util/arg.h`): `lh_arg_concat` for token concatenation, `lh_arg_get_count` for variadic argument counting (1-10)
- Runtime assertion macros (`lh/assert.h`): `lh_assert_runtime`, `lh_assert_runtime_if`, `lh_assert_runtime_ifn`, `lh_assert_runtime_ref` — conditional throw with three variants (code only, message only, code + message)
- Raise dispatch (`lh/runtime/raise.h`): `lh_runtime_raise` macro with auto-detecting argument pattern via `_Generic`
- Size-aware string comparison (`lh/str/view.h`, `lh/util/wstr/ptr.h`): `lh_str_ptr_compare_size`, `lh_wstr_ptr_compare_size` for length-bounded comparison
- Wide string search functions: `lh_wstr_ptr_find_char`, `lh_wstr_ptr_find`, `lh_wstr_ptr_rfind`, `lh_wstr_ptr_compare`, `lh_wstr_ptr_equals`, with case-fold support
- Doxygen documentation for internal macro implementations (raise.h, assert.h, arg.h, fields.h)
- New growable typed array `lh_vector_t` (`lh/vector.h`): `lh_vector_init`/`deinit`, `push_back`/`push_back_of`, `insert`/`insert_of`, `erase`, `pop_back`, `reserve`, `clear`, a capacity growth policy (`lh_vector_get_grown_capacity`), and accessors (`get_size`, `get_capacity`, `get_data`, `get_ptr`, `get_begin`/`get_end`, `get_type_size`, `get_typed`/`get_typed_as_const`, `is_empty`, `is_valid_index`)
- `lh_str_t` (`lh/str.h`), an owning growable NUL-terminated string built on `lh_vector_t`: `lh_str_init`, `lh_str_deinit`, `lh_str_clear`, `lh_str_push_back`, `lh_str_append`, `lh_str_as_view`, `lh_str_get_data`/`get_size`, `lh_str_is_empty`
- `lh_memory_typed_t` (`lh/memory/typed.h`) and `lh_memory_typed_allocated_t` (`lh/memory/typed/allocated.h`): a byte range paired with an element type size, layered under `lh_memory_bounds_t`/`lh_vector_t` — indexed get/set, value-copy and value-swap helpers, retype, assign/swap, offset-from-index and index-from-offset lookups, and range-bounds retrieval
- Level-filtered logger (`lh/logger.h`): `lh_logger_init`/`init_of`, `lh_logger_pack`/`unpack`/`set`/`deinit`, per-level callback slots (`lh_logger_get_emit_cb`/`get_context`/`get_flags`), `lh_logger_log`/`lh_logger_log_v`, and level shortcut macros `lh_logger_debug`/`info`/`notice`/`warning`/`error`/`critical`/`alert`/`emergency`
- IO abstraction (`lh/io/`): callback-based `lh_io_reader_t`/`lh_io_writer_t` and a unified `lh_io_stream_t` combining both
- `lh_net_ip4_t` IPv4 address type (`lh/net/ip.h`): make/set/assign/parse/format/pack/unpack/equals, octet access, `is_loopback`/`is_private`
- `lh_net_port_t` parsing (`lh/net/port.h`)
- Generic socket address type `lh_net_socket_addr_t` (`lh/net/socket/addr.h`) with an IPv4 backing (`lh/net/socket/addr/ip4.h`)
- `lh_os_net_socket_t` (`lh/os/net/socket.h`): a blocking TCP/UDP client socket — init/open/connect/send/recv/close, plus handle/reader/writer/stream accessors
- Integer formatting: `lh_str_ptr_format_uint`, `lh_str_ptr_format_sint` (`lh/str/format/uint.h`, `sint.h`)
- Hex formatting/parsing: `lh_str_ptr_format_hex`, `lh_str_ptr_parse_hex` (`lh/str/format/hex.h`, `lh/str/parse/hex.h`)
- Byte-buffer formatting: `lh_str_ptr_format_bytes_hex`, `lh_str_ptr_format_bytes_hex_dump` (`lh/str/format/bytes.h`)
- Text formatting: `lh_str_ptr_format_text`/`_v` (`lh/str/format/text.h`)
- Header-only, force-inline decimal parsing: `lh_str_ptr_parse_uint` (`lh/str/parse/uint.h`)
- String splitting (`lh/str/split/next.h`): `lh_str_ptr_split_next`, `lh_str_ptr_find_of_char`
- Byte swap (`lh/util/bit/bswap.h`): `lh_bit_bswap_u16`/`u32`/`u64`
- Endian pack/unpack (`lh/util/bit/endian.h`): `lh_bit_pack_be16`/`le16`/`be32`/`le32`/`be64`/`le64` and matching `unpack_*`
- Bit rotate (`lh/util/bit/rotate.h`): `lh_bit_rotate_left`/`right_u32`/`u64`
- Bit scan (`lh/util/bit/scan.h`), extracted as a shared, header-only force-inline primitive: `lh_bit_scan_forward`/`reverse_u8`/`u16`/`u32`/`u64`
- Hex-digit helpers (`lh/char/xdigit.h`): `lh_char_is_xdigit`, `lh_char_to_xdigit`, `lh_char_from_xdigit`, `lh_char_xdigit_accumulate`, `lh_char_ord`/`ord_to`
- Runtime SIMD feature detection (`lh/cpu/simd.h`): `lh_cpu_simd_has_sse2`/`has_ssse3`/`has_avx2`
- CPU vendor detection (`lh/cpu/vendor.h`): `lh_cpu_vendor_is_intel`/`is_amd` (standalone utility, not currently wired into `memory/std.c`'s dispatch)
- `lh/compiler/cpu.h`: `lh_compiler_cpu_has_feature`, a portable wrapper around `__builtin_cpu_supports`
- `lh/compiler/arch.h` / `lh/compiler/arch/family.h`: `LH_COMPILER_ARCH_8/16/32/64` width constants and `LH_COMPILER_ARCH_FAMILY_IS_X86`/`_ARM`
- SSE2/SSSE3/AVX2 tiered, runtime-dispatched SIMD kernels for `lh_memory_std_copy`, `copy_rev`, `rcopy`, `set`, `compare`, `rcompare` (`lh/memory/std.h`)
- A size-gated REP MOVSB path for `lh_memory_std_copy` (MSVC `__movsb` intrinsic / GCC-Clang inline `rep movsb`)
- SSE2 non-temporal streaming stores for large copies, and prefetching ahead of the copy cursor, both above tunable size thresholds
- CMake-tunable SIMD thresholds (`LH_LIBRARY_OPTION_MEMORY_STD_SIMD_MIN_THRESHOLD`, `_SET_THRESHOLD`, `_DIRECT_DISPATCH_THRESHOLD`, `_STREAM_THRESHOLD`, `LH_LIBRARY_OPTION_MEMORY_STD_GCC_REP_MOVSB_THRESHOLD`, `_PREFETCH_TRIGGER`, `_PREFETCH_DISTANCE`, `LH_LIBRARY_OPTION_ALGORITHM_COMPARE_BLOCK`), plus a compile-time SIMD probe (`cmake/check_simd.cmake`) recording `LH_LIBRARY_OPTION_SIMD_HAVE_{SSE2,SSSE3,AVX2}`
- Compiler-portable force-inline attribute macro (`lh/attribute/force_inline.h`, `LH_ATTRIBUTE_FORCE_INLINE`)
- `lh_foreach` (`lh/foreach.h`): a generic "iterate n elements, bind each to a name" `for`-loop header macro
- Rijndael/AES block cipher (`lh/crypto/rijndael.h`, `lh/crypto/rijndael/mode.h`)
- SHA hashing (`lh/crypto/sha.h`, `lh/crypto/sha/kind.h`)
- Const accessors for exception/error/origin retrieval: `lh_exception_get_error_as_const`, `lh_exception_get_origin_as_const` (and catch-stack equivalents)
- Google Benchmark-based microbenchmark harness under `bench/` (opt-in via `LH_BUILD_BENCH`), covering `memory/std`, bounds, typed, view, vector, allocator, net, and str/wstr pointer operations

### Changed

- `lh_str_ptr_size` renamed to `lh_str_ptr_get_size` for naming consistency with the `get_` prefix convention
- `lh_memory_view` slice methods now delegate geometry to `lh_memory_view_slice`
- Slice flags and direction types (`lh_memory_view_slice_flags_t`, `lh_memory_view_slice_direction_t`) unified and shared between bounds/slice and view/slice layers
- Rename `is_back` parameter to `from_back` for consistency across memory and string APIs
- Rename memory accessors with 'value' suffix: `get_front`/`get_back` → `get_front_value`/`get_back_value` in view and str/view modules
- Enhanced death.h documentation clarifying the role of `LH_LIBRARY_OPTION_RUNTIME_CHECK_REF` in enabling null-pointer death tests
- Runtime assertions (`lh_assert_runtime_*`) replaced direct `lh_runtime_throw` calls in internal functions for consistency
- Collapsed duplicate `*_multiple_of`/`is_multiple_of` and `*_aligned_is_begin_aligned`/`is_begin_aligned` alias pairs into single `is_multiple_of` / `is_begin_aligned` names across `lh_memory_bounds_t`, `lh_memory_bounds_slice_t`, `lh_memory_view_t`, and `lh_memory_view_slice_t`, for a consistent `is_` prefix on boolean predicates
- Memory bounds/view/typed/vector model went through a full internal rewrite that stores size instead of end pointers, with the element count cached on `lh_memory_typed_t`/`lh_vector_t` instead of re-derived from the byte range on every call; `lh_memory_bounds_allocated_t` is now a thin typedef marker over `lh_memory_bounds_t` rather than a distinct layout
- Broad internal renames for naming-convention consistency across the CPU/SIMD/bit-scan/compiler layers (e.g. `lh_cpu_has_sse2`/`avx2` → `lh_cpu_simd_has_sse2`/`avx2`; `compiler/cpu/supports.h` flattened into `lh/compiler/cpu.h`), and consistent use of `lh_cast_static`/`lh_uchar_t` in place of raw casts/`unsigned char` in the CPU-detection and socket code
- Unicode case-map generator now derives `src/lh/util/str/case/map.c` directly from `UnicodeData.txt` instead of hand-transcribing it, and shares its Unicode-data parsing between the narrow and wide-char generators
- `lh_str_ptr_to_lower`/`_to_upper` sped up via an optional dense 256-entry table (`LH_LIBRARY_OPTION_STR_CASE_MAP_USE_TABLE`, ~10.7x when on); `lh_wstr_ptr_to_lower`/`_to_upper` sped up via an optional two-level BMP block table (`LH_LIBRARY_OPTION_WSTR_CASE_MAP_USE_TABLE`, ~12.8x when on)
- `lh_net_ip4_format`/`lh_net_socket_addr_format` and `lh_vector_get_ptr` optimized to cut redundant work on the hot path
- README updated to document the SIMD/CPU/bit-scan work and the new IO/networking features

### Fixed

- `lh_memory_std_copy` under MSVC was 6-15x slower than GCC due to byte-at-a-time codegen
- `lh_net_ip4_socket_addr_format` (like `lh_net_ip4_format`) was going through the printf engine instead of formatting directly
- Wide string literal macro fixed to avoid an MSVC C5104 warning; character case-mapping initialization order fixed
- `__builtin_cpu_supports` boolean-normalization bug fixed while adding SSSE3 detection (a non-zero-but-not-1 return value was being treated as false)

### Removed

- `lh/memory/bounds/state.h` — state flags consolidated into the view/slice layer
- Standalone `lh/memory/bounds/slice/direction.h` and `lh/memory/bounds/slice/flags.h` — replaced by shared `lh/memory/view/slice/direction.h` and `flags.h`

## [0.2.0] - 2026-04-20

### Added

- GitHub Actions CI workflow for Linux (GCC/Clang) and Windows (MSVC) builds with tests.
- CTest registration for the `lh_test` executable (`enable_testing()` + `add_test(...)`).
- GoogleTest coverage for `lh/memory/std` byte helpers (`copy`, `copy_rev`, `rcopy`,
  `move`, `set`, `compare`, `rcompare`) under mirrored test path `test/src/lh/memory/std.cpp`.
- Portable wide character type (`lh_wchar_t`) and related headers; `lh/uchar.h` for Unicode
  scalar-width aliases.
- Non-owning memory **ranges**, **views**, and **string views** with iteration, slicing,
  find/compare/move/set helpers; aligned pointer grid macros (`lh_ptr_align_up_grid`, …).
- Interval arithmetic macros, pair-field terminology for bounds, and **binary search** helpers
  (`lh_interval_ropen_binary_search`, …) used by generated Unicode tables.
- `lh_wchar_case_pair_t` for code-point mapping pairs; **case folding** for a single wide
  character (`lh_wchar_fold_case`, table in `src/lh/util/wchar/case/fold.c`) and **simple
  case mapping** over wide buffers (`lh_wstr_ptr_to_lower`, `lh_wstr_ptr_to_upper`, table in
  `src/lh/util/wstr/case/map.c`). Regenerate from UCD via `tools/gen_wstr_case_fold.py` and
  `tools/gen_wchar_case_map.py` (defaults write those paths).
- Raw C string helpers: substring, equality, starts/ends with, fill with a repeating pattern.
- Wide-string helpers: content checks, equality, prefix/suffix, fill with wildcard, optional
  case fold for comparisons where applicable.

### Changed

- Moved `ptr.h`, `type.h`, `bit.h`, and `math.h` to `lh/util/` with include guards
  `LH_UTIL_PTR_H`, `LH_UTIL_TYPE_H`, `LH_UTIL_BIT_H`, and `LH_UTIL_MATH_H`.
  Replace `#include <lh/ptr.h>` (and the other three) with `#include <lh/util/…>`.
- Documentation terminology aligned for pointer aliases (`lh_ptr` and `lh_void_ptr`).
- CI now runs tests through `ctest` instead of direct test binary execution.
- Improved English comments in root/test/docs CMake files for clearer build configuration docs.
- Added `LH_ENABLE_RELEASE_MAX_OPT` (default `ON`) to optionally enable aggressive
  `Release`-only optimization flags and best-effort IPO/LTO for the `lh` target.
- IPO/LTO unsupported toolchains now produce a concise status line instead of verbose
  probe output during configure.
- Wide-character **case fold** and **simple case map** sources reorganized under
  `src/lh/util/wchar/` and `src/lh/util/wstr/`; string comparison helpers refactored for
  clearer pointer use; `lh_memory_view` APIs use `lh_ptr` instead of `lh_void` where
  appropriate for readability and consistency.

### Fixed

- `lh_memory_view_init_by_size` now avoids non-portable `void*` arithmetic (MSVC-compatible).
- Runtime terminate path is hardened with a guaranteed non-null default/fallback callback.
- GoogleTest CRT configuration on MSVC now matches project runtime to prevent `/MT` vs `/MD` link errors.

## [0.1.0] - 2026-04-05

### Added

- Portable fixed-width integer types (`lh_uint_t`, `lh_sint_t`, `lh_ushort_t`, `lh_sllong_t`, …)
- Character types with explicit signedness (`lh_uchar_t`, `lh_schar_t`)
- Boolean type (`lh_bool_t`)
- Void aliases (`lh_void`, `lh_void_ptr`)
- Compiler detection: type (Clang / GCC / MSVC), version, target OS, C++ mode
- `extern "C"` guards via `LH_COMPILER(EXTERN_C_BEGIN)` / `LH_COMPILER(EXTERN_C_END)`
- Constructor / destructor and other attribute helpers (`LH_ATTRIBUTE`, …)
- Type-safe cast macros: `lh_cast_static`, `lh_cast_reinterpret`
- Pointer helpers: `lh_ptr_of`, `lh_cptr_of`, and related macros
- String pointer aliases: `lh_str_ptr`, `lh_str_cptr` (`lh/str/ptr.h`)
- Compound-literal initializer macros (`lh/initializer.h`: `lh_initializer`, `lh_initializer_of_type`, …)
- Structured errors: `lh_error_t` with `lh_error_code_t` and `lh_error_desc_t` (`lh/error/desc.h`, alias of `lh_str_cptr` today)
- Exception value type `lh_exception_t`, debug `lh_exception_origin_t`, initializers under `lh/exception/`
- Runtime exception path: catch stack, throw / rethrow macros (`lh/runtime/…`)
- Non-owning memory views/ranges and numeric interval helpers
- `lh_version_t` and `lh_get_version()` (`lh/lh.h`)
- `LH_LIBRARY_OPTION_*` build-time options in generated `lh/config.h` (thread-local, terminate handler, catch-stack depth, …)
- `LH_OPTION_ON` / `LH_OPTION_OFF` symbolic constants for feature toggles
- CMake build with `LH_BUILD_SHARED`, `LH_BUILD_DOCS`, `LH_BUILD_TESTS`, optional Doxygen + Graphviz (`LH_DOCS_GRAPHS`)
- Tracked `include/lh/config.h` for manual builds; CMake emits a generated `lh/config.h` on the build include path so it overrides by order
- Doxygen documentation; GoogleTest-based test target

### Changed

- String-related public headers live under `lh/str/` (replacing the former `lh/string/` path)
- Generic initializer macros moved from `lh/initializer/initializer.h` to `lh/initializer.h`
- Error APIs use `lh_error_desc_t` for description pointers instead of hard-coded `const char *`

### Removed

- `LH_COMPILE_OPTION_*` layer (`compile_option.h`, related CMake modules): optimization, debug symbols, `NDEBUG`, and LTO are expected from the toolchain / CMake flags, not the public lh API
