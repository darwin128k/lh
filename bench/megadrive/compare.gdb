# Print what the two backends measured (compare.c), once it ran to the end.
# From the source root, after `cmake --build --preset megadrive`:
#
#   gdb-multiarch -q -batch \
#       -ex "file build-megadrive/bench/megadrive/compare.elf" \
#       -ex "target remote | blastem build-megadrive/bench/megadrive/compare.bin -D" \
#       -x bench/megadrive/compare.gdb
#
# BlastEm talks to gdb over its stdin and stdout and stops at the reset
# vector; main() returns into crt0.s, which halts at _halt. gdb ends the
# session when the script does, and BlastEm goes with it.
break _halt
continue
print frames_cards_pixel
print frames_cards_map
print frames_grid_pixel
print frames_grid_map
print frames_label_pixel
print frames_label_map
print cells_differing_cards
print pixels_differing_cards
print cells_differing_grid
print pixels_differing_grid
print cells_differing_label
print pixels_differing_label
print diag_column
print diag_row
print diag_tile
print diag_picture
print diag_expected
