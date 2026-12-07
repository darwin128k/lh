# Print what the map backend measured (compare.c), once it ran to the end.
# From the source root, after `cmake --build --preset megadrive`:
#
#   gdb-multiarch -q -batch \
#       -ex "file build-megadrive/bench/megadrive/compare.elf" \
#       -ex "target remote | blastem build-megadrive/bench/megadrive/compare.bin -D" \
#       -x bench/megadrive/compare.gdb
#
# BlastEm talks to gdb over its stdin and stdout and stops at the reset
# vector; main() returns into crt0.s, which halts at _halt. gdb then tries to
# kill the target: BlastEm answers with a "vKill is not implemented" dialog and
# neither of them exits, so read what the script printed and stop both
# (build-megadrive/run-stand-5.sh does it: `run-stand-5.sh compare 12`).
break _halt
continue
print frames_cards_map
print frames_grid_map
print frames_label_map
print cells_differing_cards
print cells_differing_grid
print cells_differing_label
print label_start_line
print flush_start_phase
print diag_column
print diag_row
print diag_cell
print diag_expected
