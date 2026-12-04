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
