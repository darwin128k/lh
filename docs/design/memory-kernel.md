# Memory kernel experiment

The public API remains `lh/core/memory/std.h` (the `std` name is historical,
not a dependency on libc). CMake chooses a complete implementation with
`LH_LIBRARY_OPTION_MEMORY_KERNEL`. C is independent portable C11, using
byte representation and compiler optimization. X86_64_ASM is one NASM
source implementing all fourteen operations for ELF, Win64 COFF and
x86-64 Mach-O. It uses only SSE2 on baseline x86-64 and selects AVX2 after
checking CPU and OS state. Valid operations never call C or libc; the
existing null assertion diagnostic is the only C edge. Freestanding
targets do not select the hosted ASM implementation automatically.
LEGACY isolates the former mixed kernel for comparison and explicit
compatibility (including the old opt-in libc adapter). AUTO does not
choose libc, even for llvm-mos; a size-limited legacy host may explicitly
request LIBC. No runtime fallback from assembly into a C copy algorithm.

The selector lives at `cmake/memory_kernel.cmake`, outside the implementation
tree. `ARM32_ASM` implements all fourteen operations in ARMv5TE/AAPCS32
assembly, with aligned word transfers and bounded word filters without NEON.
`ARM64_ASM` uses AAPCS64 and hosted Advanced SIMD, with ELF and Mach-O symbols.
Both have the same diagnostic-only C edge as x86. ARM kernels are explicit
selections until real-device performance is measured; AUTO keeps C on ARM.
Cortex-M and unknown targets continue to use C. In QEMU ARM926 and Cortex-A53,
the existing 331-case memory suite and separate eight-group conformance
suite both passed in the initial port. Initial QEMU timing was mixed,
not a physical speed claim:
the ARM926 aligned 4096-byte copy reached about 1.22x of the original,
while 64 KiB overlapping move was 0.37x and byte search 1.04x. On
Cortex-A53 TCG the ARM64 aligned copy reached about 1.29x but several
SIMD operations were slower. The C backend remains the AUTO choice on ARM
until native results justify a change.

### ARM tuning follow-up

The ARM32 kernel now groups aligned compare and fill operations, carries
misaligned words without unaligned loads, and applies the same bounded
word filters to forward and reverse searches. ARM64 retains Advanced SIMD
for long spans while using bounded scalar operations for short spans.
Both implementations remain assembly only for valid operations.

In a local paired experiment on QEMU ARM926 and Cortex-A53, the selected
assembly, exact portable C kernel and original fb03e28 memory code were
measured in the same process, rotating order across seven rounds. Three
pinned quick runs covered 56 cases per target. The two C reference objects
were compiled separately with freestanding flags and without LTO: hosted
LTO had otherwise introduced libc memmove calls into the measured C code.
The C fallback in the library now also excludes hosted LTO on GCC and
Clang. Neither ARM C Release object had undefined symbols in the local
GNU cross-build.

| Target | vs. portable C: wins / near / losses | vs. original C: wins / near / losses |
|---|---:|---:|
| ARM926 | 50 / 4 / 2 | 48 / 5 / 3 |
| Cortex-A53 | 55 / 1 / 0 | 55 / 1 / 0 |

Wins exceed 1.05x; losses fall below 0.95x; the other cases are within
that band. Aligned overlapping move at 64 KiB reached 1.54x and 2.56x
of the portable kernel respectively. ARM926 equal comparison at 4 KiB
reached 2.02x of the original C reference; large fill reached 1.34x.
One reproducible portable-C loss on ARM926 remains the unaligned
64-byte overlapping move (0.91x). These are emulator results, not
physical speed claims or universal guarantees. The hosted original
may have different performance when it is allowed to use libc.

A subsequent ARM926 investigation used an exact separately renamed
copy of the preceding assembly kernel (8de94d3) in the same process,
plus a portable C reference. An A/A comparison of two identical
assembly implementations checked measurement bias. Disassembly showed
that the alignment/carry setup was expensive for small overlapping
moves; the C compiler instead loaded four individual bytes per group.
An eight-byte assembly experiment did not survive the paired test.
The selected short unaligned path transfers four bytes per iteration,
with every source byte loaded before the stores. Larger transfers
retain the aligned-word carry path.

Across three focused runs, all twelve short move cases at 4, 8, 15, 16,
31 and 32 bytes (two offsets each) improved over the preceding ASM by
1.09x to 1.43x. The unaligned 64-byte move improved 1.04x in the focused
matrix and 1.07x in the full quick matrix, but remained approximately
0.92x to 0.95x of portable C. Large overlapping moves remained within
the measurement band of the preceding ASM. These QEMU measurements
motivate the small-span path, not a claim of universal superiority.

The separate search-lane test checks every match position, missing
matches, multiple alignments and lengths in both directions. The
short-overlap test covers lengths 0 through 136, all four source
alignments and shifts 1 through 15 for move and both reverse-copy
entries, checking the result pointer and entire sentinel buffer.
The existing 331 memory cases and ten conformance groups pass on
both ARM assembly targets in Debug and Release, and on both portable-C
targets in Release. Native hardware performance still needs the CI
follow-up; AUTO selection on ARM is unchanged.

The original reference source and every one of its memory helper symbols
are renamed for benchmark linkage, so comparison with the LEGACY backend
does not collide with its selected implementation.

The forward-overlap regression exposed the old overlapping SIMD tail
at n=129, shift=1, and the original legacy entry now uses the safe
forward word kernel for that valid overlap. Both new kernels preserve
the exact pointer results, null/empty rules and source/destination
bounds. A large compare regression covers every mismatch location
including the final partial vector so early incorrect results cannot
be mistaken for performance.

## Measurements

```sh
cmake -S bench/memory -B build-bench -DCMAKE_BUILD_TYPE=Release \
  -DLH_LIBRARY_OPTION_MEMORY_KERNEL=X86_64_ASM
cmake --build build-bench --config Release
./build-bench/lh_memory_bench
```

The same standalone C11 benchmark accepts C or LEGACY. It uses no
Google Benchmark or C++ and emits CSV with seven repetitions, median
and extremes. It measures matched hot and rotating working sets with
aligned and unaligned destinations; copy, backward overlapping move,
fill, equal comparison, byte search and four-byte sequence search in
both directions. The libc reference is used only where its result is
equivalent. A warm-up check rejects incorrect results before timing.
`--quick` runs four hot sizes for emulated environments. Do not compare
quick timings with full runs or across different hosts.

Local virtual AMD EPYC 9V74, GCC 14.2. For a paired measurement,
set `LH_MEMORY_BENCH_REFERENCE_DIR` to a pristine original LH checkout
at fb03e28e633e8642a2022c462e388356d03bcf11. Its unmodified memory
implementation is compiled under benchmark-only names; the benchmark
rotates the order of the original, selected and equivalent libc
implementations in one process. This reduces host scheduling and cache
bias. The library itself does not link the original implementation.

For a narrow repeated measurement, `--case compare_equal 4096` selects
one operation and byte count while retaining the alignment and working-set
variants. Invalid operations and sizes fail rather than print an empty
successful CSV. Pinning the benchmark to one CPU reduces migration noise
on shared or virtual hosts.

Three final paired quick runs (seven rounds per run, pinned to logical
CPU 4) at aligned hot sizes: medians of the three run medians, in ns/call.

| Case | Original | NASM | Ratio |
|---|---:|---:|---:|
| copy 4096 B | 35.576 | 35.031 | 1.02x |
| overlapping move 65536 B | 860.706 | 624.412 | 1.38x |
| fill 512 B | 5.694 | 4.614 | 1.23x |
| compare 4096 B | 54.790 | 38.074 | 1.44x |
| find byte at end, 65536 B | 5146.471 | 987.353 | 5.21x |
| find four-byte sequence, 4096 B | 215.455 | 64.961 | 3.32x |
| reverse find four-byte sequence, 4096 B | 227.144 | 117.837 | 1.93x |

Across 56 quick cases (including misalignment), the median of the three
runs has 46 improvements above a 1.05x ratio and 10 within 0.95x..1.05x.
No case lost more than that threshold in any of the three runs.
Two pinned expanded runs on the 346-case size/alignment/working-set
matrix each yielded 246 improvements; respectively 68 and 73 within
the band, and 32 and 27 below it. 226 cases improved in both runs and
11 lost in both. The two expanded runs before the additional tuning
had 30 reproducible losses. Repeated isolated checks eliminated many
earlier short-copy, overlapping-move, fill and comparison losses; the
remaining expanded-run losses are mainly 1..16-byte copy/fill, short
overlapping moves and a few compare cases. A nanosecond-scale call may
also benefit from original C link-time specialization, unavailable to an
out-of-line assembly routine. These figures do not establish universal
improvement.

The final Nehalem QEMU/TCG quick run had 33 improvements, three within
the band, and 20 regressions. Byte search at 64 KiB reached 0.87x of
the original (previous candidate approximately 0.60x), four-byte search
at 4096 B 2.12x and reverse search 2.67x. This is emulator throughput,
not physical SSE2 hardware performance. The portable C alternative
was measured independently: 8 quick improvements on native Linux,
34 on QEMU Nehalem (40 and 18 losses respectively); it exists primarily
for correctness and independence on unsupported targets. Do not select
it as a native speed optimization solely on these results.

The separate matrix builds and tests C and native ASM where applicable
on Linux GCC/Clang, Windows MSVC and macOS, with a pinned original
reference. QEMU user-mode Nehalem/Haswell exercise the two x86 feature
paths; TCG timing is not physical hardware performance. The source also
assembles for Win64 COFF and Mach-O; real Windows and macOS performance
and execution must be verified by that matrix before promotion.

## Local correctness

- Pure C and NASM: 331/331 memory tests, including large exact mismatch,
  forward overlap, four-byte match positions and large comparison boundaries.
- Both full core CTest suites pass (24/24 each). QEMU user-mode also
  passed all 331 memory tests in the x86-64 SSE2-only and AVX2 configurations.
- CNOR with the new pure C kernel: 74/74 native test programs and the
  standard smoke boot on each of ARM926 and x86. No production CNOR change.
- Full LH Linux native ASM build: 69/70 test programs; the single failed
  OS loopback-interface enumeration is the known local sandbox limitation
  previously reproduced on the unchanged revision.
- Windows and macOS: NASM COFF and Mach-O objects assemble; execution
  remains to be verified by the matrix.

## Independent conformance program

`lh_test_memory_kernel` is a separate CTest executable, independent of the
benchmark and the original `lh_test_memory` suite. It checks all fourteen raw
operations against byte-wise oracles, including returned pointers and both
canary regions. The bounded search oracle computes the first and last match
before the tested calls, and compares immutable input snapshots afterward.

- 49 edge sizes through 65537 bytes and seven differently aligned offsets:
  2744 disjoint-write scenarios, 1666 valid overlapping-copy/move scenarios,
  and 1715 fill/in-place-XOR scenarios.
- 17476 search input combinations, each checked in both directions
  (34952 exact pointer checks), including dense candidates, missing and
  partial needles, and zero/oversized needles.
- Guard-page tests place each source/destination against a protected page
  on either side; overlapping windows are tested in both directions.
- 1 MiB and 8 MiB data blocks are actually copied, moved, reversed, filled,
  compared, searched and XORed, with the entire result and canary bytes
  compared to the independent reference.

Run the separate program without timing:

```sh
cmake -S components/core -B build-conformance -DCMAKE_BUILD_TYPE=Release \
  -DLH_BUILD_TESTS=ON -DLH_LIBRARY_OPTION_OS=OFF \
  -DLH_LIBRARY_OPTION_MEMORY_KERNEL=X86_64_ASM
cmake --build build-conformance --target lh_test_memory_kernel
ctest --test-dir build-conformance -R '^lh_test_memory_kernel$' --output-on-failure
```

Local conformance: 8/8 groups in Debug and Release for C, NASM and
legacy, and QEMU Nehalem/Haswell with NASM plus the C fallback in QEMU.
The ordinary memory suite also passes in native Release. CI runs both
Debug and Release conformance on its Linux, Windows and macOS matrix;
the candidate itself has not yet been published or run by that matrix.

## Search consumers

Bounded byte sequence search already converges through `memory_view`,
`memory_bounds`, `lh_memory_find` and the ordinary sized string search
into `lh_memory_std_find/rfind`. Wide strings preserve their unit grid.
Bounded forward and reverse grid search now also compose the selected raw
find/rfind kernel, including when a needle is larger than one grid step.
The step functions retain the safe sentinel-walk path for unbounded scans.
Unbounded sentinel scans, range/set membership and case-folded searches
have extra semantics and must have their own reusable kernels rather
than reusing a bounded byte search unsafely.

The common repeated-byte search also serves Markdown's bounded delimiter
scans. SQL comment termination, bounded ELF and POSIX loader comparisons,
and Windows dialog wide-string length now use LH primitives. ZIP EOCD
continues to use reverse byte search, with a complete candidate record
required before reading any field. Owned production C sources no longer
directly call the audited libc memory/string search and comparison
functions outside the explicit legacy adapter and third-party code.

Parser state, case folding, character ranges and unbounded sentinel
walks are not raw bounded byte searches; their distinct semantics are
preserved. In particular, HTTP line parsing also checks invalid endings
and limits, so replacing its whole loop with raw delimiter search would
change its contract.
