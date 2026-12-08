# Print what the heap stand (heap.c) measured, once it ran to the end.
# From the source root, after `cmake --build build-megadrive`:
#
#   gdb-multiarch -q -batch \
#       -ex "file build-megadrive/bench/megadrive/heap.elf" \
#       -ex "target remote | blastem build-megadrive/bench/megadrive/heap.bin -D" \
#       -x bench/megadrive/heap.gdb
#
# BlastEm talks to gdb over its stdin and stdout and stops at the reset
# vector; main() returns into crt0.s, which halts at _halt. gdb then tries to
# kill the target: BlastEm answers with a "vKill is not implemented" dialog and
# neither of them exits, so read what the script printed and stop both
# (build-megadrive/run-stand-5.sh does it: `run-stand-5.sh heap 30`).
#
# The last print is the one the runner waits for, so it is the last thing the
# script does.
break _halt
continue
print arena_bytes
print heap_total
print heap_used
print heap_free
print item_bytes_map
print item_bytes_tileset
print item_bytes_host
print item_bytes_list
print items_bytes
print payload_bytes
print heap_overhead
print allocations
print reallocations
print list_size
print list_capacity
print tiles_room
print frames_play
print lines_play
print frames_flush
print lines_flush
print frames_frame
print lines_frame
print cells_differing
print diag_column
print diag_row
print diag_cell
print diag_expected
print stack_paint_bytes
print stack_low_water_bytes
print stack_room_bytes
