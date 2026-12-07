# Print what the port-touching half of the map backend measured (ports.c),
# once it ran to the end.
# From the source root, after `cmake --build --preset megadrive`:
#
#   gdb-multiarch -q -batch \
#       -ex "file build-megadrive/bench/megadrive/ports.elf" \
#       -ex "target remote | blastem build-megadrive/bench/megadrive/ports.bin -D" \
#       -x bench/megadrive/ports.gdb
#
# BlastEm talks to gdb over its stdin and stdout and stops at the reset
# vector; main() returns into crt0.s, which halts at _halt. gdb then tries to
# kill the target: BlastEm answers with a "vKill is not implemented" dialog and
# neither of them exits, so read what the script printed and stop both.
break _halt
continue
print cram_differing
print cram_offset_differing
print tileset_differing
print upload_differing
print upload_frames
print screen_fill_differing
print flush_differing
print flush_bytes
