# Print what the record-phase probe (probe.c) measured, once it ran to the end.
# From the source root, after `cmake --build build-megadrive`:
#
#   gdb-multiarch -q -batch \
#       -ex "file build-megadrive/bench/megadrive/probe.elf" \
#       -ex "target remote | blastem build-megadrive/bench/megadrive/probe.bin -D" \
#       -x bench/megadrive/probe.gdb
#
# gdb never exits by itself here (BlastEm answers its kill with a modal
# dialog), so read what the script printed and stop both
# (build-megadrive/run-stand-5.sh does it: `run-stand-5.sh probe 67`).
break _halt
continue
print list_bytes
print list_chunks
print list_commands
print drawn_chunks
print drawn_commands
print damage_x
print damage_y
print damage_w
print damage_h
print ink0_x
print ink0_y
print ink0_w
print ink0_h
print ink1_x
print ink1_y
print ink1_w
print ink1_h
print chunk_flags_or
print cycles_per_call
print wrapped_call
print cycles_copy_aligned
print wrapped_copy_aligned
print cycles_copy_off_two
print wrapped_copy_off_two
print cycles_copy_off_one
print wrapped_copy_off_one
print cycles_per_header
print wrapped_header
print cycles_per_command
print wrapped_command
print cycles_per_measure
print wrapped_measure
print cycles_per_intersection
print wrapped_intersection
print cycles_per_intersects
print wrapped_intersects
print cycles_per_convert
print wrapped_convert
print cycles_per_map_fill
print wrapped_map_fill
print cycles_per_converter_fill
print wrapped_converter_fill
print cycles_per_run_command
print wrapped_run_command
print cycles_play_window
print lines_play_window
print wrapped_play_window
print cycles_play_window_label_line
print lines_play_window_label_line
print wrapped_play_window_label_line
print frames_play_as_stand
print lines_play_as_stand
print frames_play_settled
print lines_play_settled
print end_phase
print one_chunk_chunks
print one_chunk_commands
print one_chunk_drawn_commands
print cycles_play_one_chunk
print lines_play_one_chunk
print wrapped_play_one_chunk
print cycles_move_backward
print wrapped_move_backward
print cycles_move_forward
print wrapped_move_forward
print cycles_move_backward_small
print wrapped_move_backward_small
