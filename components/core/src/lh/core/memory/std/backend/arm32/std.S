/*
 * ARMv5TE / AAPCS32 memory kernel. ARM state, no NEON, no unaligned
 * word accesses, no libc. Valid operations use only this assembler.
 * Copy/move/fill return the end pointer; checked rcopy returns the start.
 */
.syntax unified
.arm
.arch armv5te
.text

.macro LH_FUNC name
    .p2align 2
    .global \name
    .type \name, %function
\name:
.endm
.macro LH_END name
    .size \name, .-\name
.endm

LH_FUNC lh_memory_std_copy
    cmp r0, #0
    beq .Linvalid
    cmp r1, #0
    beq .Linvalid
    b lh_memory_std_copy_words
LH_END lh_memory_std_copy

LH_FUNC lh_memory_std_copy_mismatched
    b lh_memory_std_copy_words
LH_END lh_memory_std_copy_mismatched

LH_FUNC lh_memory_std_copy_words
    add r12, r0, r2
    cmp r2, #0
    beq .Lcopy_done
    eor r3, r0, r1
    tst r3, #3
    bne .Lcopy_bytes
    push {r4-r7}
.Lcopy_peel:
    tst r0, #3
    beq .Lcopy_blocks
    ldrb r3, [r1], #1
    strb r3, [r0], #1
    subs r2, r2, #1
    bne .Lcopy_peel
    b .Lcopy_pop
.Lcopy_blocks:
    cmp r2, #16
    blo .Lcopy_words
    ldmia r1!, {r3-r6}
    stmia r0!, {r3-r6}
    sub r2, r2, #16
    b .Lcopy_blocks
.Lcopy_words:
    cmp r2, #4
    blo .Lcopy_pop
    ldr r3, [r1], #4
    str r3, [r0], #4
    sub r2, r2, #4
    b .Lcopy_words
.Lcopy_pop:
    pop {r4-r7}
.Lcopy_bytes:
    cmp r2, #0
    beq .Lcopy_done
.Lcopy_byte_loop:
    ldrb r3, [r1], #1
    strb r3, [r0], #1
    subs r2, r2, #1
    bne .Lcopy_byte_loop
.Lcopy_done:
    mov r0, r12
    bx lr
LH_END lh_memory_std_copy_words

LH_FUNC lh_memory_std_rcopy
    cmp r0, #0
    beq .Linvalid
    cmp r1, #0
    beq .Linvalid
    push {r4, lr}
    mov r4, r0
    bl lh_memory_std_rcopy_words
    mov r0, r4
    pop {r4, lr}
    bx lr
LH_END lh_memory_std_rcopy

LH_FUNC lh_memory_std_rcopy_words
    add r12, r0, r2
    mov r0, r12
    add r1, r1, r2
    cmp r2, #0
    beq .Lrcopy_done
    eor r3, r0, r1
    tst r3, #3
    bne .Lrcopy_mismatch
    push {r4-r7}
.Lrcopy_peel:
    tst r0, #3
    beq .Lrcopy_blocks
    ldrb r3, [r1, #-1]!
    strb r3, [r0, #-1]!
    subs r2, r2, #1
    bne .Lrcopy_peel
    b .Lrcopy_pop
.Lrcopy_blocks:
    cmp r2, #16
    blo .Lrcopy_words
    ldmdb r1!, {r3-r6}
    stmdb r0!, {r3-r6}
    sub r2, r2, #16
    b .Lrcopy_blocks
.Lrcopy_words:
    cmp r2, #4
    blo .Lrcopy_pop
    ldr r3, [r1, #-4]!
    str r3, [r0, #-4]!
    sub r2, r2, #4
    b .Lrcopy_words
.Lrcopy_pop:
    pop {r4-r7}
    b .Lrcopy_bytes
.Lrcopy_mismatch:
    cmp r2, #64
    bls .Lrcopy_short
#ifndef __ARMEB__
    push {r4-r8, r10, r11, lr}
.Lrcopy_mismatch_peel:
    tst r0, #3
    beq .Lrcopy_mismatch_prepare
    ldrb r3, [r1, #-1]!
    strb r3, [r0, #-1]!
    subs r2, r2, #1
    bne .Lrcopy_mismatch_peel
    b .Lrcopy_mismatch_done
.Lrcopy_mismatch_prepare:
    and r6, r1, #3
    add r6, r6, #4
    cmp r2, r6
    blo .Lrcopy_mismatch_done
    bic r3, r1, #3
    ldrb r4, [r3]
    cmp r6, #5
    beq .Lrcopy_mismatch_shift
    ldrb r5, [r3, #1]
    orr r4, r4, r5, lsl #8
    cmp r6, #6
    beq .Lrcopy_mismatch_shift
    ldrb r5, [r3, #2]
    orr r4, r4, r5, lsl #16
.Lrcopy_mismatch_shift:
    sub r7, r6, #4
    mov r7, r7, lsl #3
    rsb r8, r7, #32
    add r6, r6, #12
.Lrcopy_mismatch_blocks:
    cmp r2, r6
    blo .Lrcopy_mismatch_restore
    ldmdb r3!, {r5, r10, r11, lr}
    mov r1, r5
    mov r5, r5, lsr r7
    orr r5, r5, r10, lsl r8
    mov r10, r10, lsr r7
    orr r10, r10, r11, lsl r8
    mov r11, r11, lsr r7
    orr r11, r11, lr, lsl r8
    mov lr, lr, lsr r7
    orr lr, lr, r4, lsl r8
    stmdb r0!, {r5, r10, r11, lr}
    mov r4, r1
    sub r2, r2, #16
    b .Lrcopy_mismatch_blocks
.Lrcopy_mismatch_restore:
    sub r6, r6, #12
    add r1, r3, r7, lsr #3
.Lrcopy_mismatch_words:
    cmp r2, r6
    blo .Lrcopy_mismatch_done
    ldr r5, [r3, #-4]!
    mov lr, r5, lsr r7
    orr lr, lr, r4, lsl r8
    str lr, [r0, #-4]!
    mov r4, r5
    sub r1, r1, #4
    sub r2, r2, #4
    b .Lrcopy_mismatch_words
.Lrcopy_mismatch_done:
    pop {r4-r8, r10, r11, lr}

#endif /* !defined(__ARMEB__) */
    b .Lrcopy_bytes
/* Small unaligned spans do not need an alignment/carry setup. */
.Lrcopy_short:
    cmp r2, #4
    blo .Lrcopy_bytes
    push {r4-r7}
    and r7, r2, #3
    bic r2, r2, #3
.Lrcopy_short4:
    ldrb r3, [r1, #-4]!
    ldrb r4, [r1, #1]
    ldrb r5, [r1, #2]
    ldrb r6, [r1, #3]
    strb r3, [r0, #-4]!
    strb r4, [r0, #1]
    strb r5, [r0, #2]
    strb r6, [r0, #3]
    subs r2, r2, #4
    bne .Lrcopy_short4
    mov r2, r7
    pop {r4-r7}
.Lrcopy_bytes:
    cmp r2, #0
    beq .Lrcopy_done
.Lrcopy_byte_loop:
    ldrb r3, [r1, #-1]!
    strb r3, [r0, #-1]!
    subs r2, r2, #1
    bne .Lrcopy_byte_loop
.Lrcopy_done:
    mov r0, r12
    bx lr
LH_END lh_memory_std_rcopy_words

LH_FUNC lh_memory_std_move
    cmp r0, #0
    beq .Linvalid
    cmp r1, #0
    beq .Linvalid
    cmp r0, r1
    bls lh_memory_std_copy_words
    sub r3, r0, r1
    cmp r3, r2
    blo lh_memory_std_rcopy_words
    b lh_memory_std_copy_words
LH_END lh_memory_std_move

LH_FUNC lh_memory_std_copy_rev
    cmp r0, #0
    beq .Linvalid
    cmp r1, #0
    beq .Linvalid
    add r12, r0, r2
    mov r0, r12
    cmp r2, #0
    beq .Lrev_done
.Lrev_loop:
    ldrb r3, [r1], #1
    strb r3, [r0, #-1]!
    subs r2, r2, #1
    bne .Lrev_loop
.Lrev_done:
    mov r0, r12
    bx lr
LH_END lh_memory_std_copy_rev

LH_FUNC lh_memory_std_set
    cmp r0, #0
    beq .Linvalid
    and r1, r1, #255
    orr r1, r1, r1, lsl #8
    orr r1, r1, r1, lsl #16
    b lh_memory_std_fill_words
LH_END lh_memory_std_set

LH_FUNC lh_memory_std_fill_words
    add r12, r0, r2
    cmp r2, #0
    beq .Lfill_done
.Lfill_peel:
    tst r0, #3
    beq .Lfill_blocks
    strb r1, [r0], #1
    subs r2, r2, #1
    bne .Lfill_peel
    b .Lfill_done
.Lfill_blocks:
    cmp r2, #16
    blo .Lfill_words
    push {r4-r7}
    mov r3, r1
    mov r4, r1
    mov r5, r1
    mov r6, r1
.Lfill_large:
    cmp r2, #32
    blo .Lfill_block_loop_check
    stmia r0!, {r3-r6}
    stmia r0!, {r3-r6}
    sub r2, r2, #32
    b .Lfill_large
.Lfill_block_loop_check:
    cmp r2, #16
    blo .Lfill_block_done
.Lfill_block_loop:
    stmia r0!, {r3-r6}
    sub r2, r2, #16
    cmp r2, #16
    bhs .Lfill_block_loop
.Lfill_block_done:
    pop {r4-r7}
.Lfill_words:
    cmp r2, #4
    blo .Lfill_bytes
    str r1, [r0], #4
    sub r2, r2, #4
    b .Lfill_words
.Lfill_bytes:
    cmp r2, #0
    beq .Lfill_done
.Lfill_byte_loop:
    strb r1, [r0], #1
    subs r2, r2, #1
    bne .Lfill_byte_loop
.Lfill_done:
    mov r0, r12
    bx lr
LH_END lh_memory_std_fill_words

LH_FUNC lh_memory_std_xor
    cmp r0, #0
    beq .Linvalid
    cmp r1, #0
    beq .Linvalid
    cmp r2, #0
    beq .Linvalid
    add r12, r0, r3
    cmp r3, #0
    beq .Lxor_done
    push {r4, r5}
    eor r4, r0, r1
    eor r5, r0, r2
    orr r4, r4, r5
    tst r4, #3
    bne .Lxor_bytes
.Lxor_peel:
    tst r0, #3
    beq .Lxor_words
    ldrb r4, [r1], #1
    ldrb r5, [r2], #1
    eor r4, r4, r5
    strb r4, [r0], #1
    subs r3, r3, #1
    bne .Lxor_peel
    b .Lxor_pop
.Lxor_words:
    cmp r3, #4
    blo .Lxor_bytes
    ldr r4, [r1], #4
    ldr r5, [r2], #4
    eor r4, r4, r5
    str r4, [r0], #4
    sub r3, r3, #4
    b .Lxor_words
.Lxor_bytes:
    cmp r3, #0
    beq .Lxor_pop
.Lxor_byte_loop:
    ldrb r4, [r1], #1
    ldrb r5, [r2], #1
    eor r4, r4, r5
    strb r4, [r0], #1
    subs r3, r3, #1
    bne .Lxor_byte_loop
.Lxor_pop:
    pop {r4, r5}
.Lxor_done:
    mov r0, r12
    bx lr
LH_END lh_memory_std_xor

LH_FUNC lh_memory_std_compare
    cmp r2, #0
    beq .Lnone
    cmp r0, #0
    beq .Linvalid
    cmp r1, #0
    beq .Linvalid
    eor r3, r0, r1
    tst r3, #3
    bne .Lcmp_mismatch
.Lcmp_peel:
    tst r0, #3
    beq .Lcmp_blocks
    ldrb r3, [r0]
    ldrb r12, [r1]
    cmp r3, r12
    bxne lr
    add r0, r0, #1
    add r1, r1, #1
    subs r2, r2, #1
    bne .Lcmp_peel
    b .Lnone
.Lcmp_blocks:
    cmp r2, #64
    blo .Lcmp_words
    push {r4-r8, r10, r11, lr}
.Lcmp_block_loop:
    ldmia r0!, {r3-r6}
    ldmia r1!, {r7, r8, r10, r11}
    cmp r3, r7
    cmpeq r4, r8
    cmpeq r5, r10
    cmpeq r6, r11
    bne .Lcmp_block_mismatch
    sub r2, r2, #16
    cmp r2, #16
    bhs .Lcmp_block_loop
    pop {r4-r8, r10, r11, lr}
    b .Lcmp_words
.Lcmp_block_mismatch:
    sub r0, r0, #16
    sub r1, r1, #16
    pop {r4-r8, r10, r11, lr}
.Lcmp_words:
    cmp r2, #4
    blo .Lcmp_bytes
    ldr r3, [r0]
    ldr r12, [r1]
    cmp r3, r12
    bne .Lcmp_bytes
    add r0, r0, #4
    add r1, r1, #4
    sub r2, r2, #4
    b .Lcmp_words
.Lcmp_bytes:
    cmp r2, #0
    beq .Lnone
.Lcmp_byte_loop:
    ldrb r3, [r0]
    ldrb r12, [r1]
    cmp r3, r12
    bxne lr
    add r0, r0, #1
    add r1, r1, #1
    subs r2, r2, #1
    bne .Lcmp_byte_loop
    b .Lnone
.Lcmp_mismatch:
#ifndef __ARMEB__
    push {r4-r8, lr}
.Lcmp_mismatch_peel:
    tst r0, #3
    beq .Lcmp_mismatch_prepare
    ldrb r3, [r0]
    ldrb r12, [r1]
    cmp r3, r12
    bne .Lcmp_mismatch_done
    add r0, r0, #1
    add r1, r1, #1
    subs r2, r2, #1
    bne .Lcmp_mismatch_peel
    b .Lcmp_mismatch_done
.Lcmp_mismatch_prepare:
    and r7, r1, #3
    rsb r8, r7, #4
    add r6, r8, #4
    cmp r2, r6
    blo .Lcmp_mismatch_done
    add r5, r1, r8
    ldrb r4, [r1]
    cmp r8, #1
    beq .Lcmp_mismatch_shift
    ldrb r3, [r1, #1]
    orr r4, r4, r3, lsl #8
    cmp r8, #2
    beq .Lcmp_mismatch_shift
    ldrb r3, [r1, #2]
    orr r4, r4, r3, lsl #16
.Lcmp_mismatch_shift:
    mov r7, r7, lsl #3
    mov r8, r8, lsl #3
.Lcmp_mismatch_words:
    cmp r2, r6
    blo .Lcmp_mismatch_done
    ldr r3, [r5], #4
    orr lr, r4, r3, lsl r8
    ldr r12, [r0]
    cmp lr, r12
    bne .Lcmp_mismatch_done
    mov r4, r3, lsr r7
    add r0, r0, #4
    add r1, r1, #4
    sub r2, r2, #4
    b .Lcmp_mismatch_words
.Lcmp_mismatch_done:
    pop {r4-r8, lr}

#endif /* !defined(__ARMEB__) */
    b .Lcmp_bytes
LH_END lh_memory_std_compare

LH_FUNC lh_memory_std_rcompare
    cmp r2, #0
    beq .Lnone
    cmp r0, #0
    beq .Linvalid
    cmp r1, #0
    beq .Linvalid
    add r0, r0, r2
    add r1, r1, r2
    eor r3, r0, r1
    tst r3, #3
    bne .Lrcmp_mismatch
.Lrcmp_peel:
    tst r0, #3
    beq .Lrcmp_blocks
    ldrb r3, [r0, #-1]!
    ldrb r12, [r1, #-1]!
    cmp r3, r12
    bxne lr
    subs r2, r2, #1
    bne .Lrcmp_peel
    b .Lnone
.Lrcmp_blocks:
    cmp r2, #64
    blo .Lrcmp_words
    push {r4-r8, r10, r11, lr}
.Lrcmp_block_loop:
    ldmdb r0!, {r3-r6}
    ldmdb r1!, {r7, r8, r10, r11}
    cmp r3, r7
    cmpeq r4, r8
    cmpeq r5, r10
    cmpeq r6, r11
    bne .Lrcmp_block_mismatch
    sub r2, r2, #16
    cmp r2, #16
    bhs .Lrcmp_block_loop
    pop {r4-r8, r10, r11, lr}
    b .Lrcmp_words
.Lrcmp_block_mismatch:
    add r0, r0, #16
    add r1, r1, #16
    pop {r4-r8, r10, r11, lr}
.Lrcmp_words:
    cmp r2, #4
    blo .Lrcmp_bytes
    ldr r3, [r0, #-4]
    ldr r12, [r1, #-4]
    cmp r3, r12
    bne .Lrcmp_bytes
    sub r0, r0, #4
    sub r1, r1, #4
    sub r2, r2, #4
    b .Lrcmp_words
.Lrcmp_bytes:
    cmp r2, #0
    beq .Lnone
.Lrcmp_byte_loop:
    ldrb r3, [r0, #-1]!
    ldrb r12, [r1, #-1]!
    cmp r3, r12
    bxne lr
    subs r2, r2, #1
    bne .Lrcmp_byte_loop
    b .Lnone
.Lrcmp_mismatch:
#ifndef __ARMEB__
    push {r4-r8, lr}
.Lrcmp_mismatch_peel:
    tst r0, #3
    beq .Lrcmp_mismatch_prepare
    ldrb r3, [r0, #-1]
    ldrb r12, [r1, #-1]
    cmp r3, r12
    bne .Lrcmp_mismatch_done
    sub r0, r0, #1
    sub r1, r1, #1
    subs r2, r2, #1
    bne .Lrcmp_mismatch_peel
    b .Lrcmp_mismatch_done
.Lrcmp_mismatch_prepare:
    and r6, r1, #3
    add r6, r6, #4
    cmp r2, r6
    blo .Lrcmp_mismatch_done
    bic r3, r1, #3
    ldrb r4, [r3]
    cmp r6, #5
    beq .Lrcmp_mismatch_shift
    ldrb r5, [r3, #1]
    orr r4, r4, r5, lsl #8
    cmp r6, #6
    beq .Lrcmp_mismatch_shift
    ldrb r5, [r3, #2]
    orr r4, r4, r5, lsl #16
.Lrcmp_mismatch_shift:
    sub r7, r6, #4
    mov r7, r7, lsl #3
    rsb r8, r7, #32
.Lrcmp_mismatch_words:
    cmp r2, r6
    blo .Lrcmp_mismatch_done
    ldr r5, [r3, #-4]!
    mov lr, r5, lsr r7
    orr lr, lr, r4, lsl r8
    ldr r12, [r0, #-4]
    cmp lr, r12
    bne .Lrcmp_mismatch_done
    mov r4, r5
    sub r0, r0, #4
    sub r1, r1, #4
    sub r2, r2, #4
    b .Lrcmp_mismatch_words
.Lrcmp_mismatch_done:
    pop {r4-r8, lr}

#endif /* !defined(__ARMEB__) */
    b .Lrcmp_bytes
LH_END lh_memory_std_rcompare

/* r1 is the last candidate offset after validating both lengths.
 * Every candidate read is inside its exact input extent. */
LH_FUNC lh_memory_std_find
    cmp r1, #0
    beq .Lf_check_needle
    cmp r0, #0
    beq .Linvalid
.Lf_check_needle:
    cmp r3, #0
    bxeq lr
    cmp r2, #0
    beq .Linvalid
    subs r1, r1, r3
    blo .Lnone
    push {r4-r8, lr}
    ldrb r4, [r2]
    orr r5, r4, r4, lsl #8
    orr r5, r5, r5, lsl #16
    ldr r7, =0x01010101
    ldr r8, =0x80808080
.Lf_filter:
    cmp r1, #3
    blo .Lf_candidate
    tst r0, #3
    bne .Lf_candidate
    cmp r1, #7
    blo .Lf_word
    ldmia r0, {r6, r12}
    eor r6, r6, r5
    sub lr, r6, r7
    bic r6, lr, r6
    ands r6, r6, r8
    bne .Lf_word_hit
    eor r12, r12, r5
    sub lr, r12, r7
    bic r6, lr, r12
    ands r6, r6, r8
    bne .Lf_second_hit
    add r0, r0, #8
    subs r1, r1, #8
    bhs .Lf_filter
    b .Lf_none
.Lf_second_hit:
    add r0, r0, #4
    sub r1, r1, #4
    b .Lf_word_hit
.Lf_word:
    ldr r12, [r0]
    eor r12, r12, r5
    sub r6, r12, r7
    bic r6, r6, r12
    ands r6, r6, r8
    bne .Lf_word_hit
    add r0, r0, #4
    subs r1, r1, #4
    bhs .Lf_filter
    b .Lf_none
.Lf_word_hit:
#ifndef __ARMEB__
    rsb r12, r6, #0
    and r6, r6, r12
    clz r6, r6
    rsb r6, r6, #31
#else
    clz r6, r6

#endif /* !defined(__ARMEB__) */
    mov r6, r6, lsr #3
    add r0, r0, r6
    sub r1, r1, r6
.Lf_candidate:
    ldrb r12, [r0]
    cmp r12, r4
    bne .Lf_next
    cmp r3, #1
    beq .Lf_found
    sub r6, r3, #1
    ldrb lr, [r0, r6]
    ldrb r12, [r2, r6]
    cmp lr, r12
    bne .Lf_next
    cmp r3, #2
    beq .Lf_found
    mov r6, #1
.Lf_match:
    ldrb lr, [r0, r6]
    ldrb r12, [r2, r6]
    cmp lr, r12
    bne .Lf_next
    add r6, r6, #1
    cmp r6, r3
    blo .Lf_match
.Lf_found:
    pop {r4-r8, lr}
    bx lr
.Lf_next:
    add r0, r0, #1
    subs r1, r1, #1
    bhs .Lf_filter
.Lf_none:
    pop {r4-r8, lr}
    b .Lnone
LH_END lh_memory_std_find

LH_FUNC lh_memory_std_rfind
    cmp r1, #0
    beq .Lrf_check_needle
    cmp r0, #0
    beq .Linvalid
.Lrf_check_needle:
    cmp r3, #0
    bxeq lr
    cmp r2, #0
    beq .Linvalid
    subs r1, r1, r3
    blo .Lnone
    add r0, r0, r1
    push {r4-r8, lr}
    ldrb r4, [r2]
    orr r5, r4, r4, lsl #8
    orr r5, r5, r5, lsl #16
    ldr r7, =0x01010101
    ldr r8, =0x80808080
.Lrf_filter:
    cmp r1, #3
    blo .Lrf_candidate
    sub r12, r0, #3
    tst r12, #3
    bne .Lrf_candidate
    cmp r1, #7
    blo .Lrf_word
    ldr r6, [r12]
    ldr r12, [r12, #-4]
    eor r6, r6, r5
    sub lr, r6, r7
    bic r6, lr, r6
    ands r6, r6, r8
    bne .Lrf_word_hit
    eor r12, r12, r5
    sub lr, r12, r7
    bic r6, lr, r12
    ands r6, r6, r8
    bne .Lrf_second_hit
    sub r0, r0, #8
    subs r1, r1, #8
    bhs .Lrf_filter
    b .Lrf_none
.Lrf_second_hit:
    sub r0, r0, #4
    sub r1, r1, #4
    b .Lrf_word_hit
.Lrf_word:
    ldr r12, [r12]
    eor r12, r12, r5
    sub r6, r12, r7
    bic r6, r6, r12
    ands r6, r6, r8
    bne .Lrf_word_hit
    sub r0, r0, #4
    subs r1, r1, #4
    bhs .Lrf_filter
    b .Lrf_none
.Lrf_word_hit:
#ifdef __ARMEB__
    rsb r12, r6, #0
    and r6, r6, r12
    clz r6, r6
    rsb r6, r6, #31
#else
    clz r6, r6

#endif /* defined(__ARMEB__) */
    mov r6, r6, lsr #3
    sub r0, r0, r6
    sub r1, r1, r6
.Lrf_candidate:
    ldrb r12, [r0]
    cmp r12, r4
    bne .Lrf_next
    cmp r3, #1
    beq .Lrf_found
    sub r6, r3, #1
    ldrb lr, [r0, r6]
    ldrb r12, [r2, r6]
    cmp lr, r12
    bne .Lrf_next
    cmp r3, #2
    beq .Lrf_found
    mov r6, #1
.Lrf_match:
    ldrb lr, [r0, r6]
    ldrb r12, [r2, r6]
    cmp lr, r12
    bne .Lrf_next
    add r6, r6, #1
    cmp r6, r3
    blo .Lrf_match
.Lrf_found:
    pop {r4-r8, lr}
    bx lr
.Lrf_next:
    sub r0, r0, #1
    subs r1, r1, #1
    bhs .Lrf_filter
.Lrf_none:
    pop {r4-r8, lr}
    b .Lnone
LH_END lh_memory_std_rfind

.Lnone:
    mov r0, #0
    bx lr
.Linvalid:
    mov r0, #0
    b lh_memory_std_backend_invalid

.section .note.GNU-stack,"",%progbits
