# Print what the cards scene (cards.c) measured, once it ran to the end.
# From the source root, after `cmake --build --preset megadrive`:
#
#   gdb-multiarch -q -batch \
#       -ex "file build-megadrive/bench/megadrive/cards.elf" \
#       -ex "target remote | blastem build-megadrive/bench/megadrive/cards.bin -D" \
#       -x bench/megadrive/cards.gdb
#
# BlastEm talks to gdb over its stdin and stdout and stops at the reset
# vector; main() returns into crt0.s, which halts at _halt.
break _halt
continue
print piece_bytes
print list_size
print frames_full
print frames_label
print frames_full_list
print fill_count
print frames_machine
print frames_clear
print frames_fill
print frames_screen_fill
kill
