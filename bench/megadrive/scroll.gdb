# Print what the scrolled-list stand (scroll.c) measured, once it ran to the
# end. From the source root, after `cmake --build build-megadrive`:
#
#   gdb-multiarch -q -batch \
#       -ex "file build-megadrive/bench/megadrive/scroll.elf" \
#       -ex "target remote | blastem build-megadrive/bench/megadrive/scroll.bin -D" \
#       -x bench/megadrive/scroll.gdb
#
# BlastEm talks to gdb over its stdin and stdout and stops at the reset
# vector; main() returns into crt0.s, which halts at _halt. gdb then tries to
# kill the target: BlastEm answers with a "vKill is not implemented" dialog and
# neither of them exits, so read what the script printed and stop both
# (build-megadrive/run-stand-5.sh does it: `run-stand-5.sh scroll 57`).
#
# The last print is the one the runner waits for, so it is the last thing the
# script does.
break _halt
continue
print list_bytes_plain
print list_bytes_scrolled
print chunks_plain
print chunks_scrolled
print commands_plain
print commands_scrolled
print inks_plain_count
print inks_scrolled_count
print inks_overflow
print moved_chunks
print journal_rects
print journal_cells
print journal_exceeds_half
print journal_overflow
print union_damage_x
print union_damage_y
print union_damage_width
print union_damage_height
print frames_plain_play
print lines_plain_play
print frames_plain_flush
print lines_plain_flush
print frames_plain_map
print lines_plain_map
print frames_union_play
print lines_union_play
print frames_union_flush
print lines_union_flush
print frames_union_map
print lines_union_map
print frames_full_play
print lines_full_play
print frames_full_flush
print lines_full_flush
print frames_full_map
print lines_full_map
print cells_differing_scroll
print cells_differing_damage
print flush_bytes
print strip_damage_x
print strip_damage_y
print strip_damage_width
print strip_damage_height
print copy_bytes
print copy_frame_lines
print copy_start_line
print frames_copy_copy
print lines_copy_copy
print frames_copy_play
print lines_copy_play
print frames_copy_flush
print lines_copy_flush
print frames_copy_whole
print lines_copy_whole
print cells_differing_copy
print cells_written_outside_strip
print flush_bytes_copy
