/*
 * AArch64 / AAPCS64 memory kernel. Hosted ARMv8-A with Advanced SIMD.
 * Only caller-saved registers are used; valid operations never call C.
 */
#ifdef __APPLE__
#    define LH_NAME_(name) _##name
#    define LH_NAME(name) LH_NAME_(name)
#else
#    define LH_NAME(name) name
#endif /* defined(__APPLE__) */

.text
.macro LH_FUNC name
    .p2align 2
    .globl \name
#ifndef __APPLE__
    .type \name, %function
#endif /* !defined(__APPLE__) */
\name:
.endm
.macro LH_END name
#ifndef __APPLE__
    .size \name, .-\name
#endif /* !defined(__APPLE__) */
.endm

LH_FUNC LH_NAME(lh_memory_std_copy)
    cbz x0, .Linvalid
    cbz x1, .Linvalid
    b LH_NAME(lh_memory_std_copy_words)
LH_END LH_NAME(lh_memory_std_copy)

LH_FUNC LH_NAME(lh_memory_std_copy_mismatched)
    b LH_NAME(lh_memory_std_copy_words)
LH_END LH_NAME(lh_memory_std_copy_mismatched)

LH_FUNC LH_NAME(lh_memory_std_copy_words)
    add x9, x0, x2
    cmp x2, #64
    b.ls .Lcopy_small
.Lcopy_blocks:
    cmp x2, #64
    b.lo .Lcopy_vectors
    ldp q0, q1, [x1]
    ldp q2, q3, [x1, #32]
    stp q0, q1, [x0]
    stp q2, q3, [x0, #32]
    add x0, x0, #64
    add x1, x1, #64
    sub x2, x2, #64
    b .Lcopy_blocks
.Lcopy_vectors:
    cmp x2, #16
    b.lo .Lcopy_tail
    ldr q0, [x1], #16
    str q0, [x0], #16
    sub x2, x2, #16
    b .Lcopy_vectors
.Lcopy_tail:
    tbz x2, #3, .Lcopy4
    ldr x4, [x1], #8
    str x4, [x0], #8
.Lcopy4:
    tbz x2, #2, .Lcopy2
    ldr w4, [x1], #4
    str w4, [x0], #4
.Lcopy2:
    tbz x2, #1, .Lcopy1
    ldrh w4, [x1], #2
    strh w4, [x0], #2
.Lcopy1:
    tbz x2, #0, .Lcopy_done
    ldrb w4, [x1]
    strb w4, [x0]
.Lcopy_done:
    mov x0, x9
    ret
.Lcopy_small:
    cmp x2, #16
    b.lo .Lcopy_small_words
    cmp x2, #32
    b.ls .Lcopy_small16
    add x4, x1, x2
    add x5, x0, x2
    ldp q0, q1, [x1]
    ldp q2, q3, [x4, #-32]
    stp q0, q1, [x0]
    stp q2, q3, [x5, #-32]
    b .Lcopy_done
.Lcopy_small16:
    add x4, x1, x2
    add x5, x0, x2
    ldr q0, [x1]
    ldur q1, [x4, #-16]
    str q0, [x0]
    stur q1, [x5, #-16]
    b .Lcopy_done
.Lcopy_small_words:
    add x4, x1, x2
    cmp x2, #8
    b.lo .Lcopy_small4
    ldr x5, [x1]
    ldur x6, [x4, #-8]
    str x5, [x0]
    stur x6, [x9, #-8]
    b .Lcopy_done
.Lcopy_small4:
    cmp x2, #4
    b.lo .Lcopy_small2
    ldr w5, [x1]
    ldur w6, [x4, #-4]
    str w5, [x0]
    stur w6, [x9, #-4]
    b .Lcopy_done
.Lcopy_small2:
    cmp x2, #2
    b.lo .Lcopy_small1
    ldrh w5, [x1]
    ldurh w6, [x4, #-2]
    strh w5, [x0]
    sturh w6, [x9, #-2]
    b .Lcopy_done
.Lcopy_small1:
    cbz x2, .Lcopy_done
    ldrb w5, [x1]
    strb w5, [x0]
    b .Lcopy_done
LH_END LH_NAME(lh_memory_std_copy_words)

LH_FUNC LH_NAME(lh_memory_std_rcopy)
    cbz x0, .Linvalid
    cbz x1, .Linvalid
    mov x9, x0
    b .Lrcopy_prepare
LH_END LH_NAME(lh_memory_std_rcopy)

LH_FUNC LH_NAME(lh_memory_std_rcopy_words)
    add x9, x0, x2
.Lrcopy_prepare:
    add x0, x0, x2
    add x1, x1, x2
.Lrcopy_blocks:
    cmp x2, #64
    b.lo .Lrcopy_vectors
    sub x0, x0, #64
    sub x1, x1, #64
    ldp q0, q1, [x1]
    ldp q2, q3, [x1, #32]
    stp q0, q1, [x0]
    stp q2, q3, [x0, #32]
    sub x2, x2, #64
    b .Lrcopy_blocks
.Lrcopy_vectors:
    cmp x2, #16
    b.lo .Lrcopy_tail
    ldr q0, [x1, #-16]!
    str q0, [x0, #-16]!
    sub x2, x2, #16
    b .Lrcopy_vectors
.Lrcopy_tail:
    tbz x2, #3, .Lrcopy4
    ldr x4, [x1, #-8]!
    str x4, [x0, #-8]!
.Lrcopy4:
    tbz x2, #2, .Lrcopy2
    ldr w4, [x1, #-4]!
    str w4, [x0, #-4]!
.Lrcopy2:
    tbz x2, #1, .Lrcopy1
    ldrh w4, [x1, #-2]!
    strh w4, [x0, #-2]!
.Lrcopy1:
    tbz x2, #0, .Lrcopy_done
    ldrb w4, [x1, #-1]!
    strb w4, [x0, #-1]!
.Lrcopy_done:
    mov x0, x9
    ret
LH_END LH_NAME(lh_memory_std_rcopy_words)

LH_FUNC LH_NAME(lh_memory_std_move)
    cbz x0, .Linvalid
    cbz x1, .Linvalid
    cmp x2, #64
    b.ls LH_NAME(lh_memory_std_copy_words)
    cmp x0, x1
    b.ls LH_NAME(lh_memory_std_copy_words)
    sub x4, x0, x1
    cmp x4, x2
    b.lo LH_NAME(lh_memory_std_rcopy_words)
    b LH_NAME(lh_memory_std_copy_words)
LH_END LH_NAME(lh_memory_std_move)

LH_FUNC LH_NAME(lh_memory_std_copy_rev)
    cbz x0, .Linvalid
    cbz x1, .Linvalid
    add x9, x0, x2
    mov x0, x9
.Lrev_vectors:
    cmp x2, #16
    b.lo .Lrev_tail
    ldr q0, [x1], #16
    rev64 v0.16b, v0.16b
    ext v0.16b, v0.16b, v0.16b, #8
    str q0, [x0, #-16]!
    sub x2, x2, #16
    b .Lrev_vectors
.Lrev_tail:
    tbz x2, #3, .Lrev4
    ldr x4, [x1], #8
    rev x4, x4
    str x4, [x0, #-8]!
.Lrev4:
    tbz x2, #2, .Lrev2
    ldr w4, [x1], #4
    rev w4, w4
    str w4, [x0, #-4]!
.Lrev2:
    tbz x2, #1, .Lrev1
    ldrh w4, [x1], #2
    rev16 w4, w4
    strh w4, [x0, #-2]!
.Lrev1:
    tbz x2, #0, .Lrev_done
    ldrb w4, [x1]
    strb w4, [x0, #-1]!
.Lrev_done:
    mov x0, x9
    ret
LH_END LH_NAME(lh_memory_std_copy_rev)

LH_FUNC LH_NAME(lh_memory_std_set)
    cbz x0, .Linvalid
    add x9, x0, x2
    cmp x2, #16
    b.lo .Lset_small
    dup v0.16b, w1
.Lset_large:
    cmp x2, #128
    b.ls .Lset_blocks
    stp q0, q0, [x0]
    stp q0, q0, [x0, #32]
    stp q0, q0, [x0, #64]
    stp q0, q0, [x0, #96]
    add x0, x0, #128
    sub x2, x2, #128
    b .Lset_large
.Lset_blocks:
    cmp x2, #64
    b.ls .Lset_tail
    stp q0, q0, [x0]
    stp q0, q0, [x0, #32]
    add x0, x0, #64
    sub x2, x2, #64
    b .Lset_blocks
.Lset_tail:
    cmp x2, #16
    b.lo .Lset_small
    cmp x2, #32
    b.ls .Lset_tail16
    stp q0, q0, [x0]
    stp q0, q0, [x9, #-32]
    b .Lset_done
.Lset_tail16:
    str q0, [x0]
    stur q0, [x9, #-16]
    b .Lset_done
.Lset_small:
    cbz x2, .Lset_done
    and w1, w1, #255
    orr w1, w1, w1, lsl #8
    orr w1, w1, w1, lsl #16
    cmp x2, #8
    b.lo .Lset_small4
    orr x1, x1, x1, lsl #32
    str x1, [x0]
    stur x1, [x9, #-8]
    b .Lset_done
.Lset_small4:
    cmp x2, #4
    b.lo .Lset_small2
    str w1, [x0]
    stur w1, [x9, #-4]
    b .Lset_done
.Lset_small2:
    cmp x2, #2
    b.lo .Lset_small1
    strh w1, [x0]
    sturh w1, [x9, #-2]
    b .Lset_done
.Lset_small1:
    strb w1, [x0]
.Lset_done:
    mov x0, x9
    ret
LH_END LH_NAME(lh_memory_std_set)

LH_FUNC LH_NAME(lh_memory_std_fill_words)
    add x9, x0, x2
    cbz x2, .Lfill_done
.Lfill_peel:
    tst x0, #7
    b.eq .Lfill_blocks
    strb w1, [x0], #1
    subs x2, x2, #1
    b.ne .Lfill_peel
    b .Lfill_done
.Lfill_blocks:
    cmp x2, #16
    b.lo .Lfill_words
    dup v0.2d, x1
.Lfill_block_loop:
    cmp x2, #64
    b.lo .Lfill_vectors
    stp q0, q0, [x0]
    stp q0, q0, [x0, #32]
    add x0, x0, #64
    sub x2, x2, #64
    b .Lfill_block_loop
.Lfill_vectors:
    cmp x2, #16
    b.lo .Lfill_words
    str q0, [x0], #16
    sub x2, x2, #16
    b .Lfill_vectors
.Lfill_words:
    cmp x2, #8
    b.lo .Lfill_bytes
    str x1, [x0], #8
    sub x2, x2, #8
    b .Lfill_words
.Lfill_bytes:
    cbz x2, .Lfill_done
.Lfill_byte_loop:
    strb w1, [x0], #1
    subs x2, x2, #1
    b.ne .Lfill_byte_loop
.Lfill_done:
    mov x0, x9
    ret
LH_END LH_NAME(lh_memory_std_fill_words)

LH_FUNC LH_NAME(lh_memory_std_xor)
    cbz x0, .Linvalid
    cbz x1, .Linvalid
    cbz x2, .Linvalid
    add x9, x0, x3
.Lxor_blocks:
    cmp x3, #32
    b.lo .Lxor_vectors
    ldp q0, q1, [x1], #32
    ldp q2, q3, [x2], #32
    eor v0.16b, v0.16b, v2.16b
    eor v1.16b, v1.16b, v3.16b
    stp q0, q1, [x0], #32
    sub x3, x3, #32
    b .Lxor_blocks
.Lxor_vectors:
    cmp x3, #16
    b.lo .Lxor_words
    ldr q0, [x1], #16
    ldr q1, [x2], #16
    eor v0.16b, v0.16b, v1.16b
    str q0, [x0], #16
    sub x3, x3, #16
.Lxor_words:
    cmp x3, #8
    b.lo .Lxor_bytes
    ldr x4, [x1], #8
    ldr x5, [x2], #8
    eor x4, x4, x5
    str x4, [x0], #8
    sub x3, x3, #8
.Lxor_bytes:
    cbz x3, .Lxor_done
.Lxor_byte_loop:
    ldrb w4, [x1], #1
    ldrb w5, [x2], #1
    eor w4, w4, w5
    strb w4, [x0], #1
    subs x3, x3, #1
    b.ne .Lxor_byte_loop
.Lxor_done:
    mov x0, x9
    ret
LH_END LH_NAME(lh_memory_std_xor)

/* SIMD checks long spans; exact words locate the differing byte. */
LH_FUNC LH_NAME(lh_memory_std_compare)
    cbz x2, .Lnone
    cbz x0, .Linvalid
    cbz x1, .Linvalid
    cmp x2, #128
    b.hs .Lcmp_simd
.Lcmp_blocks:
    cmp x2, #32
    b.lo .Lcmp_words
    ldp x4, x5, [x0]
    ldp x6, x7, [x1]
    ldp x10, x11, [x0, #16]
    ldp x12, x13, [x1, #16]
    eor x4, x4, x6
    eor x5, x5, x7
    eor x10, x10, x12
    eor x11, x11, x13
    orr x6, x4, x5
    orr x7, x10, x11
    orr x6, x6, x7
    cbnz x6, .Lcmp_block_hit
    add x0, x0, #32
    add x1, x1, #32
    sub x2, x2, #32
    b .Lcmp_blocks
.Lcmp_block_hit:
    cbnz x4, .Lcmp_word_hit
    add x0, x0, #8
    mov x4, x5
    cbnz x4, .Lcmp_word_hit
    add x0, x0, #8
    mov x4, x10
    cbnz x4, .Lcmp_word_hit
    add x0, x0, #8
    mov x4, x11
    b .Lcmp_word_hit
.Lcmp_words:
    cmp x2, #8
    b.lo .Lcmp_bytes
    ldr x4, [x0]
    ldr x5, [x1]
    eor x4, x4, x5
    cbnz x4, .Lcmp_word_hit
    add x0, x0, #8
    add x1, x1, #8
    sub x2, x2, #8
    b .Lcmp_words
.Lcmp_word_hit:
#ifndef __AARCH64EB__
    rbit x4, x4
#endif /* !defined(__AARCH64EB__) */
    clz x4, x4
    add x0, x0, x4, lsr #3
    ret
.Lcmp_bytes:
    cbz x2, .Lnone
.Lcmp_byte_loop:
    ldrb w4, [x0]
    ldrb w5, [x1]
    cmp w4, w5
    b.ne .Lmatch
    add x0, x0, #1
    add x1, x1, #1
    subs x2, x2, #1
    b.ne .Lcmp_byte_loop
    b .Lnone
.Lcmp_simd:
    cmp x2, #64
    b.lo .Lcmp_blocks
    ldp q0, q1, [x0]
    ldp q2, q3, [x0, #32]
    ldp q4, q5, [x1]
    ldp q6, q7, [x1, #32]
    eor v0.16b, v0.16b, v4.16b
    eor v1.16b, v1.16b, v5.16b
    eor v2.16b, v2.16b, v6.16b
    eor v3.16b, v3.16b, v7.16b
    orr v0.16b, v0.16b, v1.16b
    orr v2.16b, v2.16b, v3.16b
    orr v0.16b, v0.16b, v2.16b
    umov x4, v0.d[0]
    umov x5, v0.d[1]
    orr x4, x4, x5
    cbnz x4, .Lcmp_blocks
    add x0, x0, #64
    add x1, x1, #64
    sub x2, x2, #64
    b .Lcmp_simd
LH_END LH_NAME(lh_memory_std_compare)

LH_FUNC LH_NAME(lh_memory_std_rcompare)
    cbz x2, .Lnone
    cbz x0, .Linvalid
    cbz x1, .Linvalid
    add x0, x0, x2
    add x1, x1, x2
    cmp x2, #128
    b.hs .Lrcmp_simd
.Lrcmp_blocks:
    cmp x2, #32
    b.lo .Lrcmp_words
    ldp x4, x5, [x0, #-32]
    ldp x6, x7, [x1, #-32]
    ldp x10, x11, [x0, #-16]
    ldp x12, x13, [x1, #-16]
    eor x4, x4, x6
    eor x5, x5, x7
    eor x10, x10, x12
    eor x11, x11, x13
    orr x6, x4, x5
    orr x7, x10, x11
    orr x6, x6, x7
    cbnz x6, .Lrcmp_block_hit
    sub x0, x0, #32
    sub x1, x1, #32
    sub x2, x2, #32
    b .Lrcmp_blocks
.Lrcmp_block_hit:
    cbnz x11, .Lrcmp_hit3
    sub x0, x0, #8
    cbnz x10, .Lrcmp_hit2
    sub x0, x0, #8
    cbnz x5, .Lrcmp_hit1
    sub x0, x0, #8
    b .Lrcmp_word_hit
.Lrcmp_hit3:
    mov x4, x11
    b .Lrcmp_word_hit
.Lrcmp_hit2:
    mov x4, x10
    b .Lrcmp_word_hit
.Lrcmp_hit1:
    mov x4, x5
    b .Lrcmp_word_hit
.Lrcmp_words:
    cmp x2, #8
    b.lo .Lrcmp_bytes
    ldur x4, [x0, #-8]
    ldur x5, [x1, #-8]
    eor x4, x4, x5
    cbnz x4, .Lrcmp_word_hit
    sub x0, x0, #8
    sub x1, x1, #8
    sub x2, x2, #8
    b .Lrcmp_words
.Lrcmp_word_hit:
#ifdef __AARCH64EB__
    rbit x4, x4
#endif /* defined(__AARCH64EB__) */
    clz x4, x4
    sub x0, x0, #1
    sub x0, x0, x4, lsr #3
    ret
.Lrcmp_bytes:
    cbz x2, .Lnone
.Lrcmp_byte_loop:
    ldrb w4, [x0, #-1]!
    ldrb w5, [x1, #-1]!
    cmp w4, w5
    b.ne .Lmatch
    subs x2, x2, #1
    b.ne .Lrcmp_byte_loop
    b .Lnone
.Lrcmp_simd:
    cmp x2, #64
    b.lo .Lrcmp_blocks
    ldp q0, q1, [x0, #-64]
    ldp q2, q3, [x0, #-32]
    ldp q4, q5, [x1, #-64]
    ldp q6, q7, [x1, #-32]
    eor v0.16b, v0.16b, v4.16b
    eor v1.16b, v1.16b, v5.16b
    eor v2.16b, v2.16b, v6.16b
    eor v3.16b, v3.16b, v7.16b
    orr v0.16b, v0.16b, v1.16b
    orr v2.16b, v2.16b, v3.16b
    orr v0.16b, v0.16b, v2.16b
    umov x4, v0.d[0]
    umov x5, v0.d[1]
    orr x4, x4, x5
    cbnz x4, .Lrcmp_blocks
    sub x0, x0, #64
    sub x1, x1, #64
    sub x2, x2, #64
    b .Lrcmp_simd
LH_END LH_NAME(lh_memory_std_rcompare)

/* SWAR filters exact candidate positions. A set lane is rechecked. */
LH_FUNC LH_NAME(lh_memory_std_find)
    cbz x1, .Lf_check_needle
    cbz x0, .Linvalid
.Lf_check_needle:
    cbz x3, .Lmatch
    cbz x2, .Linvalid
    subs x1, x1, x3
    b.lo .Lnone
    ldrb w4, [x2]
    mov x9, #0x0101010101010101
    mul x8, x4, x9
#ifndef __AARCH64EB__
    cmp x1, #127
    b.hs .Lf_simd_entry
#endif /* !defined(__AARCH64EB__) */
.Lf_filter:
    cmp x1, #7
    b.lo .Lf_candidate
    ldr x5, [x0]
    eor x5, x5, x8
    sub x6, x5, x9
    bic x6, x6, x5
    and x6, x6, #0x8080808080808080
    cbnz x6, .Lf_word_hit
    add x0, x0, #8
    subs x1, x1, #8
    b.hs .Lf_filter
    b .Lnone
.Lf_word_hit:
#ifndef __AARCH64EB__
    rbit x6, x6
#endif /* !defined(__AARCH64EB__) */
    clz x6, x6
    lsr x6, x6, #3
    add x0, x0, x6
    sub x1, x1, x6
.Lf_candidate:
    ldrb w5, [x0]
    cmp w5, w4
    b.ne .Lf_next
    cmp x3, #1
    b.eq .Lmatch
    cmp x3, #4
    b.eq .Lf_check4
    cmp x3, #8
    b.eq .Lf_check8
    cmp x3, #2
    b.eq .Lf_check2
    mov x6, #1
.Lf_match:
    ldrb w7, [x0, x6]
    ldrb w5, [x2, x6]
    cmp w7, w5
    b.ne .Lf_next
    add x6, x6, #1
    cmp x6, x3
    b.lo .Lf_match
    ret
.Lf_check4:
    ldr w5, [x0]
    ldr w7, [x2]
    cmp w5, w7
    b.eq .Lmatch
    b .Lf_next
.Lf_check8:
    ldr x5, [x0]
    ldr x7, [x2]
    cmp x5, x7
    b.eq .Lmatch
    b .Lf_next
.Lf_check2:
    ldrh w5, [x0]
    ldrh w7, [x2]
    cmp w5, w7
    b.eq .Lmatch
.Lf_next:
    add x0, x0, #1
    subs x1, x1, #1
    b.hs .Lf_filter
    b .Lnone
#ifndef __AARCH64EB__
.Lf_simd_entry:
    dup v0.16b, w4
.Lf_simd:
    cmp x1, #63
    b.lo .Lf_filter
    ldp q1, q2, [x0]
    ldp q3, q4, [x0, #32]
    cmeq v1.16b, v1.16b, v0.16b
    cmeq v2.16b, v2.16b, v0.16b
    cmeq v3.16b, v3.16b, v0.16b
    cmeq v4.16b, v4.16b, v0.16b
    orr v5.16b, v1.16b, v2.16b
    orr v6.16b, v3.16b, v4.16b
    orr v5.16b, v5.16b, v6.16b
    umov x5, v5.d[0]
    umov x6, v5.d[1]
    orr x5, x5, x6
    cbnz x5, .Lf_simd_hit
    add x0, x0, #64
    subs x1, x1, #64
    b.hs .Lf_simd
    b .Lnone
.Lf_simd_hit:
    umov x6, v1.d[0]
    cbnz x6, .Lf_word_hit
    add x0, x0, #8
    sub x1, x1, #8
    umov x6, v1.d[1]
    cbnz x6, .Lf_word_hit
    add x0, x0, #8
    sub x1, x1, #8
    umov x6, v2.d[0]
    cbnz x6, .Lf_word_hit
    add x0, x0, #8
    sub x1, x1, #8
    umov x6, v2.d[1]
    cbnz x6, .Lf_word_hit
    add x0, x0, #8
    sub x1, x1, #8
    umov x6, v3.d[0]
    cbnz x6, .Lf_word_hit
    add x0, x0, #8
    sub x1, x1, #8
    umov x6, v3.d[1]
    cbnz x6, .Lf_word_hit
    add x0, x0, #8
    sub x1, x1, #8
    umov x6, v4.d[0]
    cbnz x6, .Lf_word_hit
    add x0, x0, #8
    sub x1, x1, #8
    umov x6, v4.d[1]
    b .Lf_word_hit

#endif /* !defined(__AARCH64EB__) */
LH_END LH_NAME(lh_memory_std_find)

LH_FUNC LH_NAME(lh_memory_std_rfind)
    cbz x1, .Lrf_check_needle
    cbz x0, .Linvalid
.Lrf_check_needle:
    cbz x3, .Lmatch
    cbz x2, .Linvalid
    subs x1, x1, x3
    b.lo .Lnone
    add x0, x0, x1
    ldrb w4, [x2]
    mov x9, #0x0101010101010101
    mul x8, x4, x9
#ifndef __AARCH64EB__
    cmp x1, #127
    b.hs .Lrf_simd_entry
#endif /* !defined(__AARCH64EB__) */
.Lrf_filter:
    cmp x1, #7
    b.lo .Lrf_candidate
    ldur x5, [x0, #-7]
    eor x5, x5, x8
    sub x6, x5, x9
    bic x6, x6, x5
    and x6, x6, #0x8080808080808080
    cbnz x6, .Lrf_word_hit
    sub x0, x0, #8
    subs x1, x1, #8
    b.hs .Lrf_filter
    b .Lnone
.Lrf_word_hit:
#ifdef __AARCH64EB__
    rbit x6, x6
#endif /* defined(__AARCH64EB__) */
    clz x6, x6
    lsr x6, x6, #3
    sub x0, x0, x6
    sub x1, x1, x6
.Lrf_candidate:
    ldrb w5, [x0]
    cmp w5, w4
    b.ne .Lrf_next
    cmp x3, #1
    b.eq .Lmatch
    cmp x3, #4
    b.eq .Lrf_check4
    cmp x3, #8
    b.eq .Lrf_check8
    cmp x3, #2
    b.eq .Lrf_check2
    mov x6, #1
.Lrf_match:
    ldrb w7, [x0, x6]
    ldrb w5, [x2, x6]
    cmp w7, w5
    b.ne .Lrf_next
    add x6, x6, #1
    cmp x6, x3
    b.lo .Lrf_match
    ret
.Lrf_check4:
    ldr w5, [x0]
    ldr w7, [x2]
    cmp w5, w7
    b.eq .Lmatch
    b .Lrf_next
.Lrf_check8:
    ldr x5, [x0]
    ldr x7, [x2]
    cmp x5, x7
    b.eq .Lmatch
    b .Lrf_next
.Lrf_check2:
    ldrh w5, [x0]
    ldrh w7, [x2]
    cmp w5, w7
    b.eq .Lmatch
.Lrf_next:
    sub x0, x0, #1
    subs x1, x1, #1
    b.hs .Lrf_filter
    b .Lnone
#ifndef __AARCH64EB__
.Lrf_simd_entry:
    dup v0.16b, w4
.Lrf_simd:
    cmp x1, #63
    b.lo .Lrf_filter
    sub x5, x0, #63
    ldp q1, q2, [x5]
    ldp q3, q4, [x5, #32]
    cmeq v1.16b, v1.16b, v0.16b
    cmeq v2.16b, v2.16b, v0.16b
    cmeq v3.16b, v3.16b, v0.16b
    cmeq v4.16b, v4.16b, v0.16b
    orr v5.16b, v1.16b, v2.16b
    orr v6.16b, v3.16b, v4.16b
    orr v5.16b, v5.16b, v6.16b
    umov x5, v5.d[0]
    umov x6, v5.d[1]
    orr x5, x5, x6
    cbnz x5, .Lrf_simd_hit
    sub x0, x0, #64
    subs x1, x1, #64
    b.hs .Lrf_simd
    b .Lnone
.Lrf_simd_hit:
    umov x6, v4.d[1]
    cbnz x6, .Lrf_word_hit
    sub x0, x0, #8
    sub x1, x1, #8
    umov x6, v4.d[0]
    cbnz x6, .Lrf_word_hit
    sub x0, x0, #8
    sub x1, x1, #8
    umov x6, v3.d[1]
    cbnz x6, .Lrf_word_hit
    sub x0, x0, #8
    sub x1, x1, #8
    umov x6, v3.d[0]
    cbnz x6, .Lrf_word_hit
    sub x0, x0, #8
    sub x1, x1, #8
    umov x6, v2.d[1]
    cbnz x6, .Lrf_word_hit
    sub x0, x0, #8
    sub x1, x1, #8
    umov x6, v2.d[0]
    cbnz x6, .Lrf_word_hit
    sub x0, x0, #8
    sub x1, x1, #8
    umov x6, v1.d[1]
    cbnz x6, .Lrf_word_hit
    sub x0, x0, #8
    sub x1, x1, #8
    umov x6, v1.d[0]
    b .Lrf_word_hit

#endif /* !defined(__AARCH64EB__) */
LH_END LH_NAME(lh_memory_std_rfind)

.Lnone:
    mov x0, #0
.Lmatch:
    ret
.Linvalid:
    mov x0, #0
    b LH_NAME(lh_memory_std_backend_invalid)

#ifndef __APPLE__
.section .note.GNU-stack,"",%progbits
#endif /* !defined(__APPLE__) */
