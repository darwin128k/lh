# Print what the Mega Drive translucent fill stand (blend.c) measured.
# From the source root, after `cmake --build build-megadrive --target blend`:
#
#   gdb-multiarch -q -batch \
#       -ex "file build-megadrive/bench/megadrive/blend.elf" \
#       -ex "target remote | blastem build-megadrive/bench/megadrive/blend.bin -D" \
#       -x bench/megadrive/blend.gdb
#
# BlastEm talks to gdb over its stdin and stdout and stops at the reset
# vector; main() returns into crt0.s, which halts at _halt.
break _halt
continue
print frames_opaque
print lines_opaque
print frames_translucent
print lines_translucent
print frames_pixel
print lines_pixel
print frames_machine_translucent
print lines_machine_translucent
print mismatches
disconnect
quit
