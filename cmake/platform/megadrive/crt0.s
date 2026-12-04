| Startup of a Mega Drive cartridge: the 68000's vector table, the ROM header
| the console reads, then the reset code that unlocks the VDP (TMSS), holds
| the Z80, copies .data, clears .bss and calls main(). Interrupts stay off
| until the program lowers the mask; the vertical blank one (level 6) then
| counts frames into lh_os_system_megadrive_frame_count
| (src/lh/os/system/megadrive/frame.h), every other one stops at _halt.
| Memory map: rom.ld.

    .section .vectors,"ax"
    .long 0x01000000                | initial stack: the top of work RAM
    .long _start                    | reset
    .rept 28
    .long _halt                     | vectors 2-29: every exception, stop
    .endr
    .long _vblank                   | vector 30: level 6, vertical blank
    .rept 33
    .long _halt                     | vectors 31-63: stop
    .endr

    .org 0x100                      | the header, 256 bytes, fixed layout
    .ascii "SEGA MEGA DRIVE "
    .org 0x110
    .ascii "(C)LH   2026.DEC"
    .org 0x120
    .ascii "LH"                     | domestic name, 48 bytes
    .org 0x150
    .ascii "LH"                     | overseas name, 48 bytes
    .org 0x180
    .ascii "GM 00000000-00"
    .org 0x18E
    .word 0                         | checksum: not checked by the console
    .org 0x190
    .ascii "J               "       | I/O: a 3-button pad
    .org 0x1A0
    .long 0x000000, _rom_end - 1    | ROM range
    .long 0xFF0000, 0xFFFFFF        | RAM range
    .org 0x1F0
    .ascii "JUE             "       | regions
    .org 0x200

    .text
    .globl _start
_start:
    move.w  #0x2700, %sr            | supervisor, every interrupt masked
    move.b  0xA10001, %d0           | console version: bits 0-3 non-zero
    andi.b  #0x0F, %d0              | when the TMSS is present
    beq.s   1f
    move.l  #0x53454741, 0xA14000   | "SEGA" unlocks the VDP
1:
    move.w  #0x0000, 0xA11200       | hold the Z80 in reset
    lea     _data_load, %a0
    lea     _data_start, %a1
    lea     _data_end, %a2
2:  cmpa.l  %a2, %a1
    bcc.s   3f
    move.w  (%a0)+, (%a1)+
    bra.s   2b
3:  lea     _bss_start, %a1
    lea     _bss_end, %a2
4:  cmpa.l  %a2, %a1
    bcc.s   5f
    clr.w   (%a1)+
    bra.s   4b
5:  jsr     main

    .globl _halt
_halt:
    bra.s   _halt

_vblank:
    addq.l  #1, lh_os_system_megadrive_frame_count
    rte
