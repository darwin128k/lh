# Print what the DMA probe (dma.c) measured, once it ran to the end.
# From the source root, after `cmake --build --preset megadrive`:
#
#   gdb-multiarch -q -batch \
#       -ex "file build-megadrive/bench/megadrive/dma.elf" \
#       -ex "target remote | blastem build-megadrive/bench/megadrive/dma.bin -D" \
#       -x bench/megadrive/dma.gdb
#
# BlastEm talks to gdb over its stdin and stdout and stops at the reset
# vector; main() returns into crt0.s, which halts at _halt.
break _halt
continue
print budget
print probe_count
print/x probes
kill
