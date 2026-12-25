# Bytecode execution as an LH brick

The machine in `lh/core/vm.h` owns no memory and knows no instruction set.
It holds a non-owning byte stream, its byte count and a program counter.
Execution is synchronous, with no dependency on the OS, Rail, drawing,
an allocator, threads, or a particular compiler's extensions.

## Contract

An instruction set supplies an `lh_vm_step_fn` and its own context.
Each call receives the current instruction pointer, available bytes up to
the active exclusive end and the proposed next program counter (initially
the current counter). The callback decodes and executes exactly one
instruction and chooses its next counter or explicit halt/fault.
The runner checks the new counter, controls the step budget, and persists
the counter on return. A budget-limited call can be resumed. A backward
branch is legal; an infinite loop cannot consume more than the given budget.

Instruction encoding, operand types, valid instruction boundaries, registers,
stack, call frames and host calls belong to the instruction set, not to the
runner. An ISA may decode through a switch or choose a handler table. A
callback is trusted native code, responsible for respecting the byte range
and its execution context; this is not a security sandbox for native code.
Effects already performed by a callback are not rolled back.

## First two consumers

- Drawing uses the existing display-list encoding, chunk header, damage
  rejection, translation, clipping, resource tables and backend contract.
  The drawing reader carries an `lh_vm_t`; the graphics machine hands each
  visible or stateful chunk to `lh_vm_run` with its exact end and a byte-count
  instruction budget. State-only chunks use a distinct drawing step callback.
  Commands are still decoded by the existing draw command brick, now returning
  their consumed byte count, so decoding and advancing do not need a second
  opcode-size lookup. A skipped chunk is still skipped without decoding.
- The standalone VM tests implement a different ISA (add-immediate, jump,
  decrement/conditional branch, halt) with a single caller-owned register.
  They exercise backwards branches, pause/resume, malformed instructions,
  invalid jumps and bounds, and an infinite loop terminated by the budget.
  This is a proof of reuse, not a C interpreter.

A language frontend can later emit its own bytecode and supply typed values,
stack and call conventions. No drawing-specific opcodes need to be added to
the VM and no generic language machinery needs to be added to the drawing ISA.

## Initial A/B measurement (2026-12-26)

Baseline `8e817b9` versus this extraction, same x86-64 Linux cloud computer,
GCC 14.2 Release, `LH_LIBRARY_OPTION_OS=OFF`, LTO disabled. Each binary
replays the same packed program; setup and recording are outside timing.
Three interleaved before/after runs, five batches in each run, 10,000
frames per dispatch batch or 3,000 per raster batch. Median of 15 samples:

| Workload | Before, µs/frame | After, µs/frame | Time change |
| --- | ---: | ---: | ---: |
| 256 fills in 8 chunks, counted backend | 34.617 | 32.918 | -4.91% |
| Same plus translate/clip/unclip/translate per chunk | 52.389 | 49.682 | -5.17% |
| Same 256 fills, actual 480×320 RGBA memory target | 75.794 | 78.387 | +3.42% |

Per-workload command counts and output checksums matched exactly (including
the complete raster buffer). The raster result varies between runs, so the
small difference is not evidence of a stable rendering regression. These
are host measurements, not timings for a microcontroller. The standalone
VM compiled with `-ffreestanding -fno-builtin -O2 -DNDEBUG` has 853 bytes
of text, zero data/BSS and no undefined symbols on this x86-64 toolchain.
