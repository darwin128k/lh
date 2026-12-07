# Print what the fidelity stand (fidelity.c) measured, once it ran to the end.
# From the source root, after `cmake --build build-megadrive`:
#
#   gdb-multiarch -q -batch \
#       -ex "file build-megadrive/bench/megadrive/fidelity.elf" \
#       -ex "target remote | blastem build-megadrive/bench/megadrive/fidelity.bin -D" \
#       -x bench/megadrive/fidelity.gdb
#
# BlastEm talks to gdb over its stdin and stdout and stops at the reset
# vector; main() returns into crt0.s, which halts at _halt. gdb then tries to
# kill the target: BlastEm answers with a "vKill is not implemented" dialog and
# neither of them exits, so read what the script printed and stop both
# (build-megadrive/run-stand-5.sh does it: `run-stand-5.sh fidelity 42`).
#
# The tables are dumped first, so that the last print — the one the runner
# waits for — is the last thing the script does:
#
#   picture_cells    how many cells each picture of the table serves
#   picture_colors   how many colours each of them holds (1 is a solid tile)
#   pair_keys        every pair of a colour and a covered part of a cell,
#                    `colour | left << 4 | top << 8 | right << 12 |
#                    bottom << 16`
#   pair_cells       how many cells each of them serves
#   pair_visible_*   the same, for the pairs that still show in a cell which
#                    needs a tile that is not solid
#   cells_by_pairs   the cells that need a tile which is not solid, by the
#                    number of such pairs that show in them
break _halt
continue
x/128du picture_cells
x/128du picture_colors
x/160xu pair_keys
x/160du pair_cells
x/160xu pair_visible_keys
x/160du pair_visible_cells
x/17du cells_by_pairs
print fills_count
print state_commands
print commands_refused
print pieces_overflow
print max_pieces_in_cell
print max_colors_in_cell
print cells_solid
print cells_mixed
print cells_uncovered
print cells_differing_today
print pictures_count
print pictures_non_solid
print pictures_overflow
print pairs_count
print pairs_overflow
print pairs_visible_count
print pairs_visible_overflow
print blank_lines
print blank_run_bytes
print tile_bytes
print tile_blanks
print tile_lines_blanks
print tile_lines
print tile_goes_at_once
print tile_latest_phase
print pair_tile_bytes
print pair_tile_blanks
print pair_tile_lines_blanks
print pair_tile_lines
print map_bytes
print map_tile_bytes
print map_tile_blanks
print map_tile_lines_blanks
print map_tile_lines
print map_tile_goes_at_once
print map_tile_latest_phase
print frames_cards_play
print lines_cards_play
print frames_cards_flush
print lines_cards_flush
print frames_cards_map
print lines_cards_map
