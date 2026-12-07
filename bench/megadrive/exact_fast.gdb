# Print what the fast exact-edge stand (exact_fast.c) measured, once it ran to
# the end. From the source root, after `cmake --build build-megadrive`:
#
#   gdb-multiarch -q -batch \
#       -ex "file build-megadrive/bench/megadrive/exact_fast.elf" \
#       -ex "target remote | blastem build-megadrive/bench/megadrive/exact_fast.bin -D" \
#       -x bench/megadrive/exact_fast.gdb
#
# BlastEm talks to gdb over its stdin and stdout and stops at the reset
# vector; main() returns into crt0.s, which halts at _halt. gdb then tries to
# kill the target: BlastEm answers with a "vKill is not implemented" dialog and
# neither of them exits, so read what the script printed and stop both
# (build-megadrive/run-stand-5.sh does it: `run-stand-5.sh exact_fast 84`).
#
# The tables are dumped first, so that the last print — the one the runner
# waits for — is the last thing the script does:
#
#   picture_cells   how many cells each tile the stand built serves
#   picture_tiles   the tile index each of them has in VRAM
break _halt
continue
x/128du picture_cells
x/128du picture_tiles
print fills_count
print state_commands
print commands_refused
print pieces_total
print pieces_hidden
print pieces_overflow
print max_pieces_in_cell
print cells_solid
print cells_mixed
print cells_uncovered
print cells_painted
print pictures_count
print pictures_overflow
print tiles_built
print tile_bytes
print map_bytes
print first_tile_index
print key_probes
print key_confirms
print key_confirms_wrong
print max_probes_in_cell
print deltas_collect_paint
print deltas_lookup
print deltas_build
print deltas_map_cell
print deltas_refused
print cells_measured
print cells_refused
print harness_units
print harness_deltas
print cycles_harness_per_delta
print h_units_collect_paint
print h_units_lookup
print h_units_build
print h_units_map_cell
print cycles_collect_paint_cell
print cycles_lookup_cell
print cycles_build_tile
print cycles_map_cell_cell
print cycles_collect_paint
print cycles_lookup
print cycles_build
print cycles_map_cell
print lines_build_pieces
print cycles_build_pieces
print cycles_exact_work
print cycles_worst_cell
print worst_cell_column
print worst_cell_row
print worst_cell_deltas
print cycles_cell_average
print lines_collect_fills
print cycles_collect_fills
print lines_exact_work_clean
print cycles_exact_work_clean
print frames_play_today
print lines_play_today
print frames_flush_today
print lines_flush_today
print frames_frame_today
print lines_frame_today
print frames_play_exact
print lines_play_exact
print cycles_play_exact
print frames_flush_exact
print lines_flush_exact
print cycles_flush_exact
print frames_flush_map_alone
print lines_flush_map_alone
print frames_flush_tiles_alone
print lines_flush_tiles_alone
print frames_frame_exact
print lines_frame_exact
print cycles_frame_exact
print ram_piece_lists
print ram_key_table
print ram_pictures
print ram_tiles
print ram_map
print ram_work
print ram_work_without_pictures
print tile_bytes_wrong
print cells_solid_after_paint
print cells_classified_wrong
