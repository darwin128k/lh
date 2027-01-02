# LH — concept and rules

Read this before changing anything in LH. These rules are not suggestions:
they are the owner's standing requirements, repeated in every session.
When a rule and existing code disagree, the code is the debt — follow the rule
and name the debt to the owner.

## What LH is

LH is a box of bricks. Each brick is a small, public, separately testable
piece: a type, a function, a macro kernel. Bricks do not know about each
other's purpose; a mechanism (an allocator, a parser, a socket loop) is the
*composition* of bricks, never a monolith that re-implements them.

More public API is better than less: many small bricks, including the
unchecked fast forms (no suffix) and the validating ones (`_v`), are fine — a
caller who misuses them owns the consequence. Hidden implementation is what we
avoid.

### The tree: data, execution, world

The tree holds three natures, each in its own place
(`docs/design/execution.md`):

- **`lh/core/` — data.** Everything that stands on its own: types, numeric,
  memory, strings, containers, atomics, json / xml, compression, crypto, paths
  and addresses as data. Call it, get the result: no waiting, no threads, no
  operating system. A core header never includes anything outside `lh/core/`.
- **Execution** — threads, waiting, queues of work (being designed; today it
  is spread over `lh/os/`).
- **`lh/os/` — the world.** Files, sockets, windows, input, the module
  loader: operating-system resources, built on `lh/core/`.

The web host is a composition over all of them. A subject can
live in two parts: `lh/core/sql/` says what a database, a driver and a
statement are; `lh/os/sql/` holds the drivers that reach a real database.
`lh/core/spsc.h` and `lh/core/atomic/` are data too: they wait for nothing,
and the execution part is built on them.

### Contracts: LH says what it needs, a backend fills it

> The owner (2026-11-17): "LH must be contracts — bricks: use this if you
> want, use that if you want; the backends have to fit our contracts. LH is
> cross-platform: what difference does the OS make to us — even with no OS
> it has to be light."

- Whatever needs something from below — a window, a loop, a clock, a display —
  states it as a **contract**: a table of slots (function types plus the
  backend's context), with every optional slot saying what happens without it.
  The models in the tree: `lh_os_window_backend_t`, `lh_os_app_backend_t`.
- A **backend fills the table**: Win32, X11, AppKit, a board with no operating
  system, a test's fake, a host's own (SDL, wasm, a remote). LH does not know
  which one it got. The platform's own calls stay below, in
  `components/os/src/lh/os/system/<backend>/` (section 0.2); the table over them is one more
  brick.
- **No `#if` draws the line between "with an OS" and "without one"** in the
  portable code. A configuration option decides only which backends are
  *built*, never what the portable code *is*. Portable code that needs an
  `#if LH_LIBRARY_OPTION_OS*` to compile is missing a contract.
- **Slots start empty, the host installs the table.** LH ships its system
  backend as a brick and installs nothing by default; using a part without
  its backend is a checked failure, not a silent default.
- Every brick is optional: a host takes the contract and the bricks it wants
  and leaves the rest.

## 0. LH uses its own bricks — first rule

> The owner: "Why did we create all these wrappers at all, if nobody uses
> them — not even LH itself?"

A brick that exists and is not used where it applies is a defect of the code
that bypasses it, not an optional nicety. LH itself is the first user of
every brick.

- Before writing any line, search LH for the brick that already does it:
  named characters (`lh/core/char/map.h`), character classes (`lh/core/char/*`),
  set membership (`lh_str_ptr_contains_char`), sub-views
  (`lh_str_view_from_offset`), trimming, number formatting and parsing
  (`lh/core/str/format/*`, `lh/core/str/parse/*`), digit conversion
  (`lh_char_to_digit` / `lh_char_from_digit`), min / max / abs (`lh/math`),
  overflow (`lh_interval_*_is_*_overflow`), memory kernels, casts.
- A hand-written loop, `switch`, range test or literal that duplicates a brick
  is replaced by the brick — in the file being edited and, per section 8,
  everywhere else it occurs.
- **Operators are not bricks; meanings are** (owner, 2026-11-11). A plain
  comparison or arithmetic is written with its operator: `a == b`, `a + b * c`,
  `++i`. A wrapper that is only the operator again (`lh_math_eq`, `lh_math_add`,
  `lh_math_add_one`) is allowed but not required, and existing ones are not
  rewritten either way. What has a brick of its own is always written with it:
  min / max / abs / clamp (`lh/math`), overflow (`lh_interval_*_is_*_overflow`),
  pointer arithmetic and comparison (`lh_ptr_*`), a null check of a pointer
  (`lh_ptr_is_null` / `lh_null_eq`, `authum_null_eq` — never `!p`, which does not
  say whether `p` is a pointer or a flag), characters (`lh_char_map_*`,
  `lh_char_is_*`), and casts (`lh_cast_*`).
- **A `for` loop that counts with `lh_math_add_one` assigns it** in its third
  clause: `for (i = 0U; lh_math_lt(i, n); i = lh_math_add_one(i))`. The bare form
  `lh_math_add_one(i)` — the value discarded — is dropped by GCC 16 (MSYS2
  MinGW): the loop then runs forever or stops on another condition, with no
  warning. `++i` has no such trap.
- **A variable is declared where it is used.** The code is C11, so a
  declaration lives in the innermost block that needs it, right before the
  statement that uses it — not in a pile at the top of the function (that is
  the C89 habit). A variable the whole body works with may stay at the top.
  `python tools/check-decls.py <paths>` (the Authum repository holds the
  checker) reports the piles — two or more declarations in a row that the next
  statement does not all use — and must report 0; `--fix` moves them (see the
  Authum AGENTS.md for what it does and does not move).
- **A loop counter lives in the `for` header.** A variable that belongs to the
  loop alone is declared in the header itself: `for (lh_usize_t i = 0; i < 8u;
  ++i)`. A separate `lh_usize_t i;` line above the loop is right only when the
  variable outlives the loop and is read after it. Both forms compile to the
  same code — the difference is the scope and what the line says at a glance,
  not the speed.
- **A variable lives as long as the pointer that names it.** A declaration moves
  into the block that needs it only when nothing outlives that block. When the
  address of a variable is taken and the pointer is read after the block ends,
  the variable stays in the outer scope: the block ends, the variable is gone,
  and the pointer names nothing. `python tools/check-decls.py <paths>` (the
  Authum repository holds the checker) reports that shape as well.
- **Do not repeat a pointer assertion already guaranteed by delegation.**
  A public function owns its documented preconditions, but may enforce them
  through the brick it calls; it does not need a separate entry assertion.
  If `lh_assert_runtime_ref(self)` is followed by a call that checks the same
  unchanged `self`, remove the caller's assertion only when that call checks
  it before any operation that requires a valid pointer, on every relevant
  execution path. Inspect the callee and its delegation chain, not just its
  name. A later check cannot protect an earlier field access or dereference.
  - Keep the assertion in an independently callable public brick when it
    needs it to enforce its own contract. Do not remove it just because one
    caller has already checked the pointer.
  - For an existing private helper called only with checked pointers, remove
    its redundant assertion after inspecting every caller. This does not
    permit new `static` functions (section 2).
  - Compare the actual conditions: non-null, valid range, initialized state
    and successful operation are different contracts. Do not remove a
    stronger check because a weaker one exists. Account for branches, early
    returns, pointer reassignment and intervening state changes.
  - Do not add unchecked copies, raw field access or bypasses merely to avoid
    assertions in independently callable bricks. Repeated accessor calls are
    not permission to break layering. Preserve the existing null/empty cases
    and failure behaviour; this is a debug assertion cleanup, not a contract
    change. Release-disabled assertions still deserve this review.
  - `python tools/check-asserts.py <paths>` (in the Authum repository) reports
    candidates, not proven defects: it is a same-file textual heuristic and
    does not establish control flow, parameter correspondence or cross-file
    delegation. Review both LH and Authum; never delete assertions in bulk
    from its count alone.
- If the brick does not fit, fix or extend the brick. Never write a local
  copy "because it was quicker".
- A new brick is used by LH right away: introduce it together with the code
  that switches to it.
- **Everything goes down to its root.** When a function grows its own loop
  because the root brick "is too slow" or "does not handle this case" (for
  example `lh_memory_std_*` on small copies), the question is not to that
  function but to the root: why does it not cope? Fix the root — a small-size
  path in the kernel, a missing parameter — and delete the local copy.
  Measure before and after (`bench/`), and write the reason and the numbers
  into the root's documentation and `CHANGELOG.md`. An unexplained local
  re-implementation is not allowed; nobody can later tell why it exists.

## Memory kernel backend boundary

- A selected memory kernel implements the entire raw memory contract in one language:
  pure portable C11 or assembly for the selected architecture and ABI. CMake chooses
  the whole implementation, never a mix of compiler intrinsics, inline assembly and
  C in the valid-operation path. The only native-to-C edge is the existing contract
  violation diagnostic; it moves no bytes.
- Keep backend selection in the root `cmake/` directory, not beside implementation
  sources. Unknown or freestanding platforms use pure C by default. Explicit native
  assembly requires a supported CPU, ABI and execution environment.
  The legacy mixed kernel is an explicit comparison/compatibility backend until
  the migration is verified. Measure against the original implementation before
  claiming a performance improvement.
- A bounded raw byte search or comparison above the memory kernel delegates to
  the kernel. A scan with a sentinel, typed grid, character class or case folding
  has additional semantics; give that semantic its own reusable brick rather
  than reading beyond the accessible range or duplicating the same scan in callers.

## 0.1.1. What a kernel is; the OS is the whole, not the base

- A **kernel** is a set of small universal implementations that everything
  else uses; the more of them, the better. `lh_memory_std_*` is the main one.
- The **OS is the most general whole**, composed of parts: the filesystem,
  the network, threads, windows, input. A part does not depend on "the OS";
  the OS is assembled from the parts. So the filesystem is not built on the
  OS — the OS includes the filesystem. (Today the portable filesystem sits
  under `lh/os/fs/`; moving the parts out from under `lh/os/` is still to be
  done.)

## 0.3. Components

- The library is cut into the components of `components/`: `core`, `draw`, `net`,
  `data`, `rail`, `os`, `ui`, and `test`, which is for programs that test and is not part of
  `lh`. Each is a CMake project with its own `include/lh/`
  and `src/lh/`, its tests in `test/components/<component>/`, and builds on its own: `cmake -S components/draw -B build-draw`.
- That is as fine as it gets: a component is not cut into further projects. Bricks
  inside it stay small, as before.
- A component names in `lh_require` what it stands on. A header of anything else is
  not on its include path, so an include upwards does not compile.
- Names follow the include path (`lh/core/net/ip.h`, `lh_net_ip4_t`), not the
  component's folder. The root holds no code: `lh` is a name for
  all components at once.

## 0.2. The reference layering: native backend below, LH above

The OS layer is the model for every subsystem that touches the platform:

- `components/os/src/lh/os/system/<backend>/` (`win`, `posix`, ...) holds **only** the
  platform's own calls and types, as they are — no LH portable wrappers, no
  LH policy. It may use LH types and the small bricks it needs (bit ops),
  nothing above them.
- The portable LH API (`lh/os/*`, `lh/core/fs/*`, ...) is built **on top** of that
  backend and never calls the platform directly.
- A new platform feature first goes into each backend in the platform's own
  terms, then gets one portable wrapper above them.

## 0.0. No raw fields — everywhere, LH and Authum

A struct's fields are touched **only** by that struct's own level-1 getters
and setters. Every other function — in its own `.c` file too, in every other
file of LH and of Authum — reads and writes through them. No exceptions.

- Level 1: `get_<field>` / `set_<field>` read or write one field and call
  nothing. They are the only code that names a field.
- Level 2 uses only level 1: a computed value is composed, never stored or
  re-derived by hand — `get_end` is `get_begin + get_size`; `set` is
  `set_begin` + `set_size`.
- Level 3 and up use the levels below: predicates, compare, find, copy, the
  `_v` (validated) forms. A function never skips a level to reach a field.
- Headers and `.c` files are ordered by level: level 1 first, then 2, ...
  `python tools/check-levels.py <file.c> <prefix>` prints the levels (and any
  cycle), `--order` checks the file; `python tools/order-levels.py <file.c>
  <file.h> <prefix>` sorts both, keeping the order inside a level. Done for
  `lh_memory_view_*`, `lh_memory_bounds_*`, `lh_memory_typed_*`.
- The fast forms have no suffix and no checks; `_v` adds validation where it
  is really needed — not a `_v` for every function, and no forms for private
  contracts (`_nonempty`, `_by_size` setters). The developer owns the
  consequences of a fast form; its documentation says what it does not check.

## 0.1. From smaller to larger; no extra includes

- Bricks are layered **from the smaller to the larger**. The smallest brick
  includes nothing of LH; the next one includes only it; a third joins the
  two; a fourth builds on the third. A header never includes anything above
  its own layer, and nothing includes back down into a cycle.
- **No extra includes.** A file includes an entity once: when a header it
  already includes brings an entity in, the file does not include that
  entity's header again. Add an include only for what nothing included so
  far provides.
- Exception: a source file keeps its own header first (`x/y.c` includes
  `<lh/x/y.h>`), and an include inside `#if` never counts as provided — it may
  be off in another build configuration.
- Run `python tools/check-includes.py` (from the Authum root) after every
  change; it must report 0. `--fix` removes the redundant lines one at a time.
  Build every backend after a fix: Windows here, Linux through WSL
  (`build-lh-concurrency`), since a POSIX source is not compiled on Windows.

## 1. One file — one entity

- `extern "C"` (`LH_COMPILER_EXTERN_C_BEGIN` / `_END`) wraps only what has
  linkage: function declarations and function-type typedefs (a C++ function
  type carries its language linkage). Structs, enums and plain typedefs have
  no linkage and are declared **before** the block. `extern` objects have
  linkage too and stay inside. Check with `python tools/check-extern-c.py`
  (0 required; `--fix` rebuilds the blocks, keeping declaration order).

- A header declares **one** thing: one struct, one typedef, one enum, or the
  API of one entity. Never bundle several typedefs, structs and enums into
  one file.
- Follow the existing split: `<name>.h` (API), `<name>/fields.h` (struct
  members via the fields macro), `<name>/fn.h` + `<name>/cb.h` (callback
  function type and pointer), `<name>/initializer.h`, `<name>/kind.h` (enum).
  See `lh/core/memory/allocator/` and `lh/core/array/`.
- Each piece stands on its own; together they form the mechanism.
- Exception: a **type family** is one entity and stays in one file — the base
  C types (`numeric/types.h`), the fixed widths `u8`…`u64` / `s8`…`s64`
  (`numeric/fixed/types.h`), the same struct per width (`numeric/interval/`,
  `char/interval/`), `char.h`, `memory/word.h`. Do not split them per width.

## 2. Decompose and delegate

- A heavy function is a sign of hidden bricks. Split it; each part becomes
  a public, documented, tested function.
- A composite only delegates. Reference example — `calloc`:
  allocate (`lh_memory_allocator_try_alloc`) + wipe (`lh_memory_std_set`),
  overflow by the existing kernel (`lh_interval_closed_is_mul_overflow`).
  It contains no copy of either implementation.
- **A brick is added for a need, and looked at again afterwards.** When
  something is missing, add it: in the right place, with its own header, its
  own implementation and its own test. But nothing is added "for the sake of
  implementation" — every brick closes a concrete need, and the report says
  which. After it is in, look at the code around it once more: what was
  written inline and now has a brick of its own, what belongs to a
  neighbouring level, what can be moved out. A function that does two
  independent things — allocates and zeroes, scans and builds — is two
  bricks and one caller, never one function.
- No `static` functions. `static` is only for file-local data.
- **No function-definition macros (`*_body.h`).** Never generate function
  definitions through preprocessor macros (removed example:
  `lh/core/math/{point,size,rect}/body.h`). Macros are allowed for `fields.h`
  (struct members), `initializer.h`, and small expression helpers — never for
  emitting function bodies, which breaks source-level debugging, stack traces,
  and compiler diagnostics. Write each function as plain C in its `.c` file,
  even when two type lines (`scalar` and `fscalar`) share the same logic.

## 3. No parallel implementations, no detours

- Before writing anything, search LH for the kernel that already does it.
  Extend an existing abstraction before introducing a new one.
- If an existing brick is wrong or awkward, **fix that brick**. Never work
  around it with a new wrapper, a second variant or a local re-implementation.
- A brick may be a thin layer that **calls** another brick, under any name that
  says what it answers (`lh_memory_is_equal` calls `lh_memory_std_compare`).
  What is forbidden is **copying an implementation**: an `is_equal` that walks
  the bytes itself instead of calling `compare` duplicates the kernel. Also
  forbidden: a second brick with the same contract and a new name (removed
  example: `lh/core/size/ops.h`, whose `lh_size_add` was
  `lh_interval_closed_is_add_overflow` again).
- Characters: name them with `lh/core/char/map.h` (`lh_char_map_ht`, `_space`,
  `_colon`, `_del`, ...), never bare `'	'` / `0x20` literals in code; test a
  byte against a set with `lh_str_ptr_contains_char` (or the
  `lh_str_ptr_fill_char_set` bitmap), with the set as an array of map names.
  Literals stay in tests, where they are the expected data. A token-pasting
  macro (`lh_wstr_ptr_cat`) takes its `_va` form so a map name expands first.
- Memory: always LH kernels (`lh_memory_std_copy/move/set/compare`), never
  libc `mem*` / `str*`. The same applies to OS and FS: portable code uses
  LH kernels; native APIs and native types live only in the OS backend.

## 4. Fallible and checked forms

- An operation that can fail exists as a pair built on the same bricks:
  - `try_<op>` reports failure as its result (`lh_null` / `lh_bool_false`)
    and leaves the decision to the caller;
  - `<op>` is the `try_` call followed by `lh_runtime_check_*`.
- The checked form never duplicates the `try_` logic; it only checks.
  Example: `lh_memory_allocator_alloc` / `_try_alloc`, `_realloc` /
  `_try_realloc` (dispatching to `_try_resize`, `_try_move`, `_try_dealloc`).

## 5. Names say what comes back

- Boolean results: `is_`, `has_`, `can_`, `needs_` — `lh_memory_allocator_realloc_needs_alloc`.
- **A name follows its path from the root of its part.** `lh/os/fs/file.h` is
  `lh_os_fs_file_*`. The core is transparent: its root is `lh/core/`, and the
  word `core` is never part of a name — `lh/core/array.h` is `lh_array_*`,
  `lh/core/str/view.h` is `lh_str_view_*`. Every other part carries its name in
  the prefix, so a name tells which part it belongs to.
- Value reads: `get_<x>`; writes: `set_<x>`. A bare noun is not a name for a
  read: `lh_runtime_writer_process()` does not say whether it reads, builds or
  switches to something; `lh_runtime_writer_get_process()` does.
- A read that returns a pointer: `get_<x>` returns a `const` pointer (or a
  value), `get_<x>_mut` a mutable one. No `_as_const`.
- Actions are verbs: `alloc`, `copy`, `resize`, `move`.
- Fallible: `try_`; validating: `_v`; unchecked/raw: no suffix — that is the
  fast form, and it does not check.
- A reader must know from the name alone whether a function returns
  something and what.

## 6. Tests per brick

- Every brick has its own test in `test/components/<component>/src/lh/`, at the path of its source,
  written in C on `lh/test/check.h` (common runner in `test/`). A composite is tested through its
  bricks plus one test of the composition. Death tests (`lh_test_check_death`) for every checked
  form.
- A test is a function `<suite>_<name>(lh_test_t *test)`, and the list at the end of its file
  (`lh/test/list.h`) names it. `test/listed.cmake` finds one that no list names.
- What only a test needs from the host (a child process, threads, a heap buffer, files, a pair
  of sockets) is a brick too: headers in `test/include/lh/test/`, sources at the same paths in
  `test/src/lh/test/`. What needs no host belongs to `components/test`.
- LH tests itself with `lh_test` (`components/test`) and nothing from outside. No standalone
  runners, manual `CHECK` macros or parallel frameworks.
- A check has to be able to fail. A new kind of check comes with a test in
  `test/components/test/src/lh/test/broken.c`, where every test has to fail.
- What decides inside `lh_test` uses the operators of C and no other brick, so that a broken
  brick cannot hide its own failure; only the report stands on bricks.

## 7. Documentation: briefs, not one-liners

- Every header starts with `@file` + `@brief` and a paragraph: what the entity
  is, who owns what, lifecycle, how it composes with neighbours.
- Every public function: what it does, every return value, failure results,
  ownership of arguments and results, preconditions.
  "Write only the allocation callback." is not documentation.
- LH is public open source; write for a person who opens the file for the
  first time.

## 8. Formatting and changes

- Code must read easily. Top-level blocks are separated by one blank line:
  the file comment, the include guard, the `#include` block, every type,
  every declaration and every definition, every test. A struct keeps its own
  `typedef` / `@copybrief` line attached. Never write a file as one dense block.
- When something is pointed out in one file, check the whole tree for the
  same problem; never fix only the file that was named.
- Run `python tools/check-layout.py` (from the Authum root) after any change;
  `--fix` inserts the missing blank lines. It must report 0 places.
- Format with LH's own `.clang-format` (`SeparateDefinitionBlocks: Always`);
  inspect the diff by hand. Formatting does not prove conformity with these rules.
- Preserve line endings per `.gitattributes`: text is stored and checked out as
  LF; CRLF only where a specific tool requires it. Normalize files committed
  with the wrong EOL in a dedicated commit; do not mass-convert.
- Update `CHANGELOG.md` (`[Unreleased]`) for every public addition/removal.
- Do not commit unless the owner asks. Commits carry no AI attribution.
