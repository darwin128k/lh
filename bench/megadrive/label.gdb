# Print what the changed-label stand (label.c) measured, once it ran to the
# end. From the source root, after `cmake --build build-megadrive`:
#
#   gdb-multiarch -q -batch \
#       -ex "file build-megadrive/bench/megadrive/label.elf" \
#       -ex "target remote | blastem build-megadrive/bench/megadrive/label.bin -D" \
#       -x bench/megadrive/label.gdb
#
# BlastEm talks to gdb over its stdin and stdout and stops at the reset
# vector; main() returns into crt0.s, which halts at _halt. gdb then tries to
# kill the target: BlastEm answers with a "vKill is not implemented" dialog and
# neither of them exits, so read what the script printed and stop both
# (build-megadrive/run-stand-5.sh does it: `run-stand-5.sh label 20`).
break _halt
continue
print frames_grid_map
print lines_grid_map
print frames_label_map
print lines_label_map
print frames_label_record
print lines_label_record
print frames_label_cells
print lines_label_cells
print frames_label_flush
print lines_label_flush
print frames_flush_after_wait
print lines_flush_after_wait
print vblank_after_wait
print upload_used_before_flush
print frames_flush_after_read
print lines_flush_after_read
print frames_flush_wait
print lines_flush_wait
print fills_recorded
print cells_changed_label
